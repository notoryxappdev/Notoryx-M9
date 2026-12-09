#pragma once
// ST7789 LCD adapter: framebuffer to panel.
//
// The init sequence is the generic ST7789 one (fact "lcd.init", unverified).
// It must be confirmed on a real M9, in particular MADCTL rotation and
// whether colour inversion is needed (the MeshCore variant sets
// TFT_INVERT_LIGHT, which suggests it is).

#include <array>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "m9/hal/display.h"

namespace m9::hw {

namespace st7789 {
inline constexpr std::uint8_t kSwReset = 0x01;
inline constexpr std::uint8_t kSleepIn = 0x10;
inline constexpr std::uint8_t kSleepOut = 0x11;
inline constexpr std::uint8_t kInvertOn = 0x21;
inline constexpr std::uint8_t kDisplayOff = 0x28;
inline constexpr std::uint8_t kDisplayOn = 0x29;
inline constexpr std::uint8_t kColumnSet = 0x2A;
inline constexpr std::uint8_t kRowSet = 0x2B;
inline constexpr std::uint8_t kMemoryWrite = 0x2C;
inline constexpr std::uint8_t kMadctl = 0x36;
inline constexpr std::uint8_t kColorMode = 0x3A;
inline constexpr std::uint8_t kMadctlLandscape = 0x60;  // MV | MX
inline constexpr std::uint8_t kColor16Bit = 0x55;
}  // namespace st7789

class St7789Lcd final : public hal::IDisplay {
 public:
  explicit St7789Lcd(hal::IDisplayBus& bus) : bus_(bus) {}

  bool begin() override {
    using namespace st7789;
    bus_.writeCommand(kSwReset);
    bus_.delayMs(150);
    bus_.writeCommand(kSleepOut);
    bus_.delayMs(120);
    command(kColorMode, {kColor16Bit});
    command(kMadctl, {kMadctlLandscape});
    bus_.writeCommand(kInvertOn);
    bus_.writeCommand(kDisplayOn);
    bus_.delayMs(20);
    setBrightness(brightness_);
    started_ = true;
    return true;
  }

  void present(gfx::Framebuffer& fb, bool full = false) override {
    if (!started_) return;
    const ui::Rect area = full ? fb.bounds() : ui::intersect(fb.dirtyRect(), fb.bounds());
    if (area.empty()) return;
    setWindow(area);
    bus_.writeCommand(st7789::kMemoryWrite);
    // Panel expects big endian RGB565; send one row at a time.
    row_.resize(static_cast<std::size_t>(area.w) * 2);
    const std::uint16_t* px = fb.data();
    for (int y = area.y; y < area.bottom(); ++y) {
      for (int x = 0; x < area.w; ++x) {
        const std::uint16_t c = px[static_cast<std::size_t>(y) * fb.width() + area.x + x];
        row_[static_cast<std::size_t>(x) * 2] = static_cast<std::uint8_t>(c >> 8);
        row_[static_cast<std::size_t>(x) * 2 + 1] = static_cast<std::uint8_t>(c & 0xFF);
      }
      bus_.writeData(row_.data(), row_.size());
    }
    fb.markClean();
  }

  void setBrightness(std::uint8_t level) override {
    brightness_ = level;
    if (!asleep_) bus_.setBacklight(level);
  }

  void sleep(bool on) override {
    asleep_ = on;
    if (on) {
      bus_.setBacklight(0);
      bus_.writeCommand(st7789::kDisplayOff);
      bus_.writeCommand(st7789::kSleepIn);
    } else {
      bus_.writeCommand(st7789::kSleepOut);
      bus_.delayMs(120);
      bus_.writeCommand(st7789::kDisplayOn);
      bus_.setBacklight(brightness_);
    }
  }

  std::uint8_t brightness() const { return brightness_; }
  bool asleep() const { return asleep_; }

 private:
  void command(std::uint8_t cmd, std::initializer_list<std::uint8_t> data) {
    bus_.writeCommand(cmd);
    std::vector<std::uint8_t> buf(data);
    bus_.writeData(buf.data(), buf.size());
  }

  void setWindow(const ui::Rect& r) {
    const int x1 = r.right() - 1;
    const int y1 = r.bottom() - 1;
    command(st7789::kColumnSet, {hi(r.x), lo(r.x), hi(x1), lo(x1)});
    command(st7789::kRowSet, {hi(r.y), lo(r.y), hi(y1), lo(y1)});
  }

  static std::uint8_t hi(int v) { return static_cast<std::uint8_t>((v >> 8) & 0xFF); }
  static std::uint8_t lo(int v) { return static_cast<std::uint8_t>(v & 0xFF); }

  hal::IDisplayBus& bus_;
  std::vector<std::uint8_t> row_;
  std::uint8_t brightness_ = 128;
  bool started_ = false;
  bool asleep_ = false;
};

}  // namespace m9::hw
