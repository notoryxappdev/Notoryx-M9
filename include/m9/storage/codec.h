#pragma once
// Storage serialization and decoding.
//
// Records are stored in a small envelope:
//   'N' '9' | format version (u8) | record type (u8) | length (u16 LE)
//   | payload | CRC-32 of everything before it (u32 LE)
// A bad magic, version, type, length or checksum is reported, never
// silently accepted, so corrupted flash cannot load as garbage.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace m9::storage {

inline constexpr std::uint8_t kFormatVersion = 1;

enum class RecordType : std::uint8_t {
  Contacts = 1,
  Settings = 2,
  History = 3,
  Identity = 4,
};

enum class DecodeError : std::uint8_t {
  Ok,
  TooShort,
  BadMagic,
  UnsupportedVersion,
  WrongType,
  BadLength,
  BadChecksum,
};

const char* describe(DecodeError e);

std::uint32_t crc32(const std::uint8_t* data, std::size_t len);

class ByteWriter {
 public:
  void u8(std::uint8_t v) { buf_.push_back(v); }
  void u16(std::uint16_t v) {
    u8(static_cast<std::uint8_t>(v));
    u8(static_cast<std::uint8_t>(v >> 8));
  }
  void u32(std::uint32_t v) {
    u16(static_cast<std::uint16_t>(v));
    u16(static_cast<std::uint16_t>(v >> 16));
  }
  void bytes(const std::uint8_t* p, std::size_t n) { buf_.insert(buf_.end(), p, p + n); }
  // Strings longer than 255 bytes are cut to 255.
  void str(std::string_view s) {
    const std::size_t n = s.size() > 255 ? 255 : s.size();
    u8(static_cast<std::uint8_t>(n));
    bytes(reinterpret_cast<const std::uint8_t*>(s.data()), n);
  }
  const std::vector<std::uint8_t>& data() const { return buf_; }
  std::vector<std::uint8_t> take() { return std::move(buf_); }

 private:
  std::vector<std::uint8_t> buf_;
};

// Reads with bounds checks. After any overrun ok() is false and every
// later read returns zero values.
class ByteReader {
 public:
  ByteReader(const std::uint8_t* p, std::size_t n) : p_(p), n_(n) {}
  explicit ByteReader(const std::vector<std::uint8_t>& v) : ByteReader(v.data(), v.size()) {}

  std::uint8_t u8() {
    if (!need(1)) return 0;
    return p_[pos_++];
  }
  std::uint16_t u16() {
    const std::uint16_t lo = u8();
    const std::uint16_t hi = u8();
    return static_cast<std::uint16_t>(lo | (hi << 8));
  }
  std::uint32_t u32() {
    const std::uint32_t lo = u16();
    const std::uint32_t hi = u16();
    return lo | (hi << 16);
  }
  bool bytes(std::uint8_t* out, std::size_t n) {
    if (!need(n)) return false;
    for (std::size_t i = 0; i < n; ++i) out[i] = p_[pos_ + i];
    pos_ += n;
    return true;
  }
  std::string str() {
    const std::size_t n = u8();
    if (!need(n)) return {};
    std::string s(reinterpret_cast<const char*>(p_ + pos_), n);
    pos_ += n;
    return s;
  }
  bool ok() const { return ok_; }
  std::size_t remaining() const { return ok_ ? n_ - pos_ : 0; }

 private:
  bool need(std::size_t k) {
    if (!ok_ || n_ - pos_ < k) {
      ok_ = false;
      return false;
    }
    return true;
  }
  const std::uint8_t* p_;
  std::size_t n_;
  std::size_t pos_ = 0;
  bool ok_ = true;
};

std::vector<std::uint8_t> encodeRecord(RecordType type, const std::vector<std::uint8_t>& payload);
DecodeError decodeRecord(const std::vector<std::uint8_t>& record, RecordType expected,
                         std::vector<std::uint8_t>& payloadOut);

}  // namespace m9::storage
