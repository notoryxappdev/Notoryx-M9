#pragma once
// Bounded message history across all conversations.
// The oldest message is dropped when the store is full.

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#include "m9/mesh/types.h"

namespace m9::data {

struct HistoryEntry {
  mesh::Conversation conversation;
  bool outgoing = false;
  bool read = false;
  std::string text;
  std::uint32_t timestamp = 0;
  std::uint32_t localId = 0;  // outgoing only
};

class MessageHistory {
 public:
  explicit MessageHistory(std::size_t capacity = 200) : capacity_(capacity == 0 ? 1 : capacity) {}

  void add(HistoryEntry e) {
    if (e.outgoing) e.read = true;
    if (entries_.size() >= capacity_) {
      entries_.pop_front();
      ++evicted_;
    }
    entries_.push_back(std::move(e));
  }

  // Messages in one conversation, oldest first.
  std::vector<const HistoryEntry*> conversation(const mesh::Conversation& c) const {
    std::vector<const HistoryEntry*> out;
    for (const auto& e : entries_) {
      if (e.conversation == c) out.push_back(&e);
    }
    return out;
  }

  std::size_t unread(const mesh::Conversation& c) const {
    std::size_t n = 0;
    for (const auto& e : entries_) {
      if (!e.read && e.conversation == c) ++n;
    }
    return n;
  }

  std::size_t unreadTotal() const {
    std::size_t n = 0;
    for (const auto& e : entries_) {
      if (!e.read) ++n;
    }
    return n;
  }

  void markRead(const mesh::Conversation& c) {
    for (auto& e : entries_) {
      if (e.conversation == c) e.read = true;
    }
  }

  // Distinct conversations, most recent activity first.
  std::vector<mesh::Conversation> conversations() const {
    std::vector<mesh::Conversation> out;
    for (auto it = entries_.rbegin(); it != entries_.rend(); ++it) {
      bool seen = false;
      for (const auto& c : out) {
        if (c == it->conversation) {
          seen = true;
          break;
        }
      }
      if (!seen) out.push_back(it->conversation);
    }
    return out;
  }

  std::size_t size() const { return entries_.size(); }
  std::size_t capacity() const { return capacity_; }
  std::size_t evicted() const { return evicted_; }
  const std::deque<HistoryEntry>& entries() const { return entries_; }

 private:
  std::size_t capacity_;
  std::deque<HistoryEntry> entries_;
  std::size_t evicted_ = 0;
};

}  // namespace m9::data
