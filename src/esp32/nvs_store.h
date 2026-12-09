#pragma once
// ESP32 nonvolatile storage backend (NVS through Arduino Preferences).
// Device build only.

#include <Preferences.h>

#include <string>

#include "m9/storage/kv_store.h"

namespace m9::esp32 {

class NvsStore final : public storage::IKeyValueStore {
 public:
  static constexpr const char* kNamespace = "notoryx-m9";

  bool begin() {
    open_ = prefs_.begin(kNamespace, false);
    return open_;
  }

  bool put(std::string_view key, const std::vector<std::uint8_t>& value) override {
    if (!open_ || !storage::isValidKey(key)) return false;
    const std::string k(key);
    return prefs_.putBytes(k.c_str(), value.data(), value.size()) == value.size();
  }

  bool get(std::string_view key, std::vector<std::uint8_t>& out) const override {
    if (!open_ || !storage::isValidKey(key)) return false;
    const std::string k(key);
    auto& p = const_cast<Preferences&>(prefs_);
    const size_t len = p.getBytesLength(k.c_str());
    if (len == 0) return false;
    out.resize(len);
    return p.getBytes(k.c_str(), out.data(), len) == len;
  }

  bool remove(std::string_view key) override {
    if (!open_ || !storage::isValidKey(key)) return false;
    const std::string k(key);
    return prefs_.remove(k.c_str());
  }

 private:
  Preferences prefs_;
  bool open_ = false;
};

}  // namespace m9::esp32
