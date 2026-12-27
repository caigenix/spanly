// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_PROTOCOL_HPP_
#define CORE_PROTOCOL_PROTOCOL_HPP_
// The Spanly wire protocol (PROTOCOL.md). Every message, in both directions:
// [0x5A][type u8][length u32 BE][payload]. A reader only accepts a header whose
// marker matches and whose length is plausible for its type, so it can
// resynchronise after a reconnect (stale bytes can still be in the USB pipe).

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/buffer.hpp"
#include "core/inplace_vector.hpp"
#include "core/protocol/choices.hpp"
#include "core/protocol/payload.hpp"

namespace spanly
{

using Bytes = std::vector<uint8_t>;
using ByteView = std::span<const uint8_t>;

enum class Msg : uint8_t
{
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
/// The header: the marker, the type and, from kLengthAt, the payload's length.
constexpr size_t kLengthAt = 2;
constexpr size_t kHeader = kLengthAt + sizeof(uint32_t);
constexpr size_t kMegabyte = size_t{1024} * 1024;
constexpr size_t kMaxRecord = 20 * kMegabyte;  // largest encrypted Wi-Fi record

void PutU32(Bytes& out, uint32_t v);
/// Big-endian, into out[0, 4).
void PutU32(uint8_t* out, uint32_t v);
uint32_t U32At(ByteView p, size_t i);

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
bool IsInput(Msg type);
/// Header sanity for messages the host receives: `type` as it came, which may
/// be no Msg at all.
bool Plausible(uint8_t type, size_t length);
/// Header sanity for messages a viewer receives (a computer viewing another).
bool PlausibleToViewer(uint8_t type, size_t length);

/// A device's or a computer's ID: random bytes, made once and kept.
constexpr size_t kIdSize = 16;
/// A device's own Wi-Fi secret, handed over in PAIR.
constexpr size_t kSecretSize = 32;

/// Lengths of the messages whose layout is fixed, as both sides write them.
constexpr size_t kPointLength = 2 * sizeof(float);  // x, y
constexpr size_t kTouchLength = 1 + kPointLength;
constexpr size_t kZoomLength = 1 + kPointLength;
constexpr size_t kScrollLength = 3 + 2 * kPointLength;
constexpr size_t kPenLength = 2 + 5 * sizeof(float);
constexpr size_t kMouseLength = 2 + kPointLength;
constexpr size_t kWheelLength = 2 * kPointLength;
constexpr size_t kFingerLength = 2 + kPointLength;  // each one in TOUCHES
constexpr size_t kAckLength = sizeof(uint32_t);
constexpr size_t kShareSizeLength = 3 * sizeof(uint32_t);
constexpr size_t kShareStatusLength = 2;
constexpr size_t kSetDisplayOptionsLength = 2 + sizeof(uint16_t);
constexpr size_t kHidKeyLength = 2 + sizeof(uint16_t);  // KEY of kind 3
constexpr size_t kSizeLength = 3 * sizeof(uint32_t);
constexpr size_t kModeLength = 3;
constexpr size_t kDisplayOptionsLength = 3 + sizeof(uint16_t);
constexpr size_t kRemotePointerLength = 1 + kPointLength;
constexpr size_t kRemoteScrollLength = 2 * kPointLength;
constexpr size_t kUdpTokenSize = 16;
constexpr size_t kUdpOfferLength = kUdpTokenSize + sizeof(uint16_t);
/// FRAME before its picture (flags, frame ID), and FRAME_PART (and the part).
constexpr size_t kFrameHead = 1 + sizeof(uint32_t);
constexpr size_t kFramePartHead = kFrameHead + 1;

/// HELLO before the device's name, and the longest name in it.
constexpr size_t kHelloFixed = 7 * sizeof(uint32_t) + kIdSize;
constexpr size_t kMaxHelloName = 24;
constexpr size_t kMaxTouches = 10;
/// The longest computer name in IDENTITY and PAIR.
constexpr size_t kMaxComputerName = 256;
constexpr size_t kMaxText = 257;                  // KEY: UTF-8 to type
constexpr size_t kMaxInputLength = 1 + kMaxText;  // of any input message
constexpr size_t kMaxConfig = 4096;               // parameter sets
constexpr size_t kMaxPicture = 16 * kMegabyte;
constexpr size_t kMaxOpusPacket = 1275;  // for one frame of sound
constexpr size_t kMaxPcm = 65536;

/// HELLO's capabilities.
constexpr uint32_t kCanHevc = 1U << 0U;  // hardware HEVC
constexpr uint32_t kCanUdp = 1U << 1U;   // video over UDP
constexpr uint32_t kCanIdentity = 1U << 2U;
constexpr uint32_t kCanMode = 1U << 3U;            // and SET_MODE
constexpr uint32_t kCanDisplayOptions = 1U << 4U;  // and SET_DISPLAY_OPTIONS

/// FRAME's and FRAME_PART's flags.
constexpr uint8_t kKeyframeFlag = 1U << 0U;
constexpr uint8_t kLastPartFlag = 1U << 1U;

/// One message received. Its payload lies in the reader's memory, until that
/// reader's next Push: whoever keeps it for longer copies it.
struct Message
{
  Msg type = Msg::kNop;
  ByteView payload;
};

/// Collects bytes from a link and yields complete messages, skipping anything
/// that doesn't start a plausible one: Plausible for what a host receives,
/// PlausibleToViewer for a computer showing another's screen. Once its buffer
/// has held the largest burst, reading allocates nothing.
class Reader
{
 public:
  using Check = bool (*)(uint8_t type, size_t length);
  explicit Reader(Check plausible = Plausible) : plausible_(plausible) {}
  void Push(ByteView data);
  std::optional<Message> Next();
  // Bytes skipped to get back in sync since the caller last reset it.
  size_t skipped = 0;

