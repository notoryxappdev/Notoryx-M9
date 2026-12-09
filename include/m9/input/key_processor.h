#pragma once
// Turns raw key presses into application key events.
//
// Shift and Fn are one shot: tap Shift, then a letter, and only that letter
// is upper case. Tapping the same modifier twice in a row locks it until it
// is tapped again (Caps Lock / Fn Lock).
//
// The Fn layer below is a placeholder until the physical key legends of the
// M9 are confirmed (checklist: "Implement Shift, Fn and symbol key mapping").

#include <optional>

#include "m9/input/key_event.h"

namespace m9::input {

class KeyProcessor {
 public:
  enum class ModState { Off, OneShot, Locked };

  std::optional<KeyEvent> process(const RawKey& key) {
    if (!key.pressed) return std::nullopt;  // act on press only

    switch (key.code) {
      case raw::kNone:
        return std::nullopt;
      case raw::kShift:
        shift_ = advance(shift_);
        return std::nullopt;
      case raw::kFn:
      case raw::kSym:
        fn_ = advance(fn_);
        return std::nullopt;
      case raw::kEnter:
        return special(KeyCode::Enter);
      case raw::kBackspace:
        return special(KeyCode::Backspace);
      case raw::kEscape:
        return special(KeyCode::Escape);
      case raw::kTab:
        return special(KeyCode::Tab);
      case raw::kUp:
        return special(KeyCode::Up);
      case raw::kDown:
        return special(KeyCode::Down);
      case raw::kLeft:
        return special(KeyCode::Left);
      case raw::kRight:
        return special(KeyCode::Right);
      default:
        break;
    }

    if (key.code < 0x20 || key.code > 0x7E) return std::nullopt;  // unknown code
    char c = static_cast<char>(key.code);

    if (fn_ != ModState::Off) {
      const char mapped = fnLayer(c);
      if (mapped != 0) c = mapped;
    } else if (shift_ != ModState::Off && c >= 'a' && c <= 'z') {
      c = static_cast<char>(c - 'a' + 'A');
    }

    consumeOneShots();
    return KeyEvent{KeyCode::Char, c};
  }

  ModState shift() const { return shift_; }
  ModState fn() const { return fn_; }

  // Fn layer: number row on q..p, symbols on the rest.
  static char fnLayer(char c) {
    switch (c) {
      case 'q': return '1';
      case 'w': return '2';
      case 'e': return '3';
      case 'r': return '4';
      case 't': return '5';
      case 'y': return '6';
      case 'u': return '7';
      case 'i': return '8';
      case 'o': return '9';
      case 'p': return '0';
      case 'a': return '*';
      case 's': return '#';
      case 'd': return '+';
      case 'f': return '-';
      case 'g': return '=';
      case 'h': return '/';
      case 'j': return ':';
      case 'k': return '\'';
      case 'l': return '"';
      case 'z': return '!';
      case 'x': return '?';
      case 'c': return ',';
      case 'v': return '.';
      case 'b': return ';';
      case 'n': return '(';
      case 'm': return ')';
      case ' ': return '@';
      default: return 0;
    }
  }

 private:
  static ModState advance(ModState s) {
    switch (s) {
      case ModState::Off: return ModState::OneShot;
      case ModState::OneShot: return ModState::Locked;
      case ModState::Locked: return ModState::Off;
    }
    return ModState::Off;
  }

  void consumeOneShots() {
    if (shift_ == ModState::OneShot) shift_ = ModState::Off;
    if (fn_ == ModState::OneShot) fn_ = ModState::Off;
  }

  std::optional<KeyEvent> special(KeyCode code) {
    consumeOneShots();
    return KeyEvent{code, 0};
  }

  ModState shift_ = ModState::Off;
  ModState fn_ = ModState::Off;
};

}  // namespace m9::input
