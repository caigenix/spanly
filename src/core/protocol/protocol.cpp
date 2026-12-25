// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol/protocol.hpp"

#include <algorithm>
#include <array>
#include <cmath>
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

void PutU32(uint8_t* out, uint32_t v) {
  out[0] = static_cast<uint8_t>(v >> 24);
  out[1] = static_cast<uint8_t>(v >> 16);
  out[2] = static_cast<uint8_t>(v >> 8);
  out[3] = static_cast<uint8_t>(v);
}

uint32_t U32At(ByteView p, size_t i) {
  return static_cast<uint32_t>(p[i]) << 24 |
         static_cast<uint32_t>(p[i + 1]) << 16 |
         static_cast<uint32_t>(p[i + 2]) << 8 | static_cast<uint32_t>(p[i + 3]);
}

float F32At(ByteView p, size_t i) {
  uint32_t bits = U32At(p, i);
  float f = 0;
  std::memcpy(&f, &bits, sizeof f);
  return f;
}

float InputF32At(ByteView p, size_t i) {
  float f = F32At(p, i);
  if (std::isnan(f)) return 0;
  return std::clamp(f, -kMaxInputValue, kMaxInputValue);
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

void EncodeTo(Buffer& out, Msg type, ByteView head, ByteView body) {
  size_t size = head.size() + body.size();
  uint8_t* p = out.Extend(kHeader + size);
  p[0] = kMarker;
  p[1] = static_cast<uint8_t>(type);
  PutU32(p + 2, static_cast<uint32_t>(size));
  CopyJoined(head, body, 0, size, p + kHeader);
}

void CopyJoined(ByteView head, ByteView body, size_t off, size_t n,
                uint8_t* out) {
  if (off < head.size()) {
    size_t from_head = std::min(n, head.size() - off);
    std::memcpy(out, head.data() + off, from_head);
    out += from_head;
    n -= from_head;
    off = 0;
  } else {
    off -= head.size();
  }
  if (n > 0) std::memcpy(out, body.data() + off, n);
}

bool IsInput(uint8_t type) {
  switch (static_cast<Msg>(type)) {
    case Msg::kTouch:
    case Msg::kScroll:
    case Msg::kZoom:
    case Msg::kPen:
    case Msg::kKey:
    case Msg::kMouse:
    case Msg::kWheel:
    case Msg::kTouches:
      return true;
    default:
      return false;
  }
}

bool Plausible(uint8_t type, size_t length) {
  switch (static_cast<Msg>(type)) {
    case Msg::kNop:
      return length == 0;
    case Msg::kTouch:
    case Msg::kZoom:
      return length == 9;
    case Msg::kHello:
      return length >= kHelloFixed && length <= kHelloFixed + 24;
    case Msg::kAck:
      return length == 4;
    case Msg::kScroll:
      return length == 19;
    case Msg::kPen:
      return length == kPenSize;
    case Msg::kViewing:
      return length == 1;
    case Msg::kShareSize:
      return length == 12;
    case Msg::kShareConfig:
      return length >= 1 && length <= 4096;
    case Msg::kShareFrame:
      return length >= 2 && length <= (16u << 20);
    case Msg::kShareStatus:
      return length == 2;
    case Msg::kShareAudio:
      return length >= 4 && length <= 65536 && length % 4 == 0;
    case Msg::kMicAudio:
      return length >= 2 && length <= 65536 && length % 2 == 0;
    case Msg::kStandby:
      return length == 16;
    case Msg::kKeyframeRequest:
    case Msg::kUdpLost:
      return length == 0;
    case Msg::kSetMode:
      return length == 1;
    case Msg::kSetDisplayOptions:
      return length == 4;
    case Msg::kKey:
      return length >= 2 && length <= 258;
    case Msg::kMouse:
      return length == 10;
    case Msg::kWheel:
      return length == 16;
    case Msg::kTouches:
      return length >= 11 && length <= 1 + 10 * kMaxTouches &&
             (length - 1) % 10 == 0;
    default:
      return false;
  }
}

bool PlausibleToViewer(uint8_t type, size_t length) {
  switch (static_cast<Msg>(type)) {
    case Msg::kNop:
    case Msg::kHelloRequest:
    case Msg::kShareStart:
    case Msg::kShareStop:
    case Msg::kMicStart:
    case Msg::kMicStop:
    case Msg::kUdpReady:
    case Msg::kStreamStop:
    case Msg::kDenied:
      return length == 0;
    case Msg::kSize:
      return length == 8 || length == 12;
    case Msg::kConfig:
      return length >= 1 && length <= 4096;
    case Msg::kFrame:
    case Msg::kFramePart:  // a part may be empty: the end of a picture
      return length >= 6 && length <= (16u << 20);
    case Msg::kDisplay:
      return length == 1;
    case Msg::kAudio:  // one Opus packet
      return length >= 1 && length <= 1275;
    case Msg::kPair:
      return length >= 33 && length <= 32 + 256;
    case Msg::kUdpOffer:
      return length == 18;
    case Msg::kIdentity:
      return length >= 17 && length <= 16 + 256;
    case Msg::kMode:
      return length == 3;
    case Msg::kDisplayOptions:
      return length == 5;
    case Msg::kRemotePointer:
      return length == 9;
    case Msg::kRemoteScroll:
      return length == 16;
    case Msg::kRemoteKey:
      return length >= 2 && length <= 258;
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
  if (p.size() < kHelloFixed) return h;
  h.w = static_cast<int>(U32At(p, 0));
  h.h = static_cast<int>(U32At(p, 4));
  h.dpi = static_cast<int>(U32At(p, 8));
  h.caps = U32At(p, 12);
  h.max_w = static_cast<int>(U32At(p, 16));
  h.max_h = static_cast<int>(U32At(p, 20));
  h.refresh = static_cast<int>(U32At(p, 24));
  if (h.refresh < 30 || h.refresh > 480) h.refresh = 60;
  h.id = ToHex(p.subspan(28, 16));
  h.name.assign(reinterpret_cast<const char*>(p.data() + kHelloFixed),
                p.size() - kHelloFixed);
  OneLine(h.name);
  return h;
}

bool Hello::PlausibleScreen(ByteView p) {
  return p.size() >= kHelloFixed && U32At(p, 0) <= kMaxScreenSide &&
         U32At(p, 4) <= kMaxScreenSide && U32At(p, 8) <= kMaxScreenSide;
}

Bytes Hello::Encode() const {
  Bytes p;
  for (int v : {w, h, dpi}) PutU32(p, static_cast<uint32_t>(v));
  PutU32(p, caps);
  for (int v : {max_w, max_h, refresh}) PutU32(p, static_cast<uint32_t>(v));
  // The ID as 16 bytes from its hex (zeros where it has none).
  for (size_t i = 0; i < 16; ++i) {
    unsigned byte = 0;
    if (id.size() >= 2 * i + 2) {
      auto digit = [](char c) -> unsigned {
        return c >= 'a' ? static_cast<unsigned>(c - 'a' + 10)
                        : static_cast<unsigned>(c - '0');
      };
      byte = digit(id[2 * i]) << 4U | digit(id[2 * i + 1]);
    }
    p.push_back(static_cast<uint8_t>(byte));
  }
  std::string n = name.substr(0, 24);
  p.insert(p.end(), n.begin(), n.end());
  return p;
}

namespace {

void PutF32(Bytes& out, float f) {
  uint32_t bits = 0;
  std::memcpy(&bits, &f, sizeof bits);
  PutU32(out, bits);
}

}  // namespace

PenEvent PenEvent::Parse(ByteView p) {
  return {p[0],
          p[1],
          InputF32At(p, 2),
          InputF32At(p, 6),
          InputF32At(p, 10),
          InputF32At(p, 14),
          InputF32At(p, 18)};
}

Bytes PenEvent::Encode() const {
  Bytes p{action, buttons};
  for (float f : {x, y, pressure, tilt_x, tilt_y}) PutF32(p, f);
  return p;
}

MouseEvent MouseEvent::Parse(ByteView p) {
  return {p[0], p[1], InputF32At(p, 2), InputF32At(p, 6)};
}

Bytes MouseEvent::Encode() const {
  Bytes p{action, button};
  PutF32(p, x);
  PutF32(p, y);
  return p;
}

std::vector<Finger> ParseTouches(ByteView p) {
  std::vector<Finger> out;
  size_t count = std::min<size_t>(p[0], (p.size() - 1) / 10);
  for (size_t i = 0; i < count; ++i) {
    size_t at = 1 + 10 * i;
    out.push_back(
        {p[at], p[at + 1], InputF32At(p, at + 2), InputF32At(p, at + 6)});
  }
  return out;
}

Bytes EncodeTouches(const std::vector<Finger>& fingers) {
  Bytes p{static_cast<uint8_t>(std::min(fingers.size(), kMaxTouches))};
  for (size_t i = 0; i < p[0]; ++i) {
    p.push_back(fingers[i].id);
    p.push_back(fingers[i].action);
    PutF32(p, fingers[i].x);
    PutF32(p, fingers[i].y);
  }
  return p;
}

std::optional<KeyEvent> KeyEvent::Parse(ByteView p) {
  KeyEvent k;
  k.kind = p[0];
  switch (k.kind) {
    case kText:
      k.text.assign(reinterpret_cast<const char*>(p.data() + 1), p.size() - 1);
      return k;
    case kHid:
      if (p.size() != 4) return std::nullopt;
      k.pressed = p[1] != 0;
      k.usage = static_cast<uint16_t>(p[2] << 8U | p[3]);
      return k;
    default:
      return k;  // for touch-screen hosts
  }
}

Bytes KeyEvent::Encode() const {
  Bytes p{kind};
  if (kind == kText) {
    size_t n = std::min<size_t>(text.size(), 257);
    p.insert(p.end(), text.begin(), text.begin() + static_cast<ptrdiff_t>(n));
  } else if (kind == kHid) {
    p.push_back(pressed ? 1 : 0);
    p.push_back(static_cast<uint8_t>(usage >> 8U));
    p.push_back(static_cast<uint8_t>(usage & 0xFFU));
  }
  return p;
}

void OneLine(std::string& text) {
  std::ranges::replace_if(
      text, [](char c) { return static_cast<uint8_t>(c) < 0x20 || c == 0x7F; },
      ' ');
}

std::string ToHex(ByteView b) {
  static constexpr char kHex[] = "0123456789abcdef";
  std::string s;
  s.reserve(b.size() * 2);
  for (uint8_t c : b) {
    s += kHex[static_cast<unsigned>(c) >> 4U];
    s += kHex[static_cast<unsigned>(c) & 15U];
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

std::vector<uint32_t> H264SliceStarts(ByteView annex_b) {
  std::vector<uint32_t> starts;
  for (ByteView nal : NalUnits(annex_b)) {
    unsigned type = nal.empty() ? 0U : nal[0] & 0x1FU;
    if (type != 1 && type != 5) continue;  // a picture slice: IDR or not
    // first_mb_in_slice, Exp-Golomb, right after the one-byte header; four
    // bytes hold any value a picture this size has (no emulation bytes there:
    // those follow two zero bytes, 16 leading zeros).
    uint64_t bits = 0;
    size_t have = std::min<size_t>(nal.size() - 1, 4);
    for (size_t i = 0; i < 4; ++i) {
      bits = (bits << 8U) | (i < have ? nal[1 + i] : 0U);
    }
    unsigned zeros = 0;
    while (zeros < 16 && ((bits >> (31U - zeros)) & 1U) == 0) ++zeros;
    if (zeros == 16 || 2 * zeros + 1 > 8 * have) continue;
    auto code = static_cast<uint32_t>(bits >> (31U - 2 * zeros));
    starts.push_back(code - 1);
  }
  return starts;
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
