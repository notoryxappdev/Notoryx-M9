#pragma once
// Keyboard hardware abstraction.

#include "m9/input/key_event.h"

namespace m9::hal {

class IKeyboard {
 public:
  virtual ~IKeyboard() = default;
  // Returns true and fills `out` when a key is available.
  virtual bool poll(input::RawKey& out) = 0;
};

}  // namespace m9::hal
