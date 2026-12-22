// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol/flow.hpp"

#include <algorithm>
#include <cmath>

namespace spanly {

void FlowControl::Reset(uint32_t max_in_flight) {
  std::scoped_lock l(m_);
  last_acked_ = next_id_ - 1;
  last_ack_ = Clock::now();
  sent_at_.clear();
  max_in_flight_ = max_in_flight;
}

void FlowControl::SetMaxInFlight(uint32_t n) {
  std::scoped_lock l(m_);
  max_in_flight_ = n;
}

uint32_t FlowControl::RegisterFrame(Clock::time_point captured) {
  std::scoped_lock l(m_);
  uint32_t id = next_id_++;
  sent_at_[id] = captured;
  return id;
}

std::optional<double> FlowControl::Acked(uint32_t id) {
  std::scoped_lock l(m_);
  // Not newer than the last ACK.
  if (static_cast<int32_t>(id - last_acked_) <= 0) return std::nullopt;
  last_acked_ = id;
  last_ack_ = Clock::now();
  auto it = sent_at_.find(id);
  std::optional<double> ms;
  if (it != sent_at_.end()) {
    ms = std::chrono::duration<double, std::milli>(Clock::now() - it->second)
             .count();
  }
  sent_at_.erase(sent_at_.begin(), sent_at_.upper_bound(id));
  if (ms) {
    ++window_.acks;
    latency_sum_ += *ms;
  }
  return ms;
}

bool FlowControl::TooManyInFlight() {
  std::scoped_lock l(m_);
  if (next_id_ - 1 - last_acked_ < max_in_flight_) return false;
  if (Clock::now() - last_ack_ > std::chrono::milliseconds(250)) {
    last_acked_ = next_id_ - 1;
    last_ack_ = Clock::now();
    sent_at_.clear();
    return false;
  }
  ++window_.skipped;
  return true;
}

FlowControl::Window FlowControl::TakeWindow() {
  std::scoped_lock l(m_);
  Window w = window_;
  w.avg_latency_ms = w.acks ? latency_sum_ / w.acks : 0;
  window_ = {};
  latency_sum_ = 0;
  return w;
}

std::optional<double> AdaptBitrate(double current, double max,
                                   const FlowControl::Window& w) {
  // Screen idle: nothing to learn.
  if (w.acks + w.skipped < 10) return std::nullopt;
  double target = current;
  if (w.skipped > (w.acks + w.skipped) / 5 || w.avg_latency_ms > 90) {
    target = std::max(3.0, current * 0.75);
  } else if (w.skipped == 0 && w.avg_latency_ms < 60) {
    target = std::min(max, current * 1.1);
  }
  if (std::abs(target - current) < 0.5) return std::nullopt;
  return target;
}

}  // namespace spanly
