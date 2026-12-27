// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_PICTURE_QUEUE_HPP_
#define PLATFORM_WINDOWS_PICTURE_QUEUE_HPP_
// Pictures on their way from the connection's thread to the decoder's, for the
// windows that show a device's or another computer's screen. Their memory goes
// round: once a few have held the largest picture, no more is allocated.

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <utility>
#include <vector>

#include "core/buffer.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly::platform::win
{

class PictureQueue
{
 public:
  struct Unit
  {
    Buffer au;  // one access unit, Annex B
    uint32_t id = 0;
  };

  /// Parameter sets: they go in front of the next picture.
  void Config(ByteView annex_b)
  {
    std::scoped_lock l(m_);
    config_.Clear();
    config_.Append(annex_b);
  }

  void Push(ByteView annex_b, uint32_t id = 0)
  {
    {
      std::scoped_lock l(m_);
      Unit unit;
      if (!spare_.empty())
      {
        unit = std::move(spare_.back());
        spare_.pop_back();
      }
      unit.au.Clear();
      unit.au.Append(config_);
      unit.au.Append(annex_b);
      unit.id = id;
      config_.Clear();
      waiting_.push_back(std::move(unit));
    }
    wake_.notify_one();
  }

  /// A new stream: what waits belongs to the old one.
  void Reset()
  {
    std::scoped_lock l(m_);
    reset_ = true;
    config_.Clear();
    waiting_.clear();
  }

  void Stop()
  {
    {
      std::scoped_lock l(m_);
      stopping_ = true;
    }
    wake_.notify_all();
  }

  /// The decoder's thread: waits for the next picture and swaps it for the
  /// last one; false once stopped. `reset`: it starts a new stream.
  bool Pop(Unit& unit, bool& reset)
  {
    std::unique_lock l(m_);
    if (unit.au.capacity() > 0)
    {
      spare_.push_back(std::move(unit));
    }
    wake_.wait(l, [this] { return stopping_ || !waiting_.empty(); });
    if (stopping_)
    {
      return false;
    }
    unit = std::move(waiting_.front());
    waiting_.pop_front();
    reset = std::exchange(reset_, false);
    return true;
  }

 private:
  std::mutex m_;
  std::condition_variable wake_;
  std::deque<Unit> waiting_;
  std::vector<Unit> spare_;
  Buffer config_;
  bool reset_ = false;
  bool stopping_ = false;
};

}  // namespace spanly::platform::win

#endif  // PLATFORM_WINDOWS_PICTURE_QUEUE_HPP_
