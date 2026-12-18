#pragma once
// Board objects MeshCore's helper sources expect a board to provide.
// MeshCore compiles helpers that refer to these globals, so this file is on
// the include path of the MeshCore build (see platformio.ini). The objects
// are defined in src/esp32/meshcore_target.cpp and used by
// src/esp32/meshcore_transport.h.

#include <RadioLib.h>
#include <helpers/ESP32Board.h>
#include <helpers/SensorManager.h>
#include <helpers/radiolib/CustomLR1110.h>
#include <helpers/radiolib/CustomLR1110Wrapper.h>

#include "m9/hw/pins.h"

// ESP32Board::begin() is not called: it would start Wire on default pins,
// one of which is the M9's buzzer.
class M9Board final : public ESP32Board {
 public:
  M9Board() { startup_reason = BD_STARTUP_NORMAL; }
  const char* getManufacturerName() const override { return "Elecrow ThinkNode M9"; }
  // LR1110 IRQ is GPIO 42. MeshCore's own M9 board returns 41 (BUSY).
  uint32_t getIRQGpio() override { return m9::pins::kLoraIrq; }
};

extern M9Board board;
extern CustomLR1110 radio;
extern CustomLR1110Wrapper radio_driver;
extern SensorManager sensors;  // no sensors yet
