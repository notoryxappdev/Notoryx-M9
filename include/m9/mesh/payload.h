#pragma once
// Message payload validation.
//
// Text must be non blank, valid UTF-8, free of control characters, and fit
// in one mesh text packet. kMaxTextBytes matches the 160 byte text limit
// used by MeshCore companion firmware; re-check it when the native MeshCore
// revision is pinned.

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace m9::mesh {

inline constexpr std::size_t kMaxTextBytes = 160;

// The device's mesh name: "NOTORYX-" and 8 hex digits of its public key.
inline constexpr const char* kNodeNamePrefix = "NOTORYX-";
inline constexpr std::size_t kNodeNameBytes = 16;
// MeshCore sends channel text as "<name>: <text>" within kMaxTextBytes and
// cuts anything longer, so channel messages have less room.
inline constexpr std::size_t kChannelPrefixBytes = kNodeNameBytes + 2;
inline constexpr std::size_t kMaxChannelTextBytes = kMaxTextBytes - kChannelPrefixBytes;

enum class PayloadError : std::uint8_t {
  Ok,
  Empty,
  TooLong,
  InvalidUtf8,
  ControlCharacter,
};

inline const char* describe(PayloadError e) {
  switch (e) {
    case PayloadError::Ok: return "ok";
    case PayloadError::Empty: return "message is empty";
    case PayloadError::TooLong: return "message is too long";
    case PayloadError::InvalidUtf8: return "message has invalid characters";
    case PayloadError::ControlCharacter: return "message has control characters";
  }
  return "unknown";
}

// Length in bytes of the UTF-8 sequence starting at s[i], or 0 if invalid.
inline std::size_t utf8SequenceLength(std::string_view s, std::size_t i) {
  const auto b0 = static_cast<std::uint8_t>(s[i]);
  std::size_t len = 0;
  std::uint32_t cp = 0;
  if (b0 < 0x80) return 1;
  if ((b0 & 0xE0) == 0xC0) { len = 2; cp = b0 & 0x1F; }
  else if ((b0 & 0xF0) == 0xE0) { len = 3; cp = b0 & 0x0F; }
  else if ((b0 & 0xF8) == 0xF0) { len = 4; cp = b0 & 0x07; }
  else return 0;
  if (i + len > s.size()) return 0;
  for (std::size_t k = 1; k < len; ++k) {
    const auto b = static_cast<std::uint8_t>(s[i + k]);
    if ((b & 0xC0) != 0x80) return 0;
    cp = (cp << 6) | (b & 0x3F);
  }
  // Reject overlong forms, surrogates and values past U+10FFFF.
  if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000)) return 0;
  if (cp >= 0xD800 && cp <= 0xDFFF) return 0;
  if (cp > 0x10FFFF) return 0;
  return len;
}

inline PayloadError validateText(std::string_view text, std::size_t maxBytes = kMaxTextBytes) {
  if (text.size() > maxBytes) return PayloadError::TooLong;
  bool sawVisible = false;
  for (std::size_t i = 0; i < text.size();) {
    const auto b = static_cast<std::uint8_t>(text[i]);
    if (b < 0x20 || b == 0x7F) return PayloadError::ControlCharacter;
    const std::size_t len = utf8SequenceLength(text, i);
    if (len == 0) return PayloadError::InvalidUtf8;
    if (len > 1 || b != ' ') sawVisible = true;
    i += len;
  }
  return sawVisible ? PayloadError::Ok : PayloadError::Empty;
}

}  // namespace m9::mesh
