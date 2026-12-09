#pragma once
// Keyboard events.
//
// RawKey is what the keyboard driver reports (one physical key).
// KeyEvent is what the application sees after Shift and Fn are applied.

#include <cstdint>

namespace m9::input {

// Raw codes. Printable keys use their lower case ASCII value.
namespace raw {
inline constexpr std::uint8_t kNone = 0x00;
inline constexpr std::uint8_t kBackspace = 0x08;
inline constexpr std::uint8_t kTab = 0x09;
inline constexpr std::uint8_t kEnter = 0x0D;
inline constexpr std::uint8_t kEscape = 0x1B;
inline constexpr std::uint8_t kShift = 0x80;
inline constexpr std::uint8_t kFn = 0x81;
inline constexpr std::uint8_t kSym = 0x82;
inline constexpr std::uint8_t kUp = 0x90;
inline constexpr std::uint8_t kDown = 0x91;
inline constexpr std::uint8_t kLeft = 0x92;
inline constexpr std::uint8_t kRight = 0x93;
}  // namespace raw

struct RawKey {
  std::uint8_t code = raw::kNone;
  bool pressed = true;
};

enum class KeyCode : std::uint8_t {
  None,
  Char,
  Enter,
  Backspace,
  Escape,
  Tab,
  Up,
  Down,
  Left,
  Right,
};

struct KeyEvent {
  KeyCode code = KeyCode::None;
  char ch = 0;  // set when code == KeyCode::Char
};

inline constexpr bool operator==(const KeyEvent& a, const KeyEvent& b) {
  return a.code == b.code && a.ch == b.ch;
}

}  // namespace m9::input