 private:
  Check plausible_;
  Bytes buf_;
  size_t start_ = 0;
};

/// A device's HELLO: its screen, decoder, and (newer apps) a stable ID telling
/// devices apart.
struct Hello
{
  /// What an unknown refresh rate counts as, Hz.
  static constexpr int kUsualRefresh = 60;

  int w = 0;
  int h = 0;
  int dpi = 0;
  uint32_t caps = 0;  // kCanHevc and so on
  // Largest size its hardware decoder handles at 60 fps (0 = unknown)
  int max_w = 0;
  int max_h = 0;
  int refresh = kUsualRefresh;  // its screen's highest refresh rate, Hz
  std::string id;  // hex of the device's 16-byte ID ("" for older apps)
  // The device's name, when it fits after the ID, on one line (OneLine).
  std::string name;

  // `p` has at least kHelloFixed bytes (Plausible() checked it).
  static Hello Parse(ByteView p);
  /// Whether the HELLO payload `p` names a screen a device can have: width,
  /// height and DPI within kMaxScreenSide. A link passes on no other.
  static bool PlausibleScreen(ByteView p);
  /// The HELLO payload a viewer sends.
  FixedBytes<kHelloFixed + kMaxHelloName> Encode() const;
};

// MARK: Input from the device (PROTOCOL.md, "Input")

/// PEN: a stylus. Tilt in degrees (W3C Pointer Events: x positive leaning
/// right, y positive leaning down).
struct PenEvent
{
  enum class Action : uint8_t
  {
    kHover = 0,
    kDown = 1,
    kMove = 2,
    kUp = 3,
    kOut = 4
  };
  // buttons
  static constexpr uint8_t kBarrel = 1;
  static constexpr uint8_t kEraser = 2;
  Action action = Action::kHover;
  uint8_t buttons = 0;
  float x = 0;
  float y = 0;
  float pressure = 0;
  float tilt_x = 0;
  float tilt_y = 0;

  /// `p` has kPenLength bytes (Plausible() checked it). None if its action
  /// isn't one of them.
  static std::optional<PenEvent> Parse(ByteView p);
  FixedBytes<kPenLength> Encode() const;
};
constexpr bool Known(PenEvent::Action a)
{
  switch (a)
  {
    case PenEvent::Action::kHover:
    case PenEvent::Action::kDown:
    case PenEvent::Action::kMove:
    case PenEvent::Action::kUp:
    case PenEvent::Action::kOut:
      return true;
  }
  return false;
}

/// MOUSE: a mouse or touchpad on the device (or the viewing computer's own).
struct MouseEvent
{
  enum class Action : uint8_t
  {
    kMove = 0,
    kDown = 1,
    kUp = 2
  };
  enum class Button : uint8_t
  {
    kLeft = 0,
    kRight = 1,
    kMiddle = 2,
    kBack = 3,
    kForward = 4
  };
  Action action = Action::kMove;
  Button button = Button::kLeft;
  float x = 0;
  float y = 0;

