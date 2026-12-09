#pragma once
// RGB565 framebuffer with clipping and dirty region tracking.
// The whole 320 x 240 screen is 150 KB, which lives in PSRAM on the M9.

#include <cstdint>
#include <string_view>
#include <vector>

#include "m9/ui/layout.h"

namespace m9::gfx {

class Framebuffer {
 public:
  Framebuffer(int width, int height);

  int width() const { return width_; }
  int height() const { return height_; }
  ui::Rect bounds() const { return ui::Rect{0, 0, width_, height_}; }
  const std::uint16_t* data() const { return pixels_.data(); }

  void clear(std::uint16_t color);
  void setPixel(int x, int y, std::uint16_t color);
  std::uint16_t pixel(int x, int y) const;  // 0 outside the buffer

  void fillRect(const ui::Rect& r, std::uint16_t color);
  void drawRect(const ui::Rect& r, std::uint16_t color);  // 1 px outline
  void hline(int x, int y, int w, std::uint16_t color);
  void vline(int x, int y, int h, std::uint16_t color);

  // 5x7 font in a 6x8 cell. Returns the width drawn in pixels.
  int drawChar(int x, int y, char c, std::uint16_t fg, int scale = 1);
  int drawText(int x, int y, std::string_view text, std::uint16_t fg, int scale = 1);
  static int textWidth(std::string_view text, int scale = 1);
  static int lineHeight(int scale = 1) { return 8 * scale; }

  // Region changed since the last markClean().
  bool dirty() const { return !dirty_.empty(); }
  ui::Rect dirtyRect() const { return dirty_; }
  void markClean() { dirty_ = ui::Rect{}; }

 private:
  void touch(const ui::Rect& r);

  int width_;
  int height_;
  std::vector<std::uint16_t> pixels_;
  ui::Rect dirty_{};
};

}  // namespace m9::gfx
