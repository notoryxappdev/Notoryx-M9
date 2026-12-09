#pragma once
// Persistent storage interface.
// Keys follow ESP32 NVS rules (1 to 15 characters) so every backend accepts
// the same keys.

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace m9::storage {

inline constexpr std::size_t kMaxKeyLength = 15;

inline bool isValidKey(std::string_view key) {
  if (key.empty() || key.size() > kMaxKeyLength) return false;
  for (char c : key) {
    if (c < 0x21 || c > 0x7E) return false;
  }
  return true;
}

class IKeyValueStore {
 public:
  virtual ~IKeyValueStore() = default;
  virtual bool put(std::string_view key, const std::vector<std::uint8_t>& value) = 0;
  virtual bool get(std::string_view key, std::vector<std::uint8_t>& out) const = 0;
  virtual bool remove(std::string_view key) = 0;
};

// RAM backed store for tests and for running without flash.
class MemoryStore final : public IKeyValueStore {
 public:
  bool put(std::string_view key, const std::vector<std::uint8_t>& value) override {
    if (!isValidKey(key)) return false;
    data_[std::string(key)] = value;
    ++writes_;
    return true;
  }
  bool get(std::string_view key, std::vector<std::uint8_t>& out) const override {
    auto it = data_.find(std::string(key));
    if (it == data_.end()) return false;
    out = it->second;
    return true;
  }
  bool remove(std::string_view key) override { return data_.erase(std::string(key)) > 0; }

  std::size_t size() const { return data_.size(); }
  std::uint32_t writes() const { return writes_; }
  // Test helper: direct access to stored bytes.
  std::vector<std::uint8_t>* raw(std::string_view key) {
    auto it = data_.find(std::string(key));
    return it == data_.end() ? nullptr : &it->second;
  }

 private:
  std::map<std::string, std::vector<std::uint8_t>> data_;
  std::uint32_t writes_ = 0;
};

}  // namespace m9::storage
