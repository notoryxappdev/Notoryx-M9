#pragma once
// Test doubles for the hardware and mesh interfaces.

#include <deque>
#include <vector>

#include "m9/hal/display.h"
#include "m9/hal/i2c_bus.h"
#include "m9/mesh/transport.h"

namespace m9test {

class FakeTransport final : public m9::mesh::ITransport {
 public:
  bool online = true;
  bool acceptSends = true;
  std::vector<m9::mesh::OutgoingMessage> sent;
  std::deque<m9::mesh::IncomingMessage> inbox;

  bool ready() const override { return online; }
  bool send(const m9::mesh::OutgoingMessage& m) override {
    if (!online || !acceptSends) return false;
    sent.push_back(m);
    return true;
  }
  bool poll(m9::mesh::IncomingMessage& out) override {
    if (inbox.empty()) return false;
    out = inbox.front();
    inbox.pop_front();
    return true;
  }
};

class FakeI2cBus final : public m9::hal::II2CBus {
 public:
  std::deque<std::uint8_t> bytes;
  bool fail = false;
  std::uint8_t lastAddress = 0;

  bool read(std::uint8_t address, std::uint8_t* buffer, std::size_t len) override {
    lastAddress = address;
    if (fail) return false;
    for (std::size_t i = 0; i < len; ++i) {
      if (bytes.empty()) {
        buffer[i] = 0;
      } else {
        buffer[i] = bytes.front();
        bytes.pop_front();
      }
    }
    return true;
  }
  bool write(std::uint8_t, const std::uint8_t*, std::size_t) override { return !fail; }
};

class RecordingDisplayBus final : public m9::hal::IDisplayBus {
 public:
  struct Op {
    bool command;
    std::vector<std::uint8_t> bytes;
  };
  std::vector<Op> ops;
  std::uint8_t backlight = 0;

  void writeCommand(std::uint8_t cmd) override { ops.push_back({true, {cmd}}); }
  void writeData(const std::uint8_t* d, std::size_t n) override { ops.push_back({false, {d, d + n}}); }
  void delayMs(std::uint32_t) override {}
  void setBacklight(std::uint8_t level) override { backlight = level; }

  std::size_t countCommand(std::uint8_t cmd) const {
    std::size_t n = 0;
    for (const auto& op : ops) {
      if (op.command && op.bytes[0] == cmd) ++n;
    }
    return n;
  }
  std::size_t dataBytes() const {
    std::size_t n = 0;
    for (const auto& op : ops) {
      if (!op.command) n += op.bytes.size();
    }
    return n;
  }
};

inline m9::mesh::ContactId makeId(std::uint8_t seed) {
  m9::mesh::ContactId id;
  for (std::size_t i = 0; i < id.key.size(); ++i) id.key[i] = static_cast<std::uint8_t>(seed + i);
  return id;
}

}  // namespace m9test
