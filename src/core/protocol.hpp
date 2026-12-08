// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_PROTOCOL_HPP_
#define SRC_CORE_PROTOCOL_HPP_
// The Spanly wire protocol (PROTOCOL.md). Every message, in both directions:
// [0x5A][type u8][length u32 BE][payload]. A reader only accepts a header whose
// marker matches and whose length is plausible for its type, so it can
// resynchronise after a reconnect (stale bytes can still be in the USB pipe).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace spanly {

using Bytes = std::vector<uint8_t>;
using ByteView = std::span<const uint8_t>;

enum class Msg : uint8_t {
  kNop = 0,  // heartbeat / padding, both directions
  // Host -> tablet
  kSize = 1,
  kConfig = 2,
  kFrame = 3,
  kDisplay = 4,
  kHelloRequest = 5,
  kAudio = 6,
  kPair = 7,
  kShareStart = 8,
  kShareStop = 9,
  kRemotePointer = 20,
  kRemoteScroll = 21,
  kRemoteKey = 22,
  kMicStart = 26,
  kMicStop = 27,
  kUdpOffer =
      29,  // token (16) + UDP port u16: send your video registration there
  kUdpReady = 30,  // video now comes over UDP
  kStreamStop =
      32,  // sharing stopped (paused): drop the picture until the next SIZE
  // This computer's ID (16) + name; only to tablets whose HELLO has caps bit 2.
  kIdentity = 33,
  // Mode u8 (0 extend, 1 mirror), choices u8 (bit 0 extend, bit 1 mirror),
  // flags u8 (bit 0: the host is a touch screen); caps bit 3 tablets only.
  kMode = 34,
  // Resolution u8 (0 auto, 1 sharpest, 2 lightest), text size u16 (percent,
  // 0 = the system's choice), choices u8 (bit 0 resolution, bit 1 text size);
  // caps bit 4 tablets only.
  kDisplayOptions = 38,
  // Tablet -> host
  kTouch = 10,
  kHello = 11,
  kAck = 12,
  kScroll = 13,
  kZoom = 14,
  kPen = 15,
  kShareSize = 16,
  kShareConfig = 17,
  kShareFrame = 18,
  kViewing = 19,
  kShareStatus = 23,
  kShareAudio = 24,
  kMicAudio = 25,
  kStandby = 28,
  kKeyframeRequest = 31,  // a frame was lost (video over UDP): send a keyframe
  kSetMode = 35,  // mode u8: the tablet's own choice of extend or mirror
  kKey = 36,  // as kRemoteKey, for hosts that are touch screens (ignored here)
  // Resolution u8 + text size u16, as in DISPLAY_OPTIONS: the tablet's choice.
  kSetDisplayOptions = 39,
};

constexpr uint8_t kMarker = 0x5A;
constexpr size_t kHeader = 6;
constexpr size_t kMaxRecord = 20u << 20;  // largest encrypted Wi-Fi record

void PutU32(Bytes& out, uint32_t v);
uint32_t U32At(ByteView p, size_t i);
float F32At(ByteView p, size_t i);

Bytes Encode(Msg type, ByteView payload = {});

/// Header sanity for messages the host receives.
bool Plausible(uint8_t type, size_t length);

struct Message {
  uint8_t type = 0;
  Bytes payload;
};

/// Collects bytes from a link and yields complete messages, skipping anything
/// that doesn't start a plausible one.
class Reader {
 public:
  void Push(ByteView data);
  std::optional<Message> Next();
  // Bytes skipped to get back in sync since the caller last reset it.
  size_t skipped = 0;

 private:
  Bytes buf_;
  size_t start_ = 0;
};

/// A tablet's HELLO: its screen, decoder, and (newer apps) a stable ID telling
/// tablets apart.
struct Hello {
  int w = 0, h = 0, dpi = 0;
  // Bit 0: hardware HEVC; 1: video over UDP; 2: understands IDENTITY;
  // 3: understands MODE (and can ask for one with SET_MODE); 4: understands
  // DISPLAY_OPTIONS (and can choose with SET_DISPLAY_OPTIONS).
  uint32_t caps = 0;
  // Largest size its hardware decoder handles at 60 fps (0 = unknown)
  int max_w = 0, max_h = 0;
  std::string id;    // hex of the tablet's 16-byte ID ("" for older apps)
  std::string name;  // the tablet's name, when it fits after the ID

  // `p` has at least 12 bytes (Plausible() checked it).
  static Hello Parse(ByteView p);
};

/// Lowercase hex, two digits a byte (IDs).
std::string ToHex(ByteView b);

/// Splits an Annex-B stream into NAL units (without start codes).
std::vector<ByteView> NalUnits(ByteView s);

/// An H.264 or HEVC access unit with its parameter sets (SPS, PPS, and HEVC's
/// VPS) moved out, for encoders that put them inline: CONFIG carries them,
/// FRAME only the picture. Both stay Annex-B.
struct SplitAccessUnit {
  Bytes picture;
  std::optional<Bytes> config;  // on keyframes
};
SplitAccessUnit SplitParameterSets(ByteView annex_b, bool hevc = false);

}  // namespace spanly

#endif  // SRC_CORE_PROTOCOL_HPP_
