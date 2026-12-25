// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_PROTOCOL_HPP_
#define CORE_PROTOCOL_PROTOCOL_HPP_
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

#include "core/buffer.hpp"

namespace spanly {

using Bytes = std::vector<uint8_t>;
using ByteView = std::span<const uint8_t>;

enum class Msg : uint8_t {
  kNop = 0,  // heartbeat / padding, both directions
  // Host -> device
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
  // Token (16) + UDP port u16: send your video registration there.
  kUdpOffer = 29,
  kUdpReady = 30,  // video and sound now come over UDP
  kStreamStop =
      32,  // sharing stopped (paused): drop the picture until the next SIZE
  // This computer's ID (16) + name; only to devices whose HELLO has caps bit 2.
  kIdentity = 33,
  // Mode u8 (0 extend, 1 mirror), choices u8 (bit 0 extend, bit 1 mirror),
  // flags u8 (bit 0: the host is a touch screen); caps bit 3 devices only.
  kMode = 34,
  // Resolution u8 (0 auto, 1 sharpest, 2 lightest), text size u16 (percent,
  // 0 = the system's choice), frame rate u8 (0 automatic), choices u8 (bit 0
  // resolution, bit 1 text size, bit 2 frame rate); caps bit 4 devices only.
  kDisplayOptions = 38,
  kDenied = 37,  // the host's user didn't allow this device: link closes
  // Device -> host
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
  kSetMode = 35,  // mode u8: the device's own choice of extend or mirror
  // Kind u8 + data: 0 UTF-8 text; 1 Android key code u16 and 2 global action
  // (touch-screen hosts); 3 key: pressed u8 + USB HID usage u16 (computers).
  kKey = 36,
  // Resolution u8 + text size u16 + frame rate u8, as in DISPLAY_OPTIONS: the
  // device's choice.
  kSetDisplayOptions = 39,
  // A mouse on the device: action u8 (0 move, 1 down, 2 up), button u8 (0 left,
  // 1 right, 2 middle, 3 back, 4 forward), x f32, y f32.
  kMouse = 40,
  kWheel = 41,  // x, y, dx, dy (f32; deltas in wheel notches)
  // Every finger as it is (MODE flag bit 1): count u8, then per finger id u8,
  // action u8 (0 down, 1 move, 2 up, 3 cancel), x f32, y f32.
  kTouches = 42,
  // Wi-Fi: nothing has come over UDP for 1.5 s; send the video and sound over
  // TCP until the device hears the host's UDP pings again.
  kUdpLost = 43,
  // Host -> device: part of a frame, sent as soon as the encoder has it (where
  // it gives a frame in slices): flags u8 (bit 0 keyframe, bit 1 the frame's
  // last part), frame id u32, part u8 (from 0), then whole NAL units.
  kFramePart = 44,
};

constexpr uint8_t kMarker = 0x5A;
constexpr size_t kHeader = 6;
constexpr size_t kMaxRecord = 20u << 20;  // largest encrypted Wi-Fi record

void PutU32(Bytes& out, uint32_t v);
/// Big-endian, into out[0, 4).
void PutU32(uint8_t* out, uint32_t v);
uint32_t U32At(ByteView p, size_t i);
float F32At(ByteView p, size_t i);

/// Largest magnitude of a float in a device's input. Positions are fractions
/// of its screen, deltas a few screens or wheel notches, tilt in degrees:
/// anything past this is a broken or hostile device.
constexpr float kMaxInputValue = 1000;
/// F32At for a device's input (TOUCH, SCROLL, ZOOM, PEN, MOUSE, WHEEL,
/// TOUCHES): NaN as 0 and the rest within ±kMaxInputValue, so that each system
/// can turn it into pixels and wheel steps without overflowing an integer.
float InputF32At(ByteView p, size_t i);

/// Largest width, height or DPI a device's screen can have (HELLO and
/// SHARE_SIZE). Anything past it is a broken or hostile device: those sizes
/// become ints, a display's pixels and a window's size.
constexpr uint32_t kMaxScreenSide = 16384;

Bytes Encode(Msg type, ByteView payload = {});
/// Appends one message to `out`, its payload `head` followed by `body`: a
/// header goes in front of a frame without first copying the two together.
void EncodeTo(Buffer& out, Msg type, ByteView head = {}, ByteView body = {});
/// Bytes [off, off + n) of `head` followed by `body`, copied to `out`.
void CopyJoined(ByteView head, ByteView body, size_t off, size_t n,
                uint8_t* out);

/// The device's input (touch, pen, mouse, keys): over Wi-Fi it also comes in
/// UDP datagrams, and the host takes each from whichever path brings it first.
bool IsInput(uint8_t type);
/// Header sanity for messages the host receives.
bool Plausible(uint8_t type, size_t length);
/// Header sanity for messages a viewer receives (a computer viewing another).
bool PlausibleToViewer(uint8_t type, size_t length);

/// Sizes of the messages whose layout is fixed, as both sides write them.
constexpr size_t kPenSize = 22;
constexpr size_t kHelloFixed = 44;  // HELLO before the device's name
constexpr size_t kMaxTouches = 10;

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

/// A device's HELLO: its screen, decoder, and (newer apps) a stable ID telling
/// devices apart.
struct Hello {
  int w = 0, h = 0, dpi = 0;
  // Bit 0: hardware HEVC; 1: video over UDP; 2: understands IDENTITY;
  // 3: understands MODE (and can ask for one with SET_MODE); 4: understands
  // DISPLAY_OPTIONS (and can choose with SET_DISPLAY_OPTIONS).
  uint32_t caps = 0;
  // Largest size its hardware decoder handles at 60 fps (0 = unknown)
  int max_w = 0, max_h = 0;
  int refresh = 60;  // its screen's highest refresh rate, Hz
  std::string id;    // hex of the device's 16-byte ID ("" for older apps)
  // The device's name, when it fits after the ID, on one line (OneLine).
  std::string name;

