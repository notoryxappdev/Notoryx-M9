#pragma once
// Shared mesh types.

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace m9::mesh {

// A contact is identified by its 32 byte public key.
struct ContactId {
  std::array<std::uint8_t, 32> key{};

  bool isZero() const {
    return std::all_of(key.begin(), key.end(), [](std::uint8_t b) { return b == 0; });
  }
};

inline bool operator==(const ContactId& a, const ContactId& b) { return a.key == b.key; }
inline bool operator!=(const ContactId& a, const ContactId& b) { return !(a == b); }

// Where a message goes or came from: a contact or a channel.
struct Conversation {
  bool isChannel = false;
  std::uint8_t channel = 0;  // when isChannel
  ContactId peer{};          // when !isChannel

  static Conversation direct(const ContactId& id) { return Conversation{false, 0, id}; }
  static Conversation onChannel(std::uint8_t ch) { return Conversation{true, ch, ContactId{}}; }
};

inline bool operator==(const Conversation& a, const Conversation& b) {
  if (a.isChannel != b.isChannel) return false;
  return a.isChannel ? a.channel == b.channel : a.peer == b.peer;
}

struct OutgoingMessage {
  Conversation to;
  std::string text;
  std::uint32_t localId = 0;
};

struct IncomingMessage {
  Conversation from;  // for channel messages, peer may be unknown
  std::string text;
  std::uint32_t timestamp = 0;
  std::int16_t rssi = 0;
  std::int8_t snr = 0;
};

// A node heard announcing itself on the mesh.
struct DiscoveredContact {
  ContactId id;
  std::string name;
  std::uint32_t lastHeard = 0;
};

}  // namespace m9::mesh
