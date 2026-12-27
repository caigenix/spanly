// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_RING_HPP_
#define CORE_RING_HPP_
// The last few of something, oldest first, in the object itself: when it is
// full, the oldest makes room.

#include <array>
#include <cstddef>

namespace spanly
{

template <class T, size_t kCapacity>
class Ring
{
 public:
  void Push(const T& item)
  {
    if (size_ == kCapacity)
    {
      Pop();
    }
    items_[(first_ + size_) % kCapacity] = item;
    ++size_;
  }
  /// The oldest; there must be one.
  const T& Front() const { return items_[first_]; }
  void Pop()
  {
    first_ = (first_ + 1) % kCapacity;
    --size_;
  }
  void Clear() { first_ = size_ = 0; }
  bool empty() const { return size_ == 0; }
  size_t size() const { return size_; }

 private:
  std::array<T, kCapacity> items_{};
  size_t first_ = 0;
  size_t size_ = 0;
};

}  // namespace spanly

#endif  // CORE_RING_HPP_
