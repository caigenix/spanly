// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_INPLACE_VECTOR_HPP_
#define CORE_INPLACE_VECTOR_HPP_
// A list whose items are in the object itself: on the stack where it is a
// local, never on the heap. For what has a small limit known in advance (the
// fingers on a screen, a message's payload); C++26's std::inplace_vector, for
// plain values.

#include <array>
#include <cstddef>
#include <cstdlib>
#include <span>
#include <type_traits>

namespace spanly
{

template <class T, size_t kCapacity>
  requires std::is_trivially_copyable_v<T>
class InplaceVector
{
 public:
  using value_type = T;

  InplaceVector() = default;

  /// More than kCapacity ends the program: what fills one checks its limit.
  void push_back(const T& item) { *Extend(1) = item; }
  void Append(std::span<const T> items)
  {
    T* out = Extend(items.size());
    for (const T& item : items)
    {
      *out++ = item;
    }
  }
  /// `n` more items at the end, for the caller to fill.
  T* Extend(size_t n)
  {
    if (n > kCapacity - size_)
    {
      std::abort();
    }
    T* p = items_.data() + size_;
    size_ += n;
    return p;
  }
  void clear() { size_ = 0; }

  size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }
  static constexpr size_t capacity() { return kCapacity; }
  T* data() { return items_.data(); }
  const T* data() const { return items_.data(); }
  T* begin() { return data(); }
  T* end() { return data() + size_; }
  const T* begin() const { return data(); }
  const T* end() const { return data() + size_; }
  T& operator[](size_t i) { return items_[i]; }
  const T& operator[](size_t i) const { return items_[i]; }

 private:
  std::array<T, kCapacity> items_{};
  size_t size_ = 0;
};

}  // namespace spanly

#endif  // CORE_INPLACE_VECTOR_HPP_
