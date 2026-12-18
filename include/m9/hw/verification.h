#pragma once
// Hardware verification gate.
//
// Every hardware driver depends on one or more facts about the ThinkNode M9.
// Each fact records where it came from. Release builds only start a driver
// when none of its facts are Unverified; development builds
// (-D M9_ALLOW_UNVERIFIED_HW=1) may start it anyway so the fact can be tested.

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace m9::hw {

enum class FactStatus : std::uint8_t {
  Verified,       // confirmed on a physical unit or in Elecrow's schematic
  FromReference,  // taken from another project's board support; likely right
  Unverified,     // assumption; must be confirmed before release
};

struct HardwareFact {
  const char* id;
  const char* description;
  FactStatus status;
  const char* source;
};

inline constexpr HardwareFact kFacts[] = {
    {"mcu.esp32s3", "ESP32-S3 with 16 MB flash and octal PSRAM", FactStatus::FromReference,
     "MeshCore thinknode_m9 board definition"},
    {"lcd.pins", "ST7789 on shared SPI: CS 16, DC 15, RST 14, BL 17", FactStatus::FromReference,
     "MeshCore variants/thinknode_m9/variant.h"},
    {"lcd.geometry", "Panel is 320 x 240 in landscape", FactStatus::FromReference,
     "MeshCore variant DISPLAY_SIZE 320x240"},
    {"lcd.backlight", "Backlight is active low on GPIO 17", FactStatus::FromReference,
     "MeshCore variant TFT_BACKLIGHT_ON LOW"},
    {"lcd.init", "Standard ST7789 init sequence with inversion on", FactStatus::Unverified,
     "Generic ST7789 datasheet sequence"},
    {"kbd.bus", "Keyboard on I2C SDA 20, SCL 21, INT 12", FactStatus::FromReference,
     "MeshCore variant I2C_SDA1/I2C_SCL1/KB_INT"},
    {"kbd.address", "Keyboard coprocessor at I2C 0x6C (V1) or 0x6D (V2)", FactStatus::FromReference,
     "Meshtastic ELECROW-ThinkNode-M9 variant"},
    {"kbd.protocol", "INT rises per key press, key code in register 0x01", FactStatus::Unverified,
     "Meshtastic reads 0x01 but its comments say 0x05; check on a unit"},
    {"lora.pins", "LR1110: CS 39, RST 45, BUSY 41, IRQ 42", FactStatus::FromReference,
     "MeshCore platformio.ini for ThinkNode_M9"},
    {"lora.rf", "LR1110 RF switch on DIO5/DIO6, TCXO 3.3 V on DIO3, 22 dBm", FactStatus::FromReference,
     "MeshCore variants/thinknode_m9/target.cpp"},
    {"lora.stack", "MeshCore sends and receives on this unit's radio", FactStatus::Unverified,
     "Not yet run on a physical M9"},
    {"gps.pins", "L76K GPS: TX 3, RX 2, EN 11 (active low)", FactStatus::FromReference,
     "MeshCore variant"},
    {"battery.adc", "Battery voltage on GPIO 13", FactStatus::FromReference,
     "MeshCore PIN_VBAT_READ"},
    {"sd.cs", "microSD chip select on GPIO 48", FactStatus::FromReference, "MeshCore variant"},
};

inline constexpr std::size_t kFactCount = sizeof(kFacts) / sizeof(kFacts[0]);

#if defined(M9_ALLOW_UNVERIFIED_HW) && M9_ALLOW_UNVERIFIED_HW
inline constexpr bool kAllowUnverifiedDefault = true;
#else
inline constexpr bool kAllowUnverifiedDefault = false;
#endif

inline const HardwareFact* findFact(const char* id) {
  for (const auto& f : kFacts) {
    if (std::strcmp(f.id, id) == 0) return &f;
  }
  return nullptr;
}

// A driver may start when every fact it lists is known and either verified,
// from a reference, or unverified facts are explicitly allowed.
// Unknown fact ids always block, so a typo can never open the gate.
inline bool driverAllowed(const char* const* factIds, std::size_t count,
                          bool allowUnverified = kAllowUnverifiedDefault) {
  for (std::size_t i = 0; i < count; ++i) {
    const HardwareFact* f = findFact(factIds[i]);
    if (f == nullptr) return false;
    if (f->status == FactStatus::Unverified && !allowUnverified) return false;
  }
  return true;
}

// Fact lists for each driver.
inline constexpr const char* kLcdDriverFacts[] = {"lcd.pins", "lcd.geometry", "lcd.backlight",
                                                  "lcd.init"};
inline constexpr const char* kKeyboardDriverFacts[] = {"kbd.bus", "kbd.address", "kbd.protocol"};
inline constexpr const char* kRadioDriverFacts[] = {"lora.pins", "lora.rf", "lora.stack"};

}  // namespace m9::hw
