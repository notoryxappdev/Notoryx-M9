#pragma once
// Message transmission validation and connection checks.
// Decides, before anything is queued, whether a send can go ahead.

#include <cstdint>

#include "m9/mesh/payload.h"
#include "m9/mesh/types.h"

namespace m9::mesh {

enum class SendStatus : std::uint8_t {
  Queued,
  InvalidPayload,
  NoDestination,
  QueueFull,
};

inline const char* describe(SendStatus s) {
  switch (s) {
    case SendStatus::Queued: return "queued";
    case SendStatus::InvalidPayload: return "message not valid";
    case SendStatus::NoDestination: return "no destination";
    case SendStatus::QueueFull: return "send queue full";
  }
  return "unknown";
}

inline std::size_t maxTextBytes(const Conversation& c) {
  return c.isChannel ? kMaxChannelTextBytes : kMaxTextBytes;
}

inline bool hasDestination(const Conversation& c) { return c.isChannel || !c.peer.isZero(); }

// The radio being offline is not a reason to refuse: the message waits in
// the queue and goes out once the transport is ready.
inline SendStatus checkSend(const Conversation& to, PayloadError payload, bool queueHasRoom) {
  if (!hasDestination(to)) return SendStatus::NoDestination;
  if (payload != PayloadError::Ok) return SendStatus::InvalidPayload;
  if (!queueHasRoom) return SendStatus::QueueFull;
  return SendStatus::Queued;
}

}  // namespace m9::mesh
