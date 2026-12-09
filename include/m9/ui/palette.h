#pragma once
// BLACKOUT color palette.
// Monochrome and tactical: no blue or orange accents. Colors are stored as
// RGB565, the native format of the ST7789 panel.

#include <cstdint>

namespace m9::ui {

constexpr std::uint16_t rgb565(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
  return static_cast<std::uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

namespace palette {
inline constexpr std::uint16_t kMatteBlack = rgb565(0x08, 0x08, 0x08);        // #080808
inline constexpr std::uint16_t kTacticalCharcoal = rgb565(0x24, 0x24, 0x24);  // #242424
inline constexpr std::uint16_t kGunmetalGray = rgb565(0x48, 0x48, 0x48);      // #484848
inline constexpr std::uint16_t kIndustrialSteel = rgb565(0x88, 0x88, 0x88);   // #888888
inline constexpr std::uint16_t kFrostWhite = rgb565(0xE8, 0xE8, 0xE8);        // #E8E8E8
}  // namespace palette

// Semantic roles. Screens use these, never raw colors.
namespace role {
inline constexpr std::uint16_t kBackground = palette::kMatteBlack;
inline constexpr std::uint16_t kSurface = palette::kTacticalCharcoal;
inline constexpr std::uint16_t kBorder = palette::kGunmetalGray;
inline constexpr std::uint16_t kTextMuted = palette::kIndustrialSteel;
inline constexpr std::uint16_t kText = palette::kFrostWhite;
inline constexpr std::uint16_t kSelection = palette::kFrostWhite;
inline constexpr std::uint16_t kSelectionText = palette::kMatteBlack;
}  // namespace role

// True when a color is a gray (red, green and blue channels equal after
// expanding RGB565 back to 8 bits per channel, within rounding).
constexpr bool isNeutral(std::uint16_t c) {
  const int r = ((c >> 11) & 0x1F) << 3;
  const int g = ((c >> 5) & 0x3F) << 2;
  const int b = (c & 0x1F) << 3;
  const int maxc = r > g ? (r > b ? r : b) : (g > b ? g : b);
  const int minc = r < g ? (r < b ? r : b) : (g < b ? g : b);
  return (maxc - minc) <= 8;
}

}  // namespace m9::ui
