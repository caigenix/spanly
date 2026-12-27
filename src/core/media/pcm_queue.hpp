// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_MEDIA_PCM_QUEUE_HPP_
#define CORE_MEDIA_PCM_QUEUE_HPP_
// Sound between the thread that receives it and the one that plays it: 16-bit
// samples in a fixed ring, in the object itself. Never more than about 150 ms
// behind: it drops new sound rather than drift.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>

#include "core/media/audio_codec.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly
{

class PcmQueue
{
 public:
  explicit PcmQueue(size_t channels) : channels_(channels) {}

  /// `pcm`: whole 16-bit samples, interleaved.
  void Push(ByteView pcm)
  {
    size_t n = pcm.size() / sizeof(int16_t);
    std::scoped_lock l(m_);
    if (size_ > kMaxBehind * channels_ || n > kCapacity - size_)
    {
      return;
    }
    size_t at = (first_ + size_) % kCapacity;
    size_t head = std::min(n, kCapacity - at);
    if (head > 0)
    {
      std::memcpy(&samples_[at], pcm.data(), head * sizeof(int16_t));
    }
    if (n > head)
    {
      std::memcpy(samples_.data(), pcm.data() + head * sizeof(int16_t),
                  (n - head) * sizeof(int16_t));
    }
    size_ += n;
  }

  /// The next samples, whole frames, `n` at most; how many there were.
  size_t Pop(int16_t* out, size_t n)
  {
    std::scoped_lock l(m_);
    n = std::min(n, size_);
    n -= n % channels_;
    size_t head = std::min(n, kCapacity - first_);
    std::copy_n(samples_.begin() + static_cast<ptrdiff_t>(first_), head, out);
    std::copy_n(samples_.begin(), n - head, out + head);
    first_ = (first_ + n) % kCapacity;
    size_ -= n;
    return n;
  }

  /// Whole frames waiting.
  size_t Frames()
  {
    std::scoped_lock l(m_);
    return size_ / channels_;
  }

 private:
  static constexpr size_t kMillisecond = kAudioRate / 1000;
  static constexpr size_t kMaxBehind = 150 * kMillisecond;  // frames
  // Room for that in stereo and what comes on top: a message's worth.
  static constexpr size_t kCapacity =
      2 * kMaxBehind + kMaxPcm / sizeof(int16_t);

  const size_t channels_;
  std::mutex m_;
  std::array<int16_t, kCapacity> samples_{};
  size_t first_ = 0;
  size_t size_ = 0;
};

}  // namespace spanly

#endif  // CORE_MEDIA_PCM_QUEUE_HPP_
