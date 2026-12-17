#pragma once
// Minimal I2C bus interface, so drivers can be tested without hardware.

#include <cstddef>
#include <cstdint>

namespace m9::hal {

class II2CBus {
 public:
  virtual ~II2CBus() = default;
  // Reads exactly len bytes from the device. Returns false on a bus error
  // or when the device does not acknowledge.
  virtual bool read(std::uint8_t address, std::uint8_t* buffer, std::size_t len) = 0;
  virtual bool write(std::uint8_t address, const std::uint8_t* data, std::size_t len) = 0;
  // Selects a register, then reads len bytes from it in one transaction.
  virtual bool readRegister(std::uint8_t address, std::uint8_t reg, std::uint8_t* buffer,
                            std::size_t len) = 0;
};

}  // namespace m9::hal
