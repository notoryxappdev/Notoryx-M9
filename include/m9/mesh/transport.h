#pragma once
// Mesh communication transport interface.
//
// The device build implements ITransport with MeshCore on the LR1110 radio
// (src/esp32/meshcore_transport.h). NullTransport never reports ready, so
// nothing pretends to send; it is used when the radio is off.

#include <string>

#include "m9/mesh/types.h"

namespace m9::mesh {

class ITransport {
 public:
  virtual ~ITransport() = default;
  // True when the radio and mesh stack can accept a message.
  virtual bool ready() const = 0;
  // Hands one message to the mesh stack. Returns false if it was refused.
  virtual bool send(const OutgoingMessage& msg) = 0;
  // Returns true and fills `out` when a message has arrived.
  virtual bool poll(IncomingMessage& out) = 0;
  // Returns true and fills `out` when the mesh has announced a contact.
  virtual bool pollContact(DiscoveredContact& out) {
    (void)out;
    return false;
  }
};

class NullTransport final : public ITransport {
 public:
  bool ready() const override { return false; }
  bool send(const OutgoingMessage&) override { return false; }
  bool poll(IncomingMessage&) override { return false; }
};

}  // namespace m9::mesh
