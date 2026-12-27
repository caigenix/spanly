// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol/protocol.hpp"

#include <algorithm>
#include <charconv>
#include <cstring>
#include <string>

namespace spanly
{

void PutU32(Bytes& out, uint32_t v)
{
  auto bytes = BigBytes(v);
  out.insert(out.end(), bytes.begin(), bytes.end());
}

void PutU32(uint8_t* out, uint32_t v)
{
  StoreBig(out, v);
}

uint32_t U32At(ByteView p, size_t i)
{
  return LoadBig<uint32_t>(p.data() + i);
}

Bytes Encode(Msg type, ByteView payload)
{
  // The header in one piece: with push_back after reserve(), GCC 15 at -O3
  // wrongly warns about freeing a non-heap pointer (-Wfree-nonheap-object).
  FixedBytes<kHeader> header;
  header.U8(kMarker).U8(type).U32(static_cast<uint32_t>(payload.size()));
  Bytes d;
  d.reserve(kHeader + payload.size());
  d.insert(d.end(), header.begin(), header.end());
  d.insert(d.end(), payload.begin(), payload.end());
  return d;
}

void EncodeTo(Buffer& out, Msg type, ByteView head, ByteView body)
{
  size_t size = head.size() + body.size();
  uint8_t* p = out.Extend(kHeader + size);
  p[0] = kMarker;
  p[1] = static_cast<uint8_t>(type);
  PutU32(p + kLengthAt, static_cast<uint32_t>(size));
  CopyJoined(head, body, 0, size, p + kHeader);
}

void CopyJoined(ByteView head, ByteView body, size_t off, size_t n,
                uint8_t* out)
{
  if (off < head.size())
  {
    size_t from_head = std::min(n, head.size() - off);
    std::memcpy(out, head.data() + off, from_head);
    out += from_head;
    n -= from_head;
    off = 0;
  }
  else
  {
    off -= head.size();
  }
  if (n > 0)
  {
    std::memcpy(out, body.data() + off, n);
  }
}

bool IsInput(Msg type)
{
  switch (type)
  {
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

namespace
{

/// Whole samples of 16-bit PCM, as much as one message carries.
bool WholePcm(size_t length, size_t channels)
{
  size_t frame = channels * sizeof(int16_t);
  return length >= frame && length <= kMaxPcm && length % frame == 0;
}

}  // namespace

bool Plausible(uint8_t type, size_t length)
{
  switch (static_cast<Msg>(type))
  {
    case Msg::kNop:
      return length == 0;
    case Msg::kTouch:
      return length == kTouchLength;
    case Msg::kZoom:
      return length == kZoomLength;
    case Msg::kHello:
      return length >= kHelloFixed && length <= kHelloFixed + kMaxHelloName;
    case Msg::kAck:
      return length == kAckLength;
    case Msg::kScroll:
      return length == kScrollLength;
    case Msg::kPen:
      return length == kPenLength;
    case Msg::kViewing:
      return length == 1;
    case Msg::kShareSize:
      return length == kShareSizeLength;
    case Msg::kShareConfig:
      return length >= 1 && length <= kMaxConfig;
    case Msg::kShareFrame:
      return length >= 2 && length <= kMaxPicture;
    case Msg::kShareStatus:
      return length == kShareStatusLength;
    case Msg::kShareAudio:
      return WholePcm(length, 2);
    case Msg::kMicAudio:
      return WholePcm(length, 1);
    case Msg::kStandby:
      return length == kIdSize;
    case Msg::kKeyframeRequest:
    case Msg::kUdpLost:
      return length == 0;
    case Msg::kSetMode:
      return length == 1;
    case Msg::kSetDisplayOptions:
      return length == kSetDisplayOptionsLength;
    case Msg::kKey:
      return length >= 2 && length <= 1 + kMaxText;
    case Msg::kMouse:
      return length == kMouseLength;
    case Msg::kWheel:
      return length == kWheelLength;
    case Msg::kTouches:
      return length > 1 && length <= 1 + kFingerLength * kMaxTouches &&
             (length - 1) % kFingerLength == 0;
    default:
      return false;
  }
}

bool PlausibleToViewer(uint8_t type, size_t length)
{
  switch (static_cast<Msg>(type))
  {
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
      // Without the codec, from an older host: H.264.
      return length == kSizeLength || length == kSizeLength - sizeof(uint32_t);
    case Msg::kConfig:
      return length >= 1 && length <= kMaxConfig;
    case Msg::kFrame:
      return length > kFrameHead && length <= kMaxPicture;
    case Msg::kFramePart:  // a part may be empty: the end of a picture
      return length >= kFramePartHead && length <= kMaxPicture;
    case Msg::kDisplay:
      return length == 1;
    case Msg::kAudio:  // one Opus packet
      return length >= 1 && length <= kMaxOpusPacket;
    case Msg::kPair:
      return length > kSecretSize && length <= kSecretSize + kMaxComputerName;
    case Msg::kUdpOffer:
      return length == kUdpOfferLength;
    case Msg::kIdentity:
      return length > kIdSize && length <= kIdSize + kMaxComputerName;
    case Msg::kMode:
      return length == kModeLength;
    case Msg::kDisplayOptions:
      return length == kDisplayOptionsLength;
    case Msg::kRemotePointer:
      return length == kRemotePointerLength;
    case Msg::kRemoteScroll:
      return length == kRemoteScrollLength;
    case Msg::kRemoteKey:
      return length >= 2 && length <= 1 + kMaxText;
    default:
      return false;
  }
}

void Reader::Push(ByteView data)
{
  if (start_ > 0 && start_ * 2 > buf_.size())
  {
    buf_.erase(buf_.begin(), buf_.begin() + static_cast<ptrdiff_t>(start_));
    start_ = 0;
  }
  buf_.insert(buf_.end(), data.begin(), data.end());
}

std::optional<Message> Reader::Next()
{
  while (buf_.size() - start_ >= kHeader)
  {
    ByteView b(buf_.data() + start_, buf_.size() - start_);
    size_t len = U32At(b, kLengthAt);
    if (b[0] != kMarker || !plausible_(b[1], len))
    {
      ++start_;
      ++skipped;
      continue;
    }
    if (b.size() < kHeader + len)
    {
      return std::nullopt;
    }
    start_ += kHeader + len;
    return Message{static_cast<Msg>(b[1]), b.subspan(kHeader, len)};
  }
  return std::nullopt;
}

namespace
{

constexpr int kHexBase = 16;

}  // namespace

Hello Hello::Parse(ByteView p)
{
  // No screen refreshes slower or faster: another number is nonsense.
  constexpr int kSlowest = 30;
  constexpr int kFastest = 480;
  Hello h;
  if (p.size() < kHelloFixed)
  {
    return h;
  }
  FieldReader in(p);
  auto next = [&in] { return static_cast<int>(in.U32()); };
  h.w = next();
  h.h = next();
  h.dpi = next();
  h.caps = in.U32();
  h.max_w = next();
  h.max_h = next();
  h.refresh = next();
  if (h.refresh < kSlowest || h.refresh > kFastest)
  {
    h.refresh = kUsualRefresh;
  }
  h.id = ToHex(in.Raw(kIdSize));
  ByteView name = in.Rest();
  h.name.assign(reinterpret_cast<const char*>(name.data()), name.size());
  OneLine(h.name);
  return h;
}

bool Hello::PlausibleScreen(ByteView p)
{
  if (p.size() < kHelloFixed)
  {
    return false;
  }
  FieldReader in(p);
  uint32_t width = in.U32();
  uint32_t height = in.U32();
  uint32_t dpi = in.U32();
  return std::max({width, height, dpi}) <= kMaxScreenSide;
}

FixedBytes<kHelloFixed + kMaxHelloName> Hello::Encode() const
{
  FixedBytes<kHelloFixed + kMaxHelloName> p;
  for (int v : {w, h, dpi})
  {
    p.U32(static_cast<uint32_t>(v));
  }
  p.U32(caps);
  for (int v : {max_w, max_h, refresh})
  {
    p.U32(static_cast<uint32_t>(v));
  }
  // The ID as bytes from its hex (zeros where it has none).
  for (size_t i = 0; i < kIdSize; ++i)
  {
    uint8_t byte = 0;
    if (id.size() >= 2 * i + 2)
    {
      const char* digits = id.data() + 2 * i;
      std::from_chars(digits, digits + 2, byte, kHexBase);
    }
    p.U8(byte);
  }
  size_t n = std::min(name.size(), kMaxHelloName);
  return p.Raw({reinterpret_cast<const uint8_t*>(name.data()), n});
}

std::optional<PenEvent> PenEvent::Parse(ByteView p)
{
  FieldReader in(p);
  auto action = in.Choice<Action>();
  if (!action)
  {
    return std::nullopt;
  }
  // Braces: the fields are read in this order.
  return PenEvent{*action,    in.U8(),    in.Input(), in.Input(),
                  in.Input(), in.Input(), in.Input()};
}

FixedBytes<kPenLength> PenEvent::Encode() const
{
  return FixedBytes<kPenLength>()
      .U8(action)
      .U8(buttons)
      .F32(x)
      .F32(y)
      .F32(pressure)
      .F32(tilt_x)
      .F32(tilt_y);
}

std::optional<MouseEvent> MouseEvent::Parse(ByteView p)
{
  FieldReader in(p);
  auto action = in.Choice<Action>();
  auto button = in.Choice<Button>();
  if (!action || !button)
  {
    return std::nullopt;
  }
  return MouseEvent{*action, *button, in.Input(), in.Input()};
}

FixedBytes<kMouseLength> MouseEvent::Encode() const
{
  return FixedBytes<kMouseLength>().U8(action).U8(button).F32(x).F32(y);
}

InplaceVector<Finger, kMaxTouches> ParseTouches(ByteView p)
{
  InplaceVector<Finger, kMaxTouches> out;
  FieldReader in(p);
  size_t count =
      std::min({size_t{in.U8()}, in.Left() / kFingerLength, kMaxTouches});
  for (size_t i = 0; i < count; ++i)
  {
    uint8_t id = in.U8();
    auto action = in.Choice<Finger::Action>();
    float x = in.Input();
    float y = in.Input();
    if (action)
    {
      out.push_back({id, *action, x, y});
    }
  }
  return out;
}

FixedBytes<1 + kFingerLength * kMaxTouches> EncodeTouches(
    std::span<const Finger> fingers)
{
  FixedBytes<1 + kFingerLength * kMaxTouches> p;
  fingers = fingers.first(std::min(fingers.size(), kMaxTouches));
  p.U8(static_cast<uint8_t>(fingers.size()));
  for (const Finger& f : fingers)
  {
    p.U8(f.id).U8(f.action).F32(f.x).F32(f.y);
  }
  return p;
}

std::optional<KeyEvent> KeyEvent::Parse(ByteView p)
{
  FieldReader in(p);
  auto kind = in.Choice<Kind>();
  if (!kind)
  {
    return std::nullopt;
  }
  KeyEvent k;
  k.kind = *kind;
  switch (k.kind)
  {
    case Kind::kText:
      k.text.assign(reinterpret_cast<const char*>(p.data() + 1), p.size() - 1);
      return k;
    case Kind::kHid:
      if (p.size() != kHidKeyLength)
      {
        return std::nullopt;
      }
      k.pressed = in.U8() != 0;
      k.usage = in.U16();
      return k;
    case Kind::kAndroidKey:
    case Kind::kGlobal:
      return k;  // for touch-screen hosts
  }
  return std::nullopt;
}

FixedBytes<kMaxInputLength> KeyEvent::Encode() const
{
  FixedBytes<kMaxInputLength> p;
  p.U8(kind);
  if (kind == Kind::kText)
  {
    size_t n = std::min(text.size(), kMaxText);
    p.Raw({reinterpret_cast<const uint8_t*>(text.data()), n});
  }
  else if (kind == Kind::kHid)
  {
    p.U8(pressed ? 1 : 0).U16(usage);
  }
  return p;
}

void OneLine(std::string& text)
{
  std::ranges::replace_if(
      text, [](char c) { return static_cast<uint8_t>(c) < ' ' || c == '\x7F'; },
      ' ');
}

std::string ToHex(ByteView b)
{
  constexpr std::string_view kHex = "0123456789abcdef";
  constexpr unsigned kLowHalf = 0x0F;
  std::string s;
  s.reserve(b.size() * 2);
  for (uint8_t c : b)
  {
    s += kHex[static_cast<unsigned>(c) >> 4U];
    s += kHex[static_cast<unsigned>(c) & kLowHalf];
  }
  return s;
}

std::optional<Bytes> FromHex(std::string_view s)
{
  if (s.size() % 2 != 0)
  {
    return std::nullopt;
  }
  Bytes out(s.size() / 2);
  const char* digits = s.data();
  for (uint8_t& byte : out)
  {
    auto [end, error] = std::from_chars(digits, digits + 2, byte, kHexBase);
    digits += 2;
    if (error != std::errc() || end != digits)
    {
      return std::nullopt;
    }
  }
  return out;
}

bool IsHexId(std::string_view s)
{
  return s.size() == 2 * kIdSize && std::ranges::all_of(s, [](char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
         });
}

// MARK: Annex-B

}  // namespace spanly
