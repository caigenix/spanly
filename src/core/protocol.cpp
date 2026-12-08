// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol.hpp"

#include <array>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace spanly {

void PutU32(Bytes& out, uint32_t v) {
  out.push_back(static_cast<uint8_t>(v >> 24));
  out.push_back(static_cast<uint8_t>(v >> 16));
  out.push_back(static_cast<uint8_t>(v >> 8));
  out.push_back(static_cast<uint8_t>(v));
}

uint32_t U32At(ByteView p, size_t i) {
  return static_cast<uint32_t>(p[i]) << 24 |
         static_cast<uint32_t>(p[i + 1]) << 16 |
         static_cast<uint32_t>(p[i + 2]) << 8 | static_cast<uint32_t>(p[i + 3]);
}

float F32At(ByteView p, size_t i) {
  uint32_t bits = U32At(p, i);
  float f;
  std::memcpy(&f, &bits, sizeof f);
  return f;
}

Bytes Encode(Msg type, ByteView payload) {
  // The header as one array: with push_back after reserve(), GCC 15 at -O3
  // wrongly warns about freeing a non-heap pointer (-Wfree-nonheap-object).
  auto size = static_cast<uint32_t>(payload.size());
  const std::array<uint8_t, kHeader> header{kMarker,
                                            static_cast<uint8_t>(type),
                                            static_cast<uint8_t>(size >> 24U),
                                            static_cast<uint8_t>(size >> 16U),
                                            static_cast<uint8_t>(size >> 8U),
                                            static_cast<uint8_t>(size)};
  Bytes d;
  d.reserve(kHeader + payload.size());
  d.insert(d.end(), header.begin(), header.end());
  d.insert(d.end(), payload.begin(), payload.end());
  return d;
}

bool Plausible(uint8_t type, size_t len) {
  switch (static_cast<Msg>(type)) {
    case Msg::kNop:
      return len == 0;
    case Msg::kTouch:
    case Msg::kZoom:
      return len == 9;
    case Msg::kHello:
      return len >= 12 && len <= 64;
    case Msg::kAck:
      return len == 4;
    case Msg::kScroll:
      return len == 19;
    case Msg::kPen:
      return len == 14;
    case Msg::kViewing:
      return len == 1;
    case Msg::kShareSize:
      return len == 12;
    case Msg::kShareConfig:
      return len >= 1 && len <= 4096;
    case Msg::kShareFrame:
      return len >= 2 && len <= (16u << 20);
    case Msg::kShareStatus:
      return len == 2;
    case Msg::kShareAudio:
      return len >= 4 && len <= 65536 && len % 4 == 0;
    case Msg::kMicAudio:
      return len >= 2 && len <= 65536 && len % 2 == 0;
    case Msg::kStandby:
      return len == 16;
    case Msg::kKeyframeRequest:
      return len == 0;
    case Msg::kSetMode:
      return len == 1;
    case Msg::kSetDisplayOptions:
      return len == 3;
    case Msg::kKey:
      return len >= 2 && len <= 258;
    default:
      return false;
  }
}

void Reader::Push(ByteView data) {
  if (start_ > 0 && start_ * 2 > buf_.size()) {
    buf_.erase(buf_.begin(), buf_.begin() + static_cast<ptrdiff_t>(start_));
    start_ = 0;
  }
  buf_.insert(buf_.end(), data.begin(), data.end());
}

std::optional<Message> Reader::Next() {
  while (buf_.size() - start_ >= kHeader) {
    ByteView b(buf_.data() + start_, buf_.size() - start_);
    size_t len = U32At(b, 2);
    if (b[0] != kMarker || !Plausible(b[1], len)) {
      ++start_;
      ++skipped;
      continue;
    }
    if (b.size() < kHeader + len) return std::nullopt;
    Message m{b[1], Bytes(b.begin() + kHeader,
                          b.begin() + static_cast<ptrdiff_t>(kHeader + len))};
    start_ += kHeader + len;
    return m;
  }
  return std::nullopt;
}

Hello Hello::Parse(ByteView p) {
  Hello h;
  h.w = static_cast<int>(U32At(p, 0));
  h.h = static_cast<int>(U32At(p, 4));
  h.dpi = static_cast<int>(U32At(p, 8));
  if (p.size() >= 16) h.caps = U32At(p, 12);
  if (p.size() >= 24) {
    h.max_w = static_cast<int>(U32At(p, 16));
    h.max_h = static_cast<int>(U32At(p, 20));
  }
  if (p.size() >= 40) h.id = ToHex(p.subspan(24, 16));
  if (p.size() > 40)
    h.name.assign(reinterpret_cast<const char*>(p.data() + 40), p.size() - 40);
  return h;
}

std::string ToHex(ByteView b) {
  static const char* hex = "0123456789abcdef";
  std::string s;
  s.reserve(b.size() * 2);
  for (uint8_t c : b) {
    s += hex[static_cast<unsigned>(c) >> 4U];
    s += hex[static_cast<unsigned>(c) & 15U];
  }
  return s;
}

SplitAccessUnit SplitParameterSets(ByteView annex_b, bool hevc) {
  SplitAccessUnit out;
  Bytes config;
  static constexpr uint8_t kStart[] = {0, 0, 0, 1};
  for (ByteView nal : NalUnits(annex_b)) {
    // H.264: SPS 7, PPS 8, delimiter 9 (low 5 bits). HEVC: VPS 32, SPS 33, PPS
    // 34, delimiter 35 (bits 1-6).
    uint8_t type = nal.empty() ? 0
                   : hevc      ? static_cast<uint8_t>((nal[0] >> 1U) & 0x3FU)
                               : static_cast<uint8_t>(nal[0] & 0x1FU);
    if (type == (hevc ? 35 : 9)) continue;  // access unit delimiter
    bool parameter_set =
        hevc ? type >= 32 && type <= 34 : type == 7 || type == 8;
    Bytes& to = parameter_set ? config : out.picture;
    to.insert(to.end(), std::begin(kStart), std::end(kStart));
    to.insert(to.end(), nal.begin(), nal.end());
  }
  if (!config.empty()) out.config = std::move(config);
  return out;
}

std::vector<ByteView> NalUnits(ByteView s) {
  // (start code offset, payload offset)
  std::vector<std::pair<size_t, size_t>> starts;
  for (size_t i = 0; i + 3 <= s.size();) {
    if (s[i] == 0 && s[i + 1] == 0 && s[i + 2] == 1) {
      starts.emplace_back(i > 0 && s[i - 1] == 0 ? i - 1 : i, i + 3);
      i += 3;
    } else {
      ++i;
    }
  }
  std::vector<ByteView> out;
  for (size_t n = 0; n < starts.size(); ++n) {
    size_t end = n + 1 < starts.size() ? starts[n + 1].first : s.size();
    out.push_back(s.subspan(starts[n].second, end - starts[n].second));
  }
  return out;
}

}  // namespace spanly
