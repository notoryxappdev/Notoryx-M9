#pragma once
// Arduino implementations of the bus interfaces. Device build only.

#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

#include "m9/hal/display.h"
#include "m9/hal/i2c_bus.h"
#include "m9/hw/pins.h"

namespace m9::esp32 {

class ArduinoI2cBus final : public hal::II2CBus {
 public:
  explicit ArduinoI2cBus(TwoWire& wire) : wire_(wire) {}

  bool begin(int sda, int scl, uint32_t hz = 100000) { return wire_.begin(sda, scl, hz); }

  bool read(std::uint8_t address, std::uint8_t* buffer, std::size_t len) override {
    const size_t got = wire_.requestFrom(static_cast<uint8_t>(address), static_cast<uint8_t>(len));
    if (got != len) return false;
    for (std::size_t i = 0; i < len; ++i) buffer[i] = static_cast<std::uint8_t>(wire_.read());
    return true;
  }

  bool write(std::uint8_t address, const std::uint8_t* data, std::size_t len) override {
    wire_.beginTransmission(address);
    wire_.write(data, len);
    return wire_.endTransmission() == 0;
  }

  bool readRegister(std::uint8_t address, std::uint8_t reg, std::uint8_t* buffer,
                    std::size_t len) override {
    wire_.beginTransmission(address);
    wire_.write(reg);
    if (wire_.endTransmission(false) != 0) return false;  // repeated start
    return read(address, buffer, len);
  }

 private:
  TwoWire& wire_;
};

class ArduinoLcdBus final : public hal::IDisplayBus {
 public:
  void begin() {
    pinMode(pins::kLcdCs, OUTPUT);
    pinMode(pins::kLcdDc, OUTPUT);
    pinMode(pins::kLcdReset, OUTPUT);
    digitalWrite(pins::kLcdCs, HIGH);
    // Hardware reset pulse.
    digitalWrite(pins::kLcdReset, LOW);
    delay(20);
    digitalWrite(pins::kLcdReset, HIGH);
    delay(120);
    SPI.begin(pins::kSpiSck, pins::kSpiMiso, pins::kSpiMosi);
    ledcSetup(kBacklightChannel, 44000, 8);
    ledcAttachPin(pins::kLcdBacklight, kBacklightChannel);
  }

  void writeCommand(std::uint8_t cmd) override {
    SPI.beginTransaction(settings_);
    digitalWrite(pins::kLcdDc, LOW);
    digitalWrite(pins::kLcdCs, LOW);
    SPI.write(cmd);
    digitalWrite(pins::kLcdCs, HIGH);
    SPI.endTransaction();
  }

  void writeData(const std::uint8_t* data, std::size_t len) override {
    SPI.beginTransaction(settings_);
    digitalWrite(pins::kLcdDc, HIGH);
    digitalWrite(pins::kLcdCs, LOW);
    SPI.writeBytes(data, len);
    digitalWrite(pins::kLcdCs, HIGH);
    SPI.endTransaction();
  }

  void delayMs(std::uint32_t ms) override { delay(ms); }

  void setBacklight(std::uint8_t level) override {
    const uint8_t duty = pins::kLcdBacklightActiveLow ? static_cast<uint8_t>(255 - level) : level;
    ledcWrite(kBacklightChannel, duty);
  }

 private:
  static constexpr uint8_t kBacklightChannel = 7;
  SPISettings settings_{40000000, MSBFIRST, SPI_MODE0};
};

}  // namespace m9::esp32
