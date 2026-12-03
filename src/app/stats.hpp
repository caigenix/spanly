// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_APP_STATS_HPP_
#define SRC_APP_STATS_HPP_
// Counters for --stats, shared by the encoder output thread and the logger.

#include <mutex>
#include <optional>
#include <string>

#include "core/protocol.hpp"

namespace spanly {

class Stats {
 public:
  void CountFrame(size_t bytes);
  void Drop();
  void Latency(double ms);
  void Audio(const Bytes& pcm);
  /// One line for the last `seconds`, or nothing if idle; resets the counters.
  std::optional<std::string> Report(double seconds);

 private:
  std::mutex m_;
  size_t frames_ = 0, bytes_ = 0, dropped_ = 0, acks_ = 0;
  double latency_ms_ = 0, max_latency_ms_ = 0;
  int audio_peak_ = 0;
};

}  // namespace spanly

#endif  // SRC_APP_STATS_HPP_
