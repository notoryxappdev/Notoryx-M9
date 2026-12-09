#include "m9/gfx/framebuffer.h"

#include <algorithm>

#include "m9/ui/font5x7.h"

namespace m9::gfx {

Framebuffer::Framebuffer(int width, int height)
    : width_(std::max(0, width)),
      height_(std::max(0, height)),
      pixels_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), 0) {}

void Framebuffer::touch(const ui::Rect& r) {
  const ui::Rect clipped = ui::intersect(r, bounds());
  if (!clipped.empty()) dirty_ = ui::unite(dirty_, clipped);
}

void Framebuffer::clear(std::uint16_t color) {
  std::fill(pixels_.begin(), pixels_.end(), color);
  touch(bounds());
}

void Framebuffer::setPixel(int x, int y, std::uint16_t color) {
  if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
  pixels_[static_cast<std::size_t>(y) * width_ + x] = color;
  touch(ui::Rect{x, y, 1, 1});
}

std::uint16_t Framebuffer::pixel(int x, int y) const {
  if (x < 0 || y < 0 || x >= width_ || y >= height_) return 0;
  return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

void Framebuffer::fillRect(const ui::Rect& r, std::uint16_t color) {
  const ui::Rect c = ui::intersect(r, bounds());
  if (c.empty()) return;
  for (int y = c.y; y < c.bottom(); ++y) {
    auto row = pixels_.begin() + static_cast<std::ptrdiff_t>(y) * width_;
    std::fill(row + c.x, row + c.right(), color);
  }
  touch(c);
}

void Framebuffer::hline(int x, int y, int w, std::uint16_t color) { fillRect(ui::Rect{x, y, w, 1}, color); }

void Framebuffer::vline(int x, int y, int h, std::uint16_t color) { fillRect(ui::Rect{x, y, 1, h}, color); }

void Framebuffer::drawRect(const ui::Rect& r, std::uint16_t color) {
  if (r.empty()) return;
  hline(r.x, r.y, r.w, color);
  hline(r.x, r.bottom() - 1, r.w, color);
  vline(r.x, r.y, r.h, color);
  vline(r.right() - 1, r.y, r.h, color);
}

int Framebuffer::drawChar(int x, int y, char c, std::uint16_t fg, int scale) {
  if (scale < 1) scale = 1;
  const std::uint8_t* cols = ui::glyph(c);
  for (int col = 0; col < 5; ++col) {
    const std::uint8_t bits = cols[col];
    for (int row = 0; row < 7; ++row) {
      if (bits & (1u << row)) {
        fillRect(ui::Rect{x + col * scale, y + row * scale, scale, scale}, fg);
      }
    }
  }
  return 6 * scale;
}

int Framebuffer::drawText(int x, int y, std::string_view text, std::uint16_t fg, int scale) {
  int cx = x;
  for (char c : text) cx += drawChar(cx, y, c, fg, scale);
  return cx - x;
}

int Framebuffer::textWidth(std::string_view text, int scale) {
  if (scale < 1) scale = 1;
  return static_cast<int>(text.size()) * 6 * scale;
}

}  // namespace m9::gfx
