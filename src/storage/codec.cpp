#include "m9/storage/codec.h"

namespace m9::storage {
namespace {
constexpr std::uint8_t kMagic0 = 'N';
constexpr std::uint8_t kMagic1 = '9';
constexpr std::size_t kHeaderSize = 6;  // magic(2) version type length(2)
constexpr std::size_t kCrcSize = 4;
}  // namespace

const char* describe(DecodeError e) {
  switch (e) {
    case DecodeError::Ok: return "ok";
    case DecodeError::TooShort: return "record too short";
    case DecodeError::BadMagic: return "not a NOTORYX M9 record";
    case DecodeError::UnsupportedVersion: return "unsupported record version";
    case DecodeError::WrongType: return "unexpected record type";
    case DecodeError::BadLength: return "record length mismatch";
    case DecodeError::BadChecksum: return "record checksum mismatch";
  }
  return "unknown";
}

std::uint32_t crc32(const std::uint8_t* data, std::size_t len) {
  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < len; ++i) {
    crc ^= data[i];
    for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

std::vector<std::uint8_t> encodeRecord(RecordType type, const std::vector<std::uint8_t>& payload) {
  ByteWriter w;
  w.u8(kMagic0);
  w.u8(kMagic1);
  w.u8(kFormatVersion);
  w.u8(static_cast<std::uint8_t>(type));
  w.u16(static_cast<std::uint16_t>(payload.size()));
  w.bytes(payload.data(), payload.size());
  const auto& d = w.data();
  w.u32(crc32(d.data(), d.size()));
  return w.take();
}

DecodeError decodeRecord(const std::vector<std::uint8_t>& record, RecordType expected,
                         std::vector<std::uint8_t>& payloadOut) {
  if (record.size() < kHeaderSize + kCrcSize) return DecodeError::TooShort;
  if (record[0] != kMagic0 || record[1] != kMagic1) return DecodeError::BadMagic;
  if (record[2] != kFormatVersion) return DecodeError::UnsupportedVersion;
  if (record[3] != static_cast<std::uint8_t>(expected)) return DecodeError::WrongType;
  const std::size_t len = static_cast<std::size_t>(record[4] | (record[5] << 8));
  if (record.size() != kHeaderSize + len + kCrcSize) return DecodeError::BadLength;
  ByteReader tail(record.data() + kHeaderSize + len, kCrcSize);
  if (tail.u32() != crc32(record.data(), kHeaderSize + len)) return DecodeError::BadChecksum;
  payloadOut.assign(record.begin() + kHeaderSize, record.begin() + kHeaderSize + len);
  return DecodeError::Ok;
}

}  // namespace m9::storage
