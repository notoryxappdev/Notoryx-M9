#pragma once
// Driver for the M9 keyboard coprocessor (an STC8H on its own I2C bus).
//
// How it works, from Meshtastic's M9 support (see docs/hardware.md):
//   - The coprocessor answers at 0x6C on board V1 and 0x6D on board V2.
//   - Its INT line idles low and rises once per key press.
//   - The key code is then read from a register.
//
// The register may keep returning the last key, so poll() reads it only after
// notifyKeyPress() reported an INT edge, and returns at most one key per
// press. Reading until zero could repeat one key forever.
//
// UNVERIFIED on a physical unit (fact "kbd.protocol"), in particular the key
// register. Everything that depends on key codes is in decodeKeyboardByte().

#include <cstdint>

#include "m9/hal/i2c_bus.h"
#include "m9/hal/keyboard.h"
#include "m9/input/key_event.h"

namespace m9::hw {

inline constexpr std::uint8_t kKeyboardAddressV1 = 0x6C;
inline constexpr std::uint8_t kKeyboardAddressV2 = 0x6D;

inline constexpr std::uint8_t kKeyboardRegKey = 0x01;
inline constexpr std::uint8_t kKeyboardRegLongPress = 0x03;  // milliseconds, big endian
inline constexpr std::uint16_t kKeyboardLongPressMs = 700;

inline bool decodeKeyboardByte(std::uint8_t b, input::RawKey& out) {
  using namespace input;
  switch (b) {
    case 0x08:  // delete
    case 0x89:  // delete, long press
      out = {raw::kBackspace, true};
      return true;
    case 0x0D: out = {raw::kEnter, true}; return true;
    case 0x82: out = {raw::kEscape, true}; return true;  // Home key: there is no Escape key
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
  // Includes keys with no function here yet: 0x81 mute, 0x83 time,
  // 0x84 flashlight, 0x85 and 0x86 FM, 0x87 preset, 0x88 invalid.
  return false;
}

class I2cKeyboard final : public hal::IKeyboard {
 public:
  explicit I2cKeyboard(hal::II2CBus& bus) : bus_(bus) {}

  // Finds the coprocessor and configures it. Returns false when nothing
  // answers; it is safe to call again later.
  bool begin() {
    address_ = 0;
    for (const std::uint8_t candidate : {kKeyboardAddressV1, kKeyboardAddressV2}) {
      const std::uint8_t config[] = {kKeyboardRegLongPress,
                                     static_cast<std::uint8_t>(kKeyboardLongPressMs >> 8),
                                     static_cast<std::uint8_t>(kKeyboardLongPressMs & 0xFF)};
      if (bus_.write(candidate, config, sizeof(config))) {
        address_ = candidate;
        return true;
      }
    }
    return false;
  }

  bool ready() const { return address_ != 0; }
  std::uint8_t address() const { return address_; }

  // Call from the main loop when the INT line has risen.
  void notifyKeyPress() { attemptsLeft_ = kReadAttempts; }

  bool poll(input::RawKey& out) override {
    if (!ready() || attemptsLeft_ == 0) return false;
    std::uint8_t b = 0;
    if (!bus_.readRegister(address_, kKeyboardRegKey, &b, 1)) {
      ++busErrors_;
      --attemptsLeft_;  // try again on the next poll, a few times at most
      return false;
    }
    attemptsLeft_ = 0;
    lastCode_ = b;
    ++keysRead_;
    return decodeKeyboardByte(b, out);
  }

  std::uint32_t busErrors() const { return busErrors_; }
  std::uint32_t keysRead() const { return keysRead_; }
  // Last byte read, before decoding. For bring up.
  std::uint8_t lastCode() const { return lastCode_; }

 private:
  static constexpr std::uint8_t kReadAttempts = 3;

  hal::II2CBus& bus_;
  std::uint8_t address_ = 0;
  std::uint8_t attemptsLeft_ = 0;
  std::uint8_t lastCode_ = 0;
  std::uint32_t busErrors_ = 0;
  std::uint32_t keysRead_ = 0;
};

}  // namespace m9::hw
