// Serialization, persistent storage, contact persistence.

#include <string>

#include "fakes.h"
#include "m9/storage/codec.h"
#include "m9/storage/contact_store.h"
#include "m9/storage/kv_store.h"
#include "test_framework.h"

using namespace m9;
using namespace m9::storage;

TEST(crc32_known_value) {
  const std::string s = "123456789";
  CHECK_EQ(crc32(reinterpret_cast<const std::uint8_t*>(s.data()), s.size()), 0xCBF43926u);
}

TEST(byte_reader_writer_round_trip) {
  ByteWriter w;
  w.u8(0xAB);
  w.u16(0x1234);
  w.u32(0xDEADBEEF);
  w.str("node");
  ByteReader r(w.data());
  CHECK_EQ(r.u8(), 0xAB);
  CHECK_EQ(r.u16(), 0x1234);
  CHECK_EQ(r.u32(), 0xDEADBEEFu);
  CHECK_EQ(r.str(), std::string("node"));
  CHECK(r.ok());
  CHECK_EQ(r.remaining(), 0u);
  r.u8();  // overrun
  CHECK(!r.ok());
}

TEST(record_envelope_detects_damage) {
  const std::vector<std::uint8_t> payload = {1, 2, 3};
  auto rec = encodeRecord(RecordType::Settings, payload);
  std::vector<std::uint8_t> out;
  CHECK(decodeRecord(rec, RecordType::Settings, out) == DecodeError::Ok);
  CHECK(out == payload);
  CHECK(decodeRecord(rec, RecordType::Contacts, out) == DecodeError::WrongType);

  auto flipped = rec;
  flipped[7] ^= 0x01;
  CHECK(decodeRecord(flipped, RecordType::Settings, out) == DecodeError::BadChecksum);

  auto magic = rec;
  magic[0] = 'X';
  CHECK(decodeRecord(magic, RecordType::Settings, out) == DecodeError::BadMagic);

  auto version = rec;
  version[2] = 99;
  CHECK(decodeRecord(version, RecordType::Settings, out) == DecodeError::UnsupportedVersion);

  auto shortRec = rec;
  shortRec.pop_back();
  CHECK(decodeRecord(shortRec, RecordType::Settings, out) == DecodeError::BadLength);
  CHECK(decodeRecord({1, 2}, RecordType::Settings, out) == DecodeError::TooShort);
}

TEST(memory_store_enforces_nvs_keys) {
  MemoryStore s;
  CHECK(isValidKey("contacts"));
  CHECK(!isValidKey(""));
  CHECK(!isValidKey("this-key-is-too-long"));
  CHECK(!isValidKey("has space"));
  CHECK(s.put("k", {1}));
  CHECK(!s.put("this-key-is-too-long", {1}));
  std::vector<std::uint8_t> v;
  CHECK(s.get("k", v) && v.size() == 1);
  CHECK(s.remove("k"));
  CHECK(!s.get("k", v));
}

TEST(contacts_persist_and_restore) {
  data::ContactBook book(10);
  const auto a = m9test::makeId(10);
  const auto b = m9test::makeId(20);
  book.upsert(a, "Alpha", 100);
  book.upsert(b, "Bravo", 200);
  book.find(b)->favorite = true;
  MemoryStore store;
  CHECK(saveContacts(book, store));

  data::ContactBook restored(10);
  CHECK(loadContacts(restored, store) == DecodeError::Ok);
  CHECK_EQ(restored.size(), 2u);
  CHECK(restored.find(a) != nullptr);
  CHECK_EQ(restored.find(a)->name, std::string("Alpha"));
  CHECK_EQ(restored.find(a)->lastHeard, 100u);
  CHECK(restored.find(b)->favorite);
  CHECK(restored.find(b)->id == b);  // full 32 byte identifier survives
}

TEST(corrupt_contacts_are_rejected_not_loaded) {
  data::ContactBook book;
  book.upsert(m9test::makeId(1), "Alpha");
  MemoryStore store;
  saveContacts(book, store);
  (*store.raw(kContactsKey))[10] ^= 0xFF;

  data::ContactBook target;
  target.upsert(m9test::makeId(9), "Keep");
  CHECK(loadContacts(target, store) == DecodeError::BadChecksum);
  CHECK_EQ(target.size(), 1u);  // untouched
  CHECK(target.find(m9test::makeId(9)) != nullptr);

  MemoryStore empty;
  CHECK(loadContacts(target, empty) == DecodeError::TooShort);
}
