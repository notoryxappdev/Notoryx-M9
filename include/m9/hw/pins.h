#pragma once
// Elecrow ThinkNode M9 pin map.
//
// Source: the ThinkNode M9 board variant published in the MeshCore project
// (variants/thinknode_m9). These values have not yet been checked against
// Elecrow's own schematic or a physical unit; see docs/hardware.md and
// include/m9/hw/verification.h for the status of each fact.

#include <cstdint>

namespace m9::pins {

// Shared SPI bus (display, LoRa radio, microSD)
inline constexpr int kSpiSck = 40;
inline constexpr int kSpiMosi = 47;
inline constexpr int kSpiMiso = 38;

// ST7789 LCD, 320 x 240
inline constexpr int kLcdCs = 16;
inline constexpr int kLcdDc = 15;
inline constexpr int kLcdTe = 19;
inline constexpr int kLcdReset = 14;
inline constexpr int kLcdBacklight = 17;
inline constexpr bool kLcdBacklightActiveLow = true;
inline constexpr int kLcdWidth = 320;
inline constexpr int kLcdHeight = 240;

// LR1110 LoRa radio
inline constexpr int kLoraCs = 39;
inline constexpr int kLoraReset = 45;
inline constexpr int kLoraBusy = 41;
inline constexpr int kLoraIrq = 42;

// Keyboard coprocessor on its own I2C bus
inline constexpr int kKeyboardSda = 20;
inline constexpr int kKeyboardScl = 21;
inline constexpr int kKeyboardInt = 12;
inline constexpr int kKeyboardLed = 46;

// Peripheral I2C bus (RTC PCF8563 at 0x51)
inline constexpr int kI2cSda = 7;
inline constexpr int kI2cScl = 6;
inline constexpr std::uint8_t kRtcAddress = 0x51;

// GPS (L76K)
inline constexpr int kGpsTx = 3;
inline constexpr int kGpsRx = 2;
inline constexpr int kGpsEnable = 11;
inline constexpr int kGpsReset = 5;
inline constexpr int kGpsPps = 4;

// Misc
inline constexpr int kBuzzer = 9;
inline constexpr int kBatterySense = 13;
inline constexpr int kSdCs = 48;
inline constexpr int kPeripheralPower = 18;

}  // namespace m9::pins
