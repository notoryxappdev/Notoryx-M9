#pragma once
// Mesh communication transport interface.
//
// The native MeshCore integration will implement ITransport on top of the
// LR1110 radio. Until then the device build uses NullTransport, which never
// reports ready, so nothing pretends to send.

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
};

class NullTransport final : public ITransport {
 public:
  bool ready() const override { return false; }
  bool send(const OutgoingMessage&) override { return false; }
  bool poll(IncomingMessage&) override { return false; }
};

}  // namespace m9::mesh
