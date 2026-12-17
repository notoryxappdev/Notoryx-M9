// Editions, palette, hardware verification gate, layout.

#include <string>

#include "m9/edition.h"
#include "m9/hw/pins.h"
#include "m9/hw/verification.h"
#include "m9/ui/layout.h"
#include "m9/ui/palette.h"
#include "test_framework.h"

using namespace m9;

TEST(edition_features_differ) {
  CHECK(featuresFor(Edition::Core).messaging);
  CHECK(!featuresFor(Edition::Core).networkDiagnostics);
  CHECK(featuresFor(Edition::Pro).networkDiagnostics);
  CHECK(featuresFor(Edition::Pro).dataExport);
  CHECK_EQ(std::string(editionName(Edition::Pro)), std::string("NOTORYX PRO"));
  CHECK_EQ(std::string(editionShortName(Edition::Core)), std::string("CORE"));
}

TEST(edition_build_flag) {
#if defined(NOTORYX_EDITION_PRO) && NOTORYX_EDITION_PRO
  CHECK(kEdition == Edition::Pro);
#else
  CHECK(kEdition == Edition::Core);
#endif
}

TEST(palette_matches_blackout_spec) {
  using namespace ui;
  CHECK_EQ(palette::kMatteBlack, rgb565(0x08, 0x08, 0x08));
  CHECK_EQ(palette::kFrostWhite, rgb565(0xE8, 0xE8, 0xE8));
  CHECK_EQ(rgb565(0xFF, 0xFF, 0xFF), 0xFFFF);
  CHECK_EQ(rgb565(0, 0, 0), 0x0000);
  // Monochrome only: no blue or orange accents anywhere in the palette.
  for (auto c : {palette::kMatteBlack, palette::kTacticalCharcoal, palette::kGunmetalGray,
                 palette::kIndustrialSteel, palette::kFrostWhite}) {
    CHECK(isNeutral(c));
  }
  CHECK(!isNeutral(rgb565(0x00, 0x00, 0xFF)));
  CHECK(!isNeutral(rgb565(0xFF, 0x80, 0x00)));
  // Text must stand out from the background.
  CHECK(role::kText != role::kBackground);
}

TEST(verification_gate_blocks_unverified) {
  const char* lcd[] = {"lcd.pins", "lcd.geometry"};
  CHECK(hw::driverAllowed(lcd, 2, false));
  const char* kbd[] = {"kbd.bus", "kbd.protocol"};
  CHECK(!hw::driverAllowed(kbd, 2, false));
  CHECK(hw::driverAllowed(kbd, 2, true));
  const char* typo[] = {"lcd.pinz"};
  CHECK(!hw::driverAllowed(typo, 1, true));  // unknown fact never opens the gate
}

TEST(verification_driver_fact_lists_are_known) {
  for (const char* id : hw::kLcdDriverFacts) CHECK(hw::findFact(id) != nullptr);
  for (const char* id : hw::kKeyboardDriverFacts) CHECK(hw::findFact(id) != nullptr);
  // Keyboard protocol is still an assumption, so release builds keep it off.
  CHECK(hw::findFact("kbd.protocol")->status == hw::FactStatus::Unverified);
}

TEST(pins_have_no_conflicts) {
  const int used[] = {pins::kLcdCs,   pins::kLcdDc,      pins::kLcdReset,    pins::kLcdBacklight,
                      pins::kLoraCs,  pins::kLoraReset,  pins::kLoraBusy,    pins::kLoraIrq,
                      pins::kKeyboardSda, pins::kKeyboardScl, pins::kKeyboardInt, pins::kSdCs,
                      pins::kBuzzer,  pins::kGpsEnable,  pins::kI2cSda,      pins::kI2cScl};
  const int n = sizeof(used) / sizeof(used[0]);
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j) CHECK(used[i] != used[j]);
}

TEST(layout_regions_tile_the_screen) {
  const auto l = ui::makeLayout(320, 240);
  CHECK_EQ(l.statusBar.y, 0);
  CHECK_EQ(l.statusBar.bottom(), l.content.y);
  CHECK_EQ(l.content.bottom(), l.footer.y);
  CHECK_EQ(l.footer.bottom(), 240);
  CHECK_EQ(l.content.w, 320);
  CHECK(!l.content.empty());
  // Tiny screens never produce negative regions.
  const auto t = ui::makeLayout(10, 10);
  CHECK(t.content.h >= 0);
  CHECK(t.footer.h >= 0);
}

TEST(rect_math) {
  using ui::Rect;
  CHECK((ui::intersect(Rect{0, 0, 10, 10}, Rect{5, 5, 10, 10}) == Rect{5, 5, 5, 5}));
  CHECK((ui::intersect(Rect{0, 0, 10, 10}, Rect{20, 20, 5, 5}).empty()));
  CHECK((ui::unite(Rect{}, Rect{1, 1, 2, 2}) == Rect{1, 1, 2, 2}));
  CHECK((ui::unite(Rect{0, 0, 2, 2}, Rect{4, 4, 2, 2}) == Rect{0, 0, 6, 6}));
  CHECK((Rect{0, 0, 4, 4}.contains(3, 3)));
  CHECK((!Rect{0, 0, 4, 4}.contains(4, 0)));
}
