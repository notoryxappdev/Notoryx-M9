#pragma once
// Screen layout and display boundaries.

#include <algorithm>
#include <cstdint>

namespace m9::ui {

struct Rect {
  int x = 0;
  int y = 0;
  int w = 0;
  int h = 0;

  bool empty() const { return w <= 0 || h <= 0; }
  int right() const { return x + w; }   // exclusive
  int bottom() const { return y + h; }  // exclusive
  bool contains(int px, int py) const { return px >= x && py >= y && px < right() && py < bottom(); }
};

inline bool operator==(const Rect& a, const Rect& b) {
  return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

// Intersection of two rectangles; empty when they do not overlap.
inline Rect intersect(const Rect& a, const Rect& b) {
  const int x0 = std::max(a.x, b.x);
  const int y0 = std::max(a.y, b.y);
  const int x1 = std::min(a.right(), b.right());
  const int y1 = std::min(a.bottom(), b.bottom());
  if (x1 <= x0 || y1 <= y0) return Rect{x0, y0, 0, 0};
  return Rect{x0, y0, x1 - x0, y1 - y0};
}

// Smallest rectangle covering both (an empty side is ignored).
inline Rect unite(const Rect& a, const Rect& b) {
  if (a.empty()) return b;
  if (b.empty()) return a;
  const int x0 = std::min(a.x, b.x);
  const int y0 = std::min(a.y, b.y);
  const int x1 = std::max(a.right(), b.right());
  const int y1 = std::max(a.bottom(), b.bottom());
  return Rect{x0, y0, x1 - x0, y1 - y0};
}

inline Rect inset(const Rect& r, int by) {
  return Rect{r.x + by, r.y + by, std::max(0, r.w - 2 * by), std::max(0, r.h - 2 * by)};
}

struct ScreenLayout {
  Rect screen;
  Rect statusBar;
  Rect content;
  Rect footer;
};

inline constexpr int kStatusBarHeight = 20;
inline constexpr int kFooterHeight = 18;
inline constexpr int kPadding = 6;

inline ScreenLayout makeLayout(int width, int height) {
  ScreenLayout l;
  l.screen = Rect{0, 0, width, height};
  l.statusBar = Rect{0, 0, width, std::min(kStatusBarHeight, height)};
  const int footerTop = std::max(l.statusBar.bottom(), height - kFooterHeight);
  l.footer = Rect{0, footerTop, width, height - footerTop};
  l.content = Rect{0, l.statusBar.bottom(), width, footerTop - l.statusBar.bottom()};
  return l;
}

}  // namespace m9::ui
