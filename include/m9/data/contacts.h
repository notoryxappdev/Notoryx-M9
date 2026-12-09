#pragma once
// In-memory contact storage with a fixed capacity.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "m9/mesh/types.h"

namespace m9::data {

inline constexpr std::size_t kMaxContactName = 32;

struct Contact {
  mesh::ContactId id;
  std::string name;
  std::uint32_t lastHeard = 0;
  bool favorite = false;
};

class ContactBook {
 public:
  explicit ContactBook(std::size_t capacity = 100) : capacity_(capacity) {}

  enum class AddResult { Added, Updated, Full, Invalid };

  // Adds a contact, or updates name and last heard when the id is known.
  AddResult upsert(const mesh::ContactId& id, std::string_view name, std::uint32_t lastHeard = 0) {
    if (id.isZero()) return AddResult::Invalid;
    const std::string clean = cleanName(name);
    if (Contact* existing = find(id)) {
      if (!clean.empty()) existing->name = clean;
      if (lastHeard > existing->lastHeard) existing->lastHeard = lastHeard;
      return AddResult::Updated;
    }
    if (contacts_.size() >= capacity_) return AddResult::Full;
    contacts_.push_back(Contact{id, clean, lastHeard, false});
    return AddResult::Added;
  }

  Contact* find(const mesh::ContactId& id) {
    for (auto& c : contacts_) {
      if (c.id == id) return &c;
    }
    return nullptr;
  }
  const Contact* find(const mesh::ContactId& id) const {
    return const_cast<ContactBook*>(this)->find(id);
  }

  bool remove(const mesh::ContactId& id) {
    for (auto it = contacts_.begin(); it != contacts_.end(); ++it) {
      if (it->id == id) {
        contacts_.erase(it);
        return true;
      }
    }
    return false;
  }

  std::string displayName(const mesh::ContactId& id) const {
    if (const Contact* c = find(id); c != nullptr && !c->name.empty()) return c->name;
    static const char kHex[] = "0123456789ABCDEF";
    std::string s;
    for (int i = 0; i < 4; ++i) {
      s += kHex[id.key[i] >> 4];
      s += kHex[id.key[i] & 0x0F];
    }
    return s;
  }

  std::size_t size() const { return contacts_.size(); }
  std::size_t capacity() const { return capacity_; }
  const std::vector<Contact>& all() const { return contacts_; }
  void clear() { contacts_.clear(); }

  // Printable ASCII only, trimmed, at most kMaxContactName bytes.
  static std::string cleanName(std::string_view in) {
    std::string out;
    for (char c : in) {
      if (c >= 0x20 && c <= 0x7E) out += c;
    }
    const auto first = out.find_first_not_of(' ');
    if (first == std::string::npos) return {};
    const auto last = out.find_last_not_of(' ');
    out = out.substr(first, last - first + 1);
    if (out.size() > kMaxContactName) out.resize(kMaxContactName);
    return out;
  }

 private:
  std::size_t capacity_;
  std::vector<Contact> contacts_;
};

}  // namespace m9::data
