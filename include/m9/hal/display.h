#pragma once
// Display hardware abstraction.

#include <cstddef>
#include <cstdint>

#include "m9/gfx/framebuffer.h"

namespace m9::hal {

// Byte level access to the panel controller (SPI on the M9).
class IDisplayBus {
 public:
  virtual ~IDisplayBus() = default;
  virtual void writeCommand(std::uint8_t cmd) = 0;
  virtual void writeData(const std::uint8_t* data, std::size_t len) = 0;
  virtual void delayMs(std::uint32_t ms) = 0;
  virtual void setBacklight(std::uint8_t level) = 0;  // 0 off, 255 full
};

class IDisplay {
 public:
  virtual ~IDisplay() = default;
  virtual bool begin() = 0;
  // Sends the dirty part of the framebuffer (or all of it) to the panel.
  virtual void present(gfx::Framebuffer& fb, bool full = false) = 0;
  virtual void setBrightness(std::uint8_t level) = 0;
  virtual void sleep(bool on) = 0;
};

}  // namespace m9::hal
