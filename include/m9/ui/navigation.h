#pragma once
// BLACKOUT screen navigation: a bounded stack of screens rooted at Home.

#include <array>
#include <cstddef>
#include <cstdint>

#include "m9/edition.h"

namespace m9::ui {

enum class ScreenId : std::uint8_t {
  Home,
  Messages,
  Conversation,
  Compose,
  Contacts,
  Channels,
  Settings,
  Diagnostics,  // Pro
  About,
};

inline const char* screenTitle(ScreenId s) {
  switch (s) {
    case ScreenId::Home: return "HOME";
    case ScreenId::Messages: return "MESSAGES";
    case ScreenId::Conversation: return "CONVERSATION";
    case ScreenId::Compose: return "COMPOSE";
    case ScreenId::Contacts: return "CONTACTS";
    case ScreenId::Channels: return "CHANNELS";
    case ScreenId::Settings: return "SETTINGS";
    case ScreenId::Diagnostics: return "DIAGNOSTICS";
    case ScreenId::About: return "ABOUT";
  }
  return "";
}

inline bool screenAvailable(ScreenId s, Edition e) {
  if (s == ScreenId::Diagnostics) return featuresFor(e).networkDiagnostics;
  return true;
}

class Navigator {
 public:
  static constexpr std::size_t kMaxDepth = 8;

  explicit Navigator(Edition edition = kEdition) : edition_(edition) {}

  // Refuses screens the edition does not have, and pushes past kMaxDepth.
  bool push(ScreenId s) {
    if (!screenAvailable(s, edition_) || depth_ >= kMaxDepth) return false;
    if (stack_[depth_ - 1] == s) return true;  // already there
    stack_[depth_++] = s;
    return true;
  }

  // Never pops the Home screen.
  bool pop() {
    if (depth_ <= 1) return false;
    --depth_;
    return true;
  }

  void home() { depth_ = 1; }
  ScreenId current() const { return stack_[depth_ - 1]; }
  std::size_t depth() const { return depth_; }
  Edition edition() const { return edition_; }

 private:
  Edition edition_;
  std::array<ScreenId, kMaxDepth> stack_{ScreenId::Home};
  std::size_t depth_ = 1;
};

}  // namespace m9::ui
