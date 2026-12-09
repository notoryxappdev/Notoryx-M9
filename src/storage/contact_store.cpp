#include "m9/storage/contact_store.h"

namespace m9::storage {

bool saveContacts(const data::ContactBook& book, IKeyValueStore& store) {
  ByteWriter w;
  w.u16(static_cast<std::uint16_t>(book.size()));
  for (const auto& c : book.all()) {
    w.bytes(c.id.key.data(), c.id.key.size());
    w.str(c.name);
    w.u32(c.lastHeard);
    w.u8(c.favorite ? 1 : 0);
  }
  return store.put(kContactsKey, encodeRecord(RecordType::Contacts, w.data()));
}

DecodeError loadContacts(data::ContactBook& book, const IKeyValueStore& store) {
  std::vector<std::uint8_t> record;
  if (!store.get(kContactsKey, record)) return DecodeError::TooShort;
  std::vector<std::uint8_t> payload;
  const DecodeError e = decodeRecord(record, RecordType::Contacts, payload);
  if (e != DecodeError::Ok) return e;

  ByteReader r(payload);
  const std::uint16_t count = r.u16();
  data::ContactBook loaded(book.capacity());
  for (std::uint16_t i = 0; i < count && r.ok(); ++i) {
    mesh::ContactId id;
    r.bytes(id.key.data(), id.key.size());
    const std::string name = r.str();
    const std::uint32_t lastHeard = r.u32();
    const bool favorite = r.u8() != 0;
    if (!r.ok()) break;
    if (loaded.upsert(id, name, lastHeard) == data::ContactBook::AddResult::Added) {
      loaded.find(id)->favorite = favorite;
    }
  }
  if (!r.ok() || r.remaining() != 0) return DecodeError::BadLength;
  book = loaded;
  return DecodeError::Ok;
}

}  // namespace m9::storage
