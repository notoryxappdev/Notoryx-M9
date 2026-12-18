#pragma once
// Mesh transport adapter: validated send queue in front of an ITransport.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "m9/input/event_queue.h"
#include "m9/mesh/send_check.h"
#include "m9/mesh/transport.h"

namespace m9::mesh {

class TransportAdapter {
 public:
  static constexpr std::size_t kQueueSize = 8;

  explicit TransportAdapter(ITransport& transport) : transport_(transport) {}

  struct Result {
    SendStatus status;
    std::uint32_t localId;  // 0 unless queued
  };

  Result queue(const Conversation& to, std::string_view text) {
    const SendStatus s = checkSend(to, validateText(text, maxTextBytes(to)), !outbox_.full());
    if (s != SendStatus::Queued) return Result{s, 0};
    OutgoingMessage msg;
    msg.to = to;
    msg.text = std::string(text);
    msg.localId = nextId_++;
    outbox_.push(msg);
    return Result{s, msg.localId};
  }

  // Sends queued messages while the transport accepts them. A refused
  // message stays at the front of the queue for the next flush.
  std::size_t flush() {
    std::size_t sent = 0;
    while (!outbox_.empty() && transport_.ready()) {
      const OutgoingMessage* next = outbox_.peek();
      if (!transport_.send(*next)) break;
      OutgoingMessage done;
      outbox_.pop(done);
      ++sent;
      ++totalSent_;
    }
    return sent;
  }

  bool receive(IncomingMessage& out) { return transport_.poll(out); }
  bool receiveContact(DiscoveredContact& out) { return transport_.pollContact(out); }

  std::size_t pending() const { return outbox_.size(); }
  bool online() const { return transport_.ready(); }
  std::uint32_t totalSent() const { return totalSent_; }

 private:
  ITransport& transport_;
  input::RingQueue<OutgoingMessage, kQueueSize> outbox_;
  std::uint32_t nextId_ = 1;
  std::uint32_t totalSent_ = 0;
};

}  // namespace m9::mesh
