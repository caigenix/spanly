// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_HOST_STATS_HPP_
#define APP_HOST_STATS_HPP_
// Counters for --stats, shared by the encoder output thread and the logger.

#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>

#include "core/link/link.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly
{

class Stats
{
 public:
  /// A frame sent: `send`, how long that took the encoder's thread, of which
  /// `cost` says how much went to UDP datagrams.
  void CountFrame(size_t bytes, std::chrono::nanoseconds send,
                  const SendCost& cost);
  void Drop();
  void Latency(double ms);
  void Audio(ByteView pcm);
  /// One line for the last `seconds`, or nothing if idle; resets the counters.
  std::optional<std::string> Report(double seconds);

 private:
  std::mutex m_;
  size_t frames_ = 0;
  size_t bytes_ = 0;
  size_t dropped_ = 0;
  size_t acks_ = 0;
  double latency_ms_ = 0;
  double max_latency_ms_ = 0;
  std::chrono::nanoseconds send_{};
  std::chrono::nanoseconds max_send_{};
  std::chrono::nanoseconds in_system_{};
  uint64_t datagrams_ = 0;
  uint64_t refused_ = 0;
  int audio_peak_ = 0;
};

}  // namespace spanly

#endif  // APP_HOST_STATS_HPP_
