#pragma once
// Keyboard bus reader and byte decoder for the M9 keyboard coprocessor.
//
// UNVERIFIED: the coprocessor address and protocol are assumptions
// (facts "kbd.address" and "kbd.protocol"). The assumed protocol is one
// byte per key press, 0x00 when idle, with these special bytes:
//   0x08 backspace, 0x09 tab, 0x0D enter, 0x1B escape,
//   0xB4 left, 0xB5 up, 0xB6 down, 0xB7 right.
// Everything protocol specific lives in decodeKeyboardByte() so a logic
// capture of the real device only needs changes here.

#include <cstdint>

#include "m9/hal/i2c_bus.h"
#include "m9/hal/keyboard.h"
#include "m9/input/key_event.h"

namespace m9::hw {

inline constexpr std::uint8_t kKeyboardAddressAssumed = 0x5F;

inline bool decodeKeyboardByte(std::uint8_t b, input::RawKey& out) {
  using namespace input;
  switch (b) {
    case 0x00: return false;
    case 0x08: out = {raw::kBackspace, true}; return true;
    case 0x09: out = {raw::kTab, true}; return true;
    case 0x0D: out = {raw::kEnter, true}; return true;
    case 0x1B: out = {raw::kEscape, true}; return true;
    case 0xB4: out = {raw::kLeft, true}; return true;
    case 0xB5: out = {raw::kUp, true}; return true;
    case 0xB6: out = {raw::kDown, true}; return true;
    case 0xB7: out = {raw::kRight, true}; return true;
    default: break;
  }
  if (b >= 0x20 && b <= 0x7E) {
    out = {b, true};
    return true;
  }
  return false;  // unknown byte: ignore rather than guess
}

class I2cKeyboard final : public hal::IKeyboard {
 public:
  explicit I2cKeyboard(hal::II2CBus& bus, std::uint8_t address = kKeyboardAddressAssumed)
      : bus_(bus), address_(address) {}

  bool poll(input::RawKey& out) override {
    std::uint8_t b = 0;
    if (!bus_.read(address_, &b, 1)) {
      ++busErrors_;
      return false;
    }
    return decodeKeyboardByte(b, out);
  }

  std::uint32_t busErrors() const { return busErrors_; }

 private:
  hal::II2CBus& bus_;
  std::uint8_t address_;
  std::uint32_t busErrors_ = 0;
};

}  // namespace m9::hw
