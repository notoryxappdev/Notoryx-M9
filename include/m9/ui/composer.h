#pragma once
// Message composition and editing.
// ASCII editing with a cursor; the limit matches one mesh text packet.

#include <cstddef>
#include <string>

#include "m9/input/key_event.h"
#include "m9/mesh/payload.h"

namespace m9::ui {

class Composer {
 public:
  explicit Composer(std::size_t maxBytes = mesh::kMaxTextBytes) : max_(maxBytes) {}

  bool insert(char c) {
    if (c < 0x20 || c > 0x7E) return false;
    if (text_.size() >= max_) return false;
    text_.insert(text_.begin() + static_cast<std::ptrdiff_t>(cursor_), c);
    ++cursor_;
    return true;
  }

  // Room depends on the destination (see mesh::maxTextBytes). Text already
  // longer than a new limit is kept; sending it is refused as too long.
  void setLimit(std::size_t maxBytes) { max_ = maxBytes; }
  std::size_t limit() const { return max_; }

  bool backspace() {
    if (cursor_ == 0) return false;
    text_.erase(text_.begin() + static_cast<std::ptrdiff_t>(cursor_ - 1));
    --cursor_;
    return true;
  }

  void left() {
    if (cursor_ > 0) --cursor_;
  }
  void right() {
    if (cursor_ < text_.size()) ++cursor_;
  }
  void clear() {
    text_.clear();
    cursor_ = 0;
  }

  // Handles an editing key. Returns true when the event was used.
  bool handle(const input::KeyEvent& e) {
    switch (e.code) {
      case input::KeyCode::Char: return insert(e.ch);
      case input::KeyCode::Backspace: return backspace();
      case input::KeyCode::Left: left(); return true;
      case input::KeyCode::Right: right(); return true;
      default: return false;
    }
  }

  const std::string& text() const { return text_; }
  std::size_t cursor() const { return cursor_; }
  std::size_t remaining() const { return text_.size() < max_ ? max_ - text_.size() : 0; }
  bool canSend() const { return mesh::validateText(text_, max_) == mesh::PayloadError::Ok; }

 private:
  std::size_t max_;
  std::string text_;
  std::size_t cursor_ = 0;
};

}  // namespace m9::ui