  /// `p` has kMouseLength bytes (Plausible() checked it). None if its action or
  /// button isn't one of them.
  static std::optional<MouseEvent> Parse(ByteView p);
  FixedBytes<kMouseLength> Encode() const;
};
constexpr bool Known(MouseEvent::Action a)
{
  switch (a)
  {
    case MouseEvent::Action::kMove:
    case MouseEvent::Action::kDown:
    case MouseEvent::Action::kUp:
      return true;
  }
  return false;
}
constexpr bool Known(MouseEvent::Button b)
{
  switch (b)
  {
    case MouseEvent::Button::kLeft:
    case MouseEvent::Button::kRight:
    case MouseEvent::Button::kMiddle:
    case MouseEvent::Button::kBack:
    case MouseEvent::Button::kForward:
      return true;
  }
  return false;
}
/// In their order.
inline constexpr std::array kEveryMouseButton = {
    MouseEvent::Button::kLeft, MouseEvent::Button::kRight,
    MouseEvent::Button::kMiddle, MouseEvent::Button::kBack,
    MouseEvent::Button::kForward};
/// Its bit in a set of buttons (those held down).
constexpr unsigned ButtonBit(MouseEvent::Button b)
{
  return 1U << std::to_underlying(b);
}

/// One finger of TOUCHES.
struct Finger
{
  enum class Action : uint8_t
  {
    kDown = 0,
    kMove = 1,
    kUp = 2,
    kCancel = 3
  };
  uint8_t id = 0;
  Action action = Action::kDown;
  float x = 0;
  float y = 0;
};
constexpr bool Known(Finger::Action a)
{
  switch (a)
  {
    case Finger::Action::kDown:
    case Finger::Action::kMove:
    case Finger::Action::kUp:
    case Finger::Action::kCancel:
      return true;
  }
  return false;
}
/// `p` is 1 + kFingerLength * count bytes (Plausible() checked it). A finger
/// whose action isn't one of them is left out.
InplaceVector<Finger, kMaxTouches> ParseTouches(ByteView p);
FixedBytes<1 + kFingerLength * kMaxTouches> EncodeTouches(
    std::span<const Finger> fingers);

/// KEY: text to type (kind 0), or a keyboard key (kind 3) as its HID usage.
/// Kinds 1 and 2 are for hosts that are touch screens.
struct KeyEvent
{
  enum class Kind : uint8_t
  {
    kText = 0,
    kAndroidKey = 1,
    kGlobal = 2,
    kHid = 3
  };
  Kind kind = Kind::kText;
  bool pressed = false;
  uint16_t usage = 0;
  std::string text;

  /// None if it is malformed (e.g. a kind-3 event of the wrong length), or of
  /// no kind there is.
  static std::optional<KeyEvent> Parse(ByteView p);
  FixedBytes<kMaxInputLength> Encode() const;
};
constexpr bool Known(KeyEvent::Kind k)
{
  switch (k)
  {
    case KeyEvent::Kind::kText:
    case KeyEvent::Kind::kAndroidKey:
    case KeyEvent::Kind::kGlobal:
    case KeyEvent::Kind::kHid:
      return true;
  }
  return false;
}

/// Control characters in a name another device sent (line breaks, tabs,
/// escapes) as spaces: such names go in the log, the menu and the questions
/// Spanly asks, each on one line.
void OneLine(std::string& text);

/// Lowercase hex, two digits a byte (IDs).
std::string ToHex(ByteView b);
/// The bytes of a hex text, none if it isn't one.
std::optional<Bytes> FromHex(std::string_view s);
/// Whether `s` is an ID as ToHex writes it.
bool IsHexId(std::string_view s);

}  // namespace spanly

#endif  // CORE_PROTOCOL_PROTOCOL_HPP_
