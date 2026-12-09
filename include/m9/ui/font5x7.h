#pragma once
// Classic 5x7 column font for printable ASCII (0x20 to 0x7E).
// Each glyph is 5 columns; bit 0 is the top row.

#include <cstdint>

namespace m9::ui {

inline constexpr char kFontFirst = 0x20;
inline constexpr char kFontLast = 0x7E;

// Returns the 5 column bytes for c; unknown characters render as '?'.
const std::uint8_t* glyph(char c);

}  // namespace m9::ui
