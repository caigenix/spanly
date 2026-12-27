// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/host/stats.hpp"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <format>
#include <string>

namespace spanly
{

void Stats::CountFrame(size_t bytes, std::chrono::nanoseconds send,
                       const SendCost& cost)
{
  std::scoped_lock l(m_);
  ++frames_;
  bytes_ += bytes;
  send_ += send;
  max_send_ = std::max(max_send_, send);
  in_system_ += cost.in_system;
  datagrams_ += cost.datagrams;
  refused_ += cost.refused;
}

void Stats::Drop()
{
  std::scoped_lock l(m_);
  ++dropped_;
}

void Stats::Latency(double ms)
{
  std::scoped_lock l(m_);
  ++acks_;
  latency_ms_ += ms;
  max_latency_ms_ = std::max(max_latency_ms_, ms);
}

void Stats::Audio(ByteView pcm)
{
  int peak = 0;
  for (size_t i = 0; i + 1 < pcm.size(); i += 2)
  {
    int16_t s = 0;
    std::memcpy(&s, pcm.data() + i, 2);
    peak = std::max(peak, std::abs(static_cast<int>(s)));
  }
  std::scoped_lock l(m_);
  audio_peak_ = std::max(audio_peak_, peak);
}

std::optional<std::string> Stats::Report(double seconds)
{
  std::scoped_lock l(m_);
  constexpr double kMega = 1e6;
  std::optional<std::string> line;
  if (frames_ > 0)
  {
    line = std::format(
        "{:.0f} fps, glass-to-decoded avg {:.1f} ms / max {:.1f} ms, {:.1f} "
        "Mbit/s, {} skipped",
        static_cast<double>(frames_) / seconds,
        acks_ > 0 ? latency_ms_ / static_cast<double>(acks_) : 0.0,
        max_latency_ms_,
        static_cast<double>(bytes_) * CHAR_BIT / seconds / kMega, dropped_);
    // What sending took the encoder's thread (over UDP, the datagrams go out
    // right there: so much of it was in the system's send calls).
    auto us = [](std::chrono::nanoseconds t) {
      return std::chrono::duration<double, std::micro>(t).count();
    };
    auto per_frame = static_cast<double>(frames_);
    *line += std::format(", sending avg {:.0f} µs / max {:.0f} µs",
                         us(send_) / per_frame, us(max_send_));
    if (datagrams_ > 0)
    {
      *line += std::format(
          " ({:.0f} µs in sendto for {:.0f} datagrams a frame, {} refused)",
          us(in_system_) / per_frame,
          static_cast<double>(datagrams_) / per_frame, refused_);
    }
    if (audio_peak_ > 0)
    {
      *line += std::format(", audio peak {}", audio_peak_);
    }
  }
  else if (audio_peak_ > 0)
  {
    line = std::format("audio peak {}", audio_peak_);
  }
  frames_ = bytes_ = dropped_ = acks_ = 0;
  latency_ms_ = max_latency_ms_ = 0;
  send_ = max_send_ = in_system_ = {};
  datagrams_ = refused_ = 0;
  audio_peak_ = 0;
  return line;
}

}  // namespace spanly
