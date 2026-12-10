// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/stats.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <format>
#include <string>

namespace spanly {

void Stats::CountFrame(size_t bytes) {
  std::scoped_lock l(m_);
  ++frames_;
  bytes_ += bytes;
}

void Stats::Drop() {
  std::scoped_lock l(m_);
  ++dropped_;
}

void Stats::Latency(double ms) {
  std::scoped_lock l(m_);
  ++acks_;
  latency_ms_ += ms;
  max_latency_ms_ = std::max(max_latency_ms_, ms);
}

void Stats::Audio(const Bytes& pcm) {
  int peak = 0;
  for (size_t i = 0; i + 1 < pcm.size(); i += 2) {
    int16_t s = 0;
    std::memcpy(&s, pcm.data() + i, 2);
    peak = std::max(peak, std::abs(static_cast<int>(s)));
  }
  std::scoped_lock l(m_);
  audio_peak_ = std::max(audio_peak_, peak);
}

std::optional<std::string> Stats::Report(double seconds) {
  std::scoped_lock l(m_);
  std::optional<std::string> line;
  if (frames_ > 0) {
    line = std::format(
        "{:.0f} fps, glass-to-decoded avg {:.1f} ms / max {:.1f} ms, {:.1f} "
        "Mbit/s, {} skipped",
        static_cast<double>(frames_) / seconds,
        acks_ ? latency_ms_ / static_cast<double>(acks_) : 0.0, max_latency_ms_,
        static_cast<double>(bytes_) * 8 / seconds / 1e6, dropped_);
    if (audio_peak_ > 0) *line += std::format(", audio peak {}", audio_peak_);
  } else if (audio_peak_ > 0) {
    line = std::format("audio peak {}", audio_peak_);
  }
  frames_ = bytes_ = dropped_ = acks_ = 0;
  latency_ms_ = max_latency_ms_ = 0;
  audio_peak_ = 0;
  return line;
}

}  // namespace spanly
