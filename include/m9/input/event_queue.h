#pragma once
// Fixed size ring queue. No heap allocation, so it is safe to fill from the
// keyboard interrupt path and drain from the main loop on one core.

#include <array>
#include <cstddef>
#include <cstdint>

namespace m9::input {

template <typename T, std::size_t N>
class RingQueue {
  static_assert(N > 0, "queue needs capacity");

 public:
  // Returns false and counts a drop when the queue is full.
  bool push(const T& item) {
    if (count_ == N) {
      ++dropped_;
      return false;
    }
    items_[(head_ + count_) % N] = item;
    ++count_;
    return true;
  }

  bool pop(T& out) {
    if (count_ == 0) return false;
    out = items_[head_];
    head_ = (head_ + 1) % N;
    --count_;
    return true;
  }

  const T* peek() const { return count_ == 0 ? nullptr : &items_[head_]; }

  void clear() {
    head_ = 0;
    count_ = 0;
  }

  std::size_t size() const { return count_; }
  bool empty() const { return count_ == 0; }
  bool full() const { return count_ == N; }
  static constexpr std::size_t capacity() { return N; }
  std::uint32_t dropped() const { return dropped_; }

 private:
  std::array<T, N> items_{};
  std::size_t head_ = 0;
  std::size_t count_ = 0;
  std::uint32_t dropped_ = 0;
};

}  // namespace m9::input