  // `p` has at least kHelloFixed bytes (Plausible() checked it).
  static Hello Parse(ByteView p);
  /// Whether the HELLO payload `p` names a screen a device can have: width,
  /// height and DPI within kMaxScreenSide. A link passes on no other.
  static bool PlausibleScreen(ByteView p);
  /// The HELLO payload a viewer sends.
  Bytes Encode() const;
};

// MARK: Input from the device (PROTOCOL.md, "Input")

/// PEN: a stylus. Tilt in degrees (W3C Pointer Events: x positive leaning
/// right, y positive leaning down).
struct PenEvent {
  // A wire value, kept in a uint8_t field; the struct scopes the names.
  // NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
  enum Action : uint8_t { kHover, kDown, kMove, kUp, kOut };
  static constexpr uint8_t kBarrel = 1, kEraser = 2;  // buttons
  uint8_t action = kHover;
  uint8_t buttons = 0;
  float x = 0, y = 0, pressure = 0, tilt_x = 0, tilt_y = 0;

  // `p` has kPenSize bytes (Plausible() checked it).
  static PenEvent Parse(ByteView p);
  Bytes Encode() const;
};

/// MOUSE: a mouse or touchpad on the device (or the viewing computer's own).
struct MouseEvent {
  // A wire value, kept in a uint8_t field; the struct scopes the names.
  // NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
  enum Action : uint8_t { kMove, kDown, kUp };
  // A wire value, kept in a uint8_t field; the struct scopes the names.
  // NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
  enum Button : uint8_t { kLeft, kRight, kMiddle, kBack, kForward };
  uint8_t action = kMove;
  uint8_t button = kLeft;
  float x = 0, y = 0;

  static MouseEvent Parse(ByteView p);  // 10 bytes
  Bytes Encode() const;
};

/// One finger of TOUCHES.
struct Finger {
  // A wire value, kept in a uint8_t field; the struct scopes the names.
  // NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
  enum Action : uint8_t { kDown, kMove, kUp, kCancel };
  uint8_t id = 0;
  uint8_t action = kDown;
  float x = 0, y = 0;
};
/// `p` is 1 + 10 * count bytes (Plausible() checked it).
std::vector<Finger> ParseTouches(ByteView p);
Bytes EncodeTouches(const std::vector<Finger>& fingers);

/// KEY: text to type (kind 0), or a keyboard key (kind 3) as its HID usage.
/// Kinds 1 and 2 are for hosts that are touch screens.
struct KeyEvent {
  // A wire value, kept in a uint8_t field; the struct scopes the names.
  // NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
  enum Kind : uint8_t { kText = 0, kAndroidKey = 1, kGlobal = 2, kHid = 3 };
  uint8_t kind = kText;
  bool pressed = false;
  uint16_t usage = 0;
  std::string text;

  /// None if it is malformed (e.g. a kind-3 event of the wrong length).
  static std::optional<KeyEvent> Parse(ByteView p);
  Bytes Encode() const;
};

/// Control characters in a name another device sent (line breaks, tabs,
/// escapes) as spaces: such names go in the log, the menu and the questions
/// Spanly asks, each on one line.
void OneLine(std::string& text);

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

/// H.264: the first macroblock (first_mb_in_slice) of each picture slice in an
/// Annex-B stream. Where an encoder hands a picture over slice by slice, it
/// shows which part of the picture they are.
std::vector<uint32_t> H264SliceStarts(ByteView annex_b);

}  // namespace spanly

#endif  // CORE_PROTOCOL_PROTOCOL_HPP_
