// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_HOST_INPUT_QUEUE_HPP_
#define APP_HOST_INPUT_QUEUE_HPP_
// The devices' input on its way from their links' threads to the main thread,
// which plays it (platform::Pointer). Each event is a plain value in the
// queue's own memory, kept from one batch to the next, so a touch, a pen or a
// mouse moving allocates nothing here.

#include <cstdint>
#include <memory>
#include <mutex>
#include <utility>
#include <variant>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly
{

class DeviceSession;

/// The messages without a type of their own (docs/PROTOCOL.md, "Input").
struct TouchEvent
{
  TouchAction action = TouchAction::kDown;
  float x = 0;
  float y = 0;
};
struct ScrollEvent
{
  ScrollKind kind = ScrollKind::kFingers;
  ScrollPhase phase = ScrollPhase::kBegan;
  bool last = false;
  float x = 0;
  float y = 0;
  float dx = 0;
  float dy = 0;
};
struct ZoomEvent
{
  ZoomStep step = ZoomStep::kIn;
  float x = 0;
  float y = 0;
};
struct WheelEvent
{
  float x = 0;
  float y = 0;
  float dx = 0;
  float dy = 0;
};
using TouchesEvent = InplaceVector<Finger, kMaxTouches>;

struct InputEvent
{
  std::shared_ptr<DeviceSession> session;  // of the device it came from
  std::variant<TouchEvent, ScrollEvent, ZoomEvent, PenEvent, MouseEvent,
               WheelEvent, KeyEvent, TouchesEvent>
      what;
};

class InputQueue
{
 public:
  using Batch = std::vector<InputEvent>;

  /// Any thread. True if nothing was waiting: the main thread has to be told
  /// (once for all that comes until it takes them).
  bool Push(InputEvent event)
  {
    std::scoped_lock l(m_);
    queued_.push_back(std::move(event));
    return queued_.size() == 1;
  }
  /// Everything waiting, in order, into `batch` (empty), whose memory the queue
  /// goes on with.
  void Take(Batch& batch)
  {
    std::scoped_lock l(m_);
    queued_.swap(batch);
  }

 private:
  std::mutex m_;
  Batch queued_;
};

}  // namespace spanly

#endif  // APP_HOST_INPUT_QUEUE_HPP_
