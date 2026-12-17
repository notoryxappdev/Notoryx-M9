#include "m9/ui/home_screen.h"

#include <algorithm>
#include <string>

#include "m9/ui/layout.h"
#include "m9/ui/palette.h"

namespace m9::ui {
namespace {

constexpr int kRowHeight = 22;

int textY(const Rect& r, int scale = 1) { return r.y + (r.h - gfx::Framebuffer::lineHeight(scale)) / 2 + 1; }

std::string fitText(const std::string& s, int maxWidth, int scale = 1) {
  const int maxChars = std::max(0, maxWidth / (6 * scale));
  if (static_cast<int>(s.size()) <= maxChars) return s;
  if (maxChars <= 2) return s.substr(0, static_cast<std::size_t>(maxChars));
  return s.substr(0, static_cast<std::size_t>(maxChars - 2)) + "..";
}

void drawRow(gfx::Framebuffer& fb, const Rect& row, const std::string& label, bool selected) {
  fb.fillRect(row, selected ? role::kSelection : role::kSurface);
  fb.drawText(row.x + kPadding, textY(row, 1), fitText(label, row.w - 2 * kPadding),
              selected ? role::kSelectionText : role::kText, 1);
}

}  // namespace

void drawStatusBar(gfx::Framebuffer& fb, const StatusModel& s) {
  const ScreenLayout l = makeLayout(fb.width(), fb.height());
  fb.fillRect(l.statusBar, role::kSurface);
  fb.hline(0, l.statusBar.bottom() - 1, l.statusBar.w, role::kBorder);
  const int y = textY(l.statusBar);
  fb.drawText(kPadding, y, editionShortName(s.edition), role::kText);

  std::string right = s.meshOnline ? "MESH" : "OFFLINE";
  if (s.pendingSends > 0) right = std::to_string(s.pendingSends) + " OUT  " + right;
  if (s.unread > 0) right = std::to_string(s.unread) + " NEW  " + right;
  right += "  ";
  right += s.batteryPercent >= 0 ? std::to_string(s.batteryPercent) + "%" : std::string("--%");
  fb.drawText(l.statusBar.right() - kPadding - gfx::Framebuffer::textWidth(right), y, right,
              s.meshOnline ? role::kText : role::kTextMuted);
}

void drawFooter(gfx::Framebuffer& fb, const std::string& hints) {
  const ScreenLayout l = makeLayout(fb.width(), fb.height());
  fb.fillRect(l.footer, role::kBackground);
  fb.hline(0, l.footer.y, l.footer.w, role::kBorder);
  fb.drawText(kPadding, textY(l.footer), fitText(hints, l.footer.w - 2 * kPadding), role::kTextMuted);
}

void drawHome(gfx::Framebuffer& fb, const StatusModel& status, const Menu& menu) {
  const ScreenLayout l = makeLayout(fb.width(), fb.height());
  fb.clear(role::kBackground);
  drawStatusBar(fb, status);

  // Wordmark
  const std::string mark = "NOTORYX";
  const int scale = 3;
  const int markY = l.content.y + 10;
  fb.drawText((fb.width() - gfx::Framebuffer::textWidth(mark, scale)) / 2, markY, mark, role::kText, scale);
  const std::string sub = status.edition == Edition::Pro ? "BLACKOUT  PRO" : "BLACKOUT  CORE";
  const int subY = markY + gfx::Framebuffer::lineHeight(scale) + 4;
  fb.drawText((fb.width() - gfx::Framebuffer::textWidth(sub)) / 2, subY, sub, role::kTextMuted);

  // Menu
  Rect row{kPadding * 2, subY + 16, fb.width() - kPadding * 4, kRowHeight - 2};
  for (std::size_t i = 0; i < menu.visibleCount(); ++i) {
    const std::size_t idx = menu.firstVisible() + i;
    drawRow(fb, row, menu.items()[idx].label, idx == menu.selected());
    row.y += kRowHeight;
    if (row.bottom() > l.content.bottom()) break;
  }
  drawFooter(fb, "UP/DOWN select   ENTER open");
}

void drawList(gfx::Framebuffer& fb, const StatusModel& status, const ListScreenModel& m) {
  const ScreenLayout l = makeLayout(fb.width(), fb.height());
  fb.clear(role::kBackground);
  drawStatusBar(fb, status);
  fb.drawText(kPadding, l.content.y + 6, m.title, role::kText, 2);

  const int top = l.content.y + 6 + gfx::Framebuffer::lineHeight(2) + 6;
  if (m.rows.empty()) {
    fb.drawText(kPadding, top + 4, m.emptyText, role::kTextMuted);
  } else {
    const int perPage = std::max(1, (l.content.bottom() - top) / kRowHeight);
    const std::size_t first =
        m.selected >= static_cast<std::size_t>(perPage) ? m.selected + 1 - static_cast<std::size_t>(perPage) : 0;
    Rect row{kPadding, top, fb.width() - 2 * kPadding, kRowHeight - 2};
    for (std::size_t i = first; i < m.rows.size() && row.bottom() <= l.content.bottom(); ++i) {
      drawRow(fb, row, m.rows[i], i == m.selected);
      row.y += kRowHeight;
    }
  }
  drawFooter(fb, "ENTER open   HOME back");
}

void drawCompose(gfx::Framebuffer& fb, const StatusModel& status, const std::string& to,
                 const std::string& text, std::size_t cursor, std::size_t remaining,
                 const std::string& notice) {
  const ScreenLayout l = makeLayout(fb.width(), fb.height());
  fb.clear(role::kBackground);
  drawStatusBar(fb, status);
  fb.drawText(kPadding, l.content.y + 6, fitText("TO  " + to, fb.width() - 2 * kPadding), role::kTextMuted);

  const Rect box{kPadding, l.content.y + 20, fb.width() - 2 * kPadding, l.content.h - 40};
  fb.fillRect(box, role::kSurface);
  fb.drawRect(box, role::kBorder);

  // Wrap by character into the box.
  const int cols = std::max(1, (box.w - 8) / 6);
  const int lineH = 10;
  for (std::size_t i = 0; i <= text.size(); ++i) {
    const int line = static_cast<int>(i) / cols;
    const int col = static_cast<int>(i) % cols;
    const int x = box.x + 4 + col * 6;
    const int y = box.y + 4 + line * lineH;
    if (y + 8 > box.bottom()) break;
    if (i < text.size()) fb.drawChar(x, y, text[i], role::kText);
    if (i == cursor) fb.vline(x - 1, y - 1, 9, role::kText);
  }

  const std::string left = std::to_string(remaining) + " left";
  fb.drawText(box.right() - gfx::Framebuffer::textWidth(left), box.bottom() + 4, left, role::kTextMuted);
  if (!notice.empty()) fb.drawText(kPadding, box.bottom() + 4, fitText(notice, box.w / 2), role::kText);
  drawFooter(fb, "ENTER send   HOME back");
}

}  // namespace m9::ui
