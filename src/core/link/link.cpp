// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/link.hpp"

#include <memory>

#include "core/log.hpp"

namespace spanly {

std::shared_ptr<Link> Link::None() {
  static auto n = std::make_shared<Link>();
  return n;
}

const char* Link::KindName(Kind k) {
  switch (k) {
    case Kind::kUsb:
      return "USB";
    case Kind::kWifi:
      return "Wi-Fi";
    default:
      return "none";
  }
}

std::shared_ptr<DeviceSession> Link::Session() const {
  std::scoped_lock l(session_lock_);
  return session_.lock();
}

void Link::SetSession(const std::shared_ptr<DeviceSession>& s) {
  std::scoped_lock l(session_lock_);
  session_ = s;
}

void Link::Drain(Reader& reader) {
  while (auto m = reader.Next()) HandleMessage(*m);
  if (reader.skipped > 0) {
    Log("resynchronised the stream (skipped {} bytes)", reader.skipped);
    reader.skipped = 0;
  }
}

void Link::HandleMessage(const Message& m) {
  const Bytes& p = m.payload;
  switch (static_cast<Msg>(m.type)) {
    case Msg::kTouch:
      if (on_touch) on_touch(p[0], InputF32At(p, 1), InputF32At(p, 5));
      break;
    case Msg::kScroll:
      if (on_scroll) {
        on_scroll(p[0], p[1], p[2] != 0, InputF32At(p, 3), InputF32At(p, 7),
                  InputF32At(p, 11), InputF32At(p, 15));
      }
      break;
    case Msg::kZoom:
      if (on_zoom)
        on_zoom(static_cast<int8_t>(p[0]), InputF32At(p, 1), InputF32At(p, 5));
      break;
    case Msg::kPen:
      if (on_pen) on_pen(PenEvent::Parse(p));
      break;
    case Msg::kMouse:
      if (on_mouse) on_mouse(MouseEvent::Parse(p));
      break;
    case Msg::kWheel:
      if (on_wheel) {
        on_wheel(InputF32At(p, 0), InputF32At(p, 4), InputF32At(p, 8),
                 InputF32At(p, 12));
      }
      break;
    case Msg::kKey: {
      auto k = KeyEvent::Parse(p);
      if (k && on_key) on_key(*k);
      break;
    }
    case Msg::kTouches:
      if (on_touches) on_touches(ParseTouches(p));
      break;
    case Msg::kViewing:
      if (on_viewing) on_viewing(p[0] != 0);
      break;
    case Msg::kShareSize: {
      uint32_t w = U32At(p, 0), h = U32At(p, 4);
      // A window of that shape: none for a size no screen has.
      if (on_share_size && w > 0 && h > 0 && w <= kMaxScreenSide &&
          h <= kMaxScreenSide) {
        on_share_size(static_cast<int>(w), static_cast<int>(h));
      }
      break;
    }
    case Msg::kShareConfig:
      if (on_share_config) on_share_config(p);
      break;
    case Msg::kShareFrame:
      if (on_share_frame) on_share_frame(Bytes(p.begin() + 1, p.end()));
      break;
    case Msg::kShareAudio:
      if (on_share_audio) on_share_audio(p);
      break;
    case Msg::kMicAudio:
      if (on_mic_audio) on_mic_audio(p);
      break;
    case Msg::kShareStatus:
      if (on_share_status) on_share_status(p[0], p[1] != 0);
      break;
    case Msg::kKeyframeRequest:
      if (on_keyframe_request) on_keyframe_request();
      break;
    case Msg::kAck:
      if (on_ack) on_ack(U32At(p, 0));
      break;
    case Msg::kSetMode:
      if (on_set_mode) on_set_mode(p[0]);
      break;
    case Msg::kSetDisplayOptions:
      if (on_set_display_options)
        on_set_display_options(p[0], (p[1] << 8) | p[2], p[3]);
      break;
    case Msg::kHello:
      // Its size shapes a display of its own: none for a size no screen has.
      if (on_hello && Hello::PlausibleScreen(p)) on_hello(Hello::Parse(p));
      break;
    default:  // NOP, STANDBY (handled by the Wi-Fi link)
      break;
  }
}

}  // namespace spanly
