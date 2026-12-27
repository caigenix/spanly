// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_BUFFER_HPP_
#define CORE_BUFFER_HPP_
// Memory that the per-frame paths fill again and again. A Buffer keeps what it
// has allocated when it is emptied, so a link that has carried its largest
// frame (or burst of messages) sends every later one without asking for memory.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <span>
#include <utility>

namespace spanly
{

class Buffer
{
 public:
  /// `n` more bytes at the end, for the caller to fill. Allocates only past the
  /// capacity, and (unlike std::vector) writes nothing into them.
  uint8_t* Extend(size_t n)
  {
    if (n > capacity_ - size_)
    {
      Reserve(std::max(size_ + n, capacity_ * 2));
    }
    uint8_t* p = data_.get() + size_;
    size_ += n;
    return p;
  }
  /// `b` must not be in this buffer (Extend may move it).
  void Append(std::span<const uint8_t> b)
  {
    if (!b.empty())
    {
      std::memcpy(Extend(b.size()), b.data(), b.size());
    }
  }
  /// Empty, keeping the memory.
  void Clear() { size_ = 0; }
  void Reserve(size_t n)
  {
    if (n <= capacity_)
    {
      return;
    }
    // NOLINTNEXTLINE(modernize-avoid-c-arrays): its size is known as it runs
    auto bigger = std::make_unique_for_overwrite<uint8_t[]>(n);
    if (size_ > 0)
    {
      std::memcpy(bigger.get(), data_.get(), size_);
    }
    data_ = std::move(bigger);
    capacity_ = n;
  }
  void swap(Buffer& o) noexcept
  {
    data_.swap(o.data_);
    std::swap(size_, o.size_);
    std::swap(capacity_, o.capacity_);
  }

  uint8_t* data() { return data_.get(); }
  const uint8_t* data() const { return data_.get(); }
  size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }
  size_t capacity() const { return capacity_; }
  // NOLINTNEXTLINE(google-explicit-constructor): used where a ByteView goes
  operator std::span<const uint8_t>() const { return {data_.get(), size_}; }

 private:
  // NOLINTNEXTLINE(modernize-avoid-c-arrays): its size is known as it runs
  std::unique_ptr<uint8_t[]> data_;
  size_t size_ = 0;
  size_t capacity_ = 0;
};

}  // namespace spanly

#endif  // CORE_BUFFER_HPP_
