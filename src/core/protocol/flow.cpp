// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol/flow.hpp"

#include <algorithm>
#include <cmath>

namespace spanly
{

using std::chrono_literals::operator""ms;

void FlowControl::Reset(uint32_t max_in_flight)
{
  std::scoped_lock l(m_);
  last_acked_ = next_id_ - 1;
  last_ack_ = Clock::now();
  sent_.fill({});
  max_in_flight_ = max_in_flight;
}

void FlowControl::SetMaxInFlight(uint32_t n)
{
  std::scoped_lock l(m_);
  max_in_flight_ = n;
}

uint32_t FlowControl::RegisterFrame(Clock::time_point captured)
{
  std::scoped_lock l(m_);
  uint32_t id = next_id_++;
  sent_[id % kRemembered] = {id, captured};
  return id;
}

std::optional<double> FlowControl::Acked(uint32_t id)
{
  std::scoped_lock l(m_);
  // Not newer than the last ACK.
  if (static_cast<int32_t>(id - last_acked_) <= 0)
  {
    return std::nullopt;
  }
  last_acked_ = id;
  last_ack_ = Clock::now();
  const Sent& sent = sent_[id % kRemembered];
  if (id == 0 || sent.id != id)
  {
    return std::nullopt;
  }
  double ms =
      std::chrono::duration<double, std::milli>(last_ack_ - sent.captured)
          .count();
  ++window_.acks;
  latency_sum_ += ms;
  return ms;
}

bool FlowControl::TooManyInFlight()
{
  constexpr auto kGiveUpAfter = 250ms;
  std::scoped_lock l(m_);
  if (next_id_ - 1 - last_acked_ < max_in_flight_)
  {
    return false;
  }
  if (Clock::now() - last_ack_ > kGiveUpAfter)
  {
    last_acked_ = next_id_ - 1;
    last_ack_ = Clock::now();
    sent_.fill({});
    return false;
  }
  ++window_.skipped;
  return true;
}

FlowControl::Window FlowControl::TakeWindow()
{
  std::scoped_lock l(m_);
  Window w = window_;
  w.avg_latency_ms = w.acks > 0 ? latency_sum_ / w.acks : 0;
  window_ = {};
  latency_sum_ = 0;
  return w;
}

std::optional<double> AdaptBitrate(double current, double max,
                                   const FlowControl::Window& w)
{
  // Fewer frames in the window: the screen is idle, nothing to learn.
  constexpr uint32_t kMinFrames = 10;
  // Too much: more than one frame in kSkippedShare skipped, or this slow.
  constexpr uint32_t kSkippedShare = 5;
  constexpr double kSlowMs = 90;
  constexpr double kFastMs = 60;
  constexpr double kDown = 0.75;
  constexpr double kUp = 1.1;
  constexpr double kMinMbps = 3;
  constexpr double kMinStep = 0.5;

  uint32_t frames = w.acks + w.skipped;
  if (frames < kMinFrames)
  {
    return std::nullopt;
  }
  double target = current;
  if (w.skipped > frames / kSkippedShare || w.avg_latency_ms > kSlowMs)
  {
    target = std::max(kMinMbps, current * kDown);
  }
  else if (w.skipped == 0 && w.avg_latency_ms < kFastMs)
  {
    target = std::min(max, current * kUp);
  }
  if (std::abs(target - current) < kMinStep)
  {
    return std::nullopt;
  }
  return target;
}

}  // namespace spanly
