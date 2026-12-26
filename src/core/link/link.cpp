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
  ByteView p = m.payload;
  FieldReader in(p);  // its fields in order (Plausible checked the length)
  switch (static_cast<Msg>(m.type)) {
    case Msg::kTouch: {
      uint8_t action = in.U8();
      float x = in.Input(), y = in.Input();
      if (on_touch) on_touch(action, x, y);
      break;
    }
    case Msg::kScroll: {
      uint8_t gesture = in.U8(), phase = in.U8();
      bool last = in.U8() != 0;
      float x = in.Input(), y = in.Input(), dx = in.Input(), dy = in.Input();
      if (on_scroll) on_scroll(gesture, phase, last, x, y, dx, dy);
      break;
    }
    case Msg::kZoom: {
      auto direction = static_cast<int8_t>(in.U8());
      float x = in.Input(), y = in.Input();
      if (on_zoom) on_zoom(direction, x, y);
      break;
    }
    case Msg::kPen:
      if (on_pen) on_pen(PenEvent::Parse(p));
      break;
    case Msg::kMouse:
      if (on_mouse) on_mouse(MouseEvent::Parse(p));
      break;
    case Msg::kWheel: {
      float x = in.Input(), y = in.Input(), dx = in.Input(), dy = in.Input();
      if (on_wheel) on_wheel(x, y, dx, dy);
      break;
    }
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
      uint32_t w = in.U32(), h = in.U32();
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
      if (on_share_frame) on_share_frame(p.subspan(1));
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
      if (on_ack) on_ack(in.U32());
      break;
    case Msg::kSetMode:
      if (on_set_mode) on_set_mode(p[0]);
      break;
    case Msg::kSetDisplayOptions: {
      uint8_t resolution = in.U8();
      uint16_t text_size = in.U16();
      uint8_t fps = in.U8();
      if (on_set_display_options)
        on_set_display_options(resolution, text_size, fps);
      break;
    }
    case Msg::kHello:
      // Its size shapes a display of its own: none for a size no screen has.
      if (on_hello && Hello::PlausibleScreen(p)) on_hello(Hello::Parse(p));
      break;
    default:  // NOP, STANDBY (handled by the Wi-Fi link)
      break;
  }
}

}  // namespace spanly
