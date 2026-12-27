// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_FLOW_HPP_
#define CORE_PROTOCOL_FLOW_HPP_
// Frames sent but not yet decoded on the device (it ACKs each one), the latency
// those ACKs reveal, and the adaptive bitrate built on them.

#include <array>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>

namespace spanly
{

using Clock = std::chrono::steady_clock;

/// Frames sent and not yet ACKed before captures are skipped. Wi-Fi's longer
/// round trip needs more.
constexpr uint32_t kUsbInFlight = 3;
constexpr uint32_t kWifiInFlight = 6;

class FlowControl
{
 public:
  struct Window
  {
    uint32_t acks = 0;
    double avg_latency_ms = 0;
    uint32_t skipped = 0;
  };

  /// Forget what's in flight (new stream).
  void Reset(uint32_t max_in_flight);
  void SetMaxInFlight(uint32_t n);

  /// Id for a frame about to be sent; `captured` is when its picture was taken.
  uint32_t RegisterFrame(Clock::time_point captured);

  /// The device decoded frame `id` (and so everything before it): its latency
  /// in ms.
  std::optional<double> Acked(uint32_t id);

  /// True while the device is behind (skip this capture). Stops waiting after
  /// 250 ms without ACKs.
  bool TooManyInFlight();

  Window TakeWindow();

 private:
  /// The last frames sent, by their IDs: a few more than are ever in flight.
  /// One that falls out of here only leaves its latency unmeasured.
  static constexpr uint32_t kRemembered = 16;
  static_assert(kRemembered > kWifiInFlight);
  struct Sent
  {
    uint32_t id = 0;  // 0: none
    Clock::time_point captured;
  };

  std::mutex m_;
  uint32_t max_in_flight_ = kUsbInFlight;
  uint32_t next_id_ = 1;
  uint32_t last_acked_ = 0;
  Clock::time_point last_ack_ = Clock::now();
  std::array<Sent, kRemembered> sent_;  // frame `id` at id % kRemembered
  Window window_;
  double latency_sum_ = 0;
};

/// Every second: lower the bitrate when frames queue up or latency climbs, and
/// creep back up when the link has headroom. Returns the new bitrate (Mbit/s)
/// if it changed meaningfully.
std::optional<double> AdaptBitrate(double current, double max,
                                   const FlowControl::Window& w);

}  // namespace spanly

#endif  // CORE_PROTOCOL_FLOW_HPP_
