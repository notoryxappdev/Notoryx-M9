// Framebuffer, font, LCD adapter, screens.

#include "fakes.h"
#include "m9/gfx/framebuffer.h"
#include "m9/hw/lcd_st7789.h"
#include "m9/ui/font5x7.h"
#include "m9/ui/home_screen.h"
#include "m9/ui/palette.h"
#include "test_framework.h"

using namespace m9;

TEST(framebuffer_clips_and_tracks_dirty) {
  gfx::Framebuffer fb(10, 8);
  CHECK(!fb.dirty());
  fb.setPixel(3, 4, 0x1234);
  CHECK_EQ(fb.pixel(3, 4), 0x1234);
  CHECK(fb.dirtyRect() == (ui::Rect{3, 4, 1, 1}));
  fb.setPixel(-1, 0, 0xFFFF);  // ignored
  fb.setPixel(10, 0, 0xFFFF);  // ignored
  CHECK_EQ(fb.pixel(-1, 0), 0);
  fb.markClean();
  fb.fillRect(ui::Rect{8, 6, 10, 10}, 0xAAAA);  // partly off screen
  CHECK_EQ(fb.pixel(9, 7), 0xAAAA);
  CHECK(fb.dirtyRect() == (ui::Rect{8, 6, 2, 2}));
}

TEST(framebuffer_outline_rect) {
  gfx::Framebuffer fb(10, 10);
  fb.drawRect(ui::Rect{1, 1, 5, 4}, 7);
  CHECK_EQ(fb.pixel(1, 1), 7);
  CHECK_EQ(fb.pixel(5, 4), 7);
  CHECK_EQ(fb.pixel(3, 2), 0);  // inside stays empty
}

TEST(font_covers_ascii_and_draws) {
  CHECK_EQ(ui::glyph('A')[0], 0x7E);
  CHECK_EQ(ui::glyph(' ')[2], 0x00);
  CHECK(ui::glyph('\x01') == ui::glyph('?'));
  gfx::Framebuffer fb(12, 8);
  const int w = fb.drawChar(0, 0, '|', 9);
  CHECK_EQ(w, 6);
  for (int y = 0; y < 7; ++y) CHECK_EQ(fb.pixel(2, y), 9);  // '|' is column 2
  CHECK_EQ(fb.pixel(0, 0), 0);
  CHECK_EQ(gfx::Framebuffer::textWidth("abc", 2), 36);
}

TEST(lcd_init_and_full_present) {
  m9test::RecordingDisplayBus bus;
  hw::St7789Lcd lcd(bus);
  gfx::Framebuffer fb(4, 3);
  lcd.present(fb, true);  // before begin(): nothing sent
  CHECK(bus.ops.empty());
  CHECK(lcd.begin());
  CHECK_EQ(bus.countCommand(hw::st7789::kSleepOut), 1u);
  CHECK_EQ(bus.countCommand(hw::st7789::kDisplayOn), 1u);
  bus.ops.clear();
  fb.clear(0xF800);
  lcd.present(fb, true);
  CHECK_EQ(bus.countCommand(hw::st7789::kMemoryWrite), 1u);
  CHECK_EQ(bus.dataBytes(), 8u + 4u * 3u * 2u);  // two window commands + pixels
  // Pixels go out big endian.
  const auto& last = bus.ops.back().bytes;
  CHECK_EQ(last[0], 0xF8);
  CHECK_EQ(last[1], 0x00);
  CHECK(!fb.dirty());
}

TEST(lcd_partial_present_sends_dirty_window) {
  m9test::RecordingDisplayBus bus;
  hw::St7789Lcd lcd(bus);
  lcd.begin();
  gfx::Framebuffer fb(320, 240);
  fb.markClean();
  fb.fillRect(ui::Rect{10, 20, 3, 2}, 0x1111);
  bus.ops.clear();
  lcd.present(fb);
  // Column window 10..12
  CHECK(bus.ops[0].command && bus.ops[0].bytes[0] == hw::st7789::kColumnSet);
  CHECK(bus.ops[1].bytes == (std::vector<std::uint8_t>{0, 10, 0, 12}));
  CHECK(bus.ops[3].bytes == (std::vector<std::uint8_t>{0, 20, 0, 21}));
  CHECK_EQ(bus.dataBytes(), 8u + 3u * 2u * 2u);
  bus.ops.clear();
  lcd.present(fb);  // nothing dirty, nothing sent
  CHECK(bus.ops.empty());
}

TEST(lcd_backlight_and_sleep) {
  m9test::RecordingDisplayBus bus;
  hw::St7789Lcd lcd(bus);
  lcd.begin();
  lcd.setBrightness(200);
  CHECK_EQ(bus.backlight, 200);
  lcd.sleep(true);
  CHECK_EQ(bus.backlight, 0);
  CHECK(lcd.asleep());
  lcd.setBrightness(50);  // remembered while asleep
  CHECK_EQ(bus.backlight, 0);
  lcd.sleep(false);
  CHECK_EQ(bus.backlight, 50);
}

TEST(home_screen_uses_blackout_roles) {
  gfx::Framebuffer fb(320, 240);
  ui::Menu menu(ui::mainMenuItems(Edition::Core), 5);
  ui::StatusModel status;
  status.edition = Edition::Core;
  ui::drawHome(fb, status, menu);
  CHECK_EQ(fb.pixel(160, 2), ui::role::kSurface);           // status bar
  CHECK_EQ(fb.pixel(1, 120), ui::role::kBackground);        // margin
  CHECK_EQ(fb.pixel(160, ui::kStatusBarHeight - 1), ui::role::kBorder);
  // Every pixel is one of the BLACKOUT colors.
  for (int y = 0; y < 240; ++y)
    for (int x = 0; x < 320; ++x) CHECK(ui::isNeutral(fb.pixel(x, y)));
}

TEST(core_menu_has_no_pro_entries) {
  bool coreHasDiag = false;
  for (const auto& i : ui::mainMenuItems(Edition::Core)) coreHasDiag |= i.target == ui::ScreenId::Diagnostics;
  bool proHasDiag = false;
  for (const auto& i : ui::mainMenuItems(Edition::Pro)) proHasDiag |= i.target == ui::ScreenId::Diagnostics;
  CHECK(!coreHasDiag);
  CHECK(proHasDiag);
}
