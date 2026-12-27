// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/link.hpp"

#include <memory>

#include "core/log.hpp"

namespace spanly
{

const char* Link::KindName(Kind k)
{
  switch (k)
  {
    case Kind::kUsb:
      return "USB";
    case Kind::kWifi:
      return "Wi-Fi";
    default:
      return "none";
  }
}

std::shared_ptr<DeviceSession> Link::Session() const
{
  std::scoped_lock l(session_lock_);
  return session_.lock();
}

void Link::SetSession(const std::shared_ptr<DeviceSession>& s)
{
  std::scoped_lock l(session_lock_);
  session_ = s;
}

void Link::Drain(Reader& reader)
{
  while (auto m = reader.Next())
  {
    HandleMessage(*m);
  }
  if (reader.skipped > 0)
  {
    Log("resynchronised the stream (skipped {} bytes)", reader.skipped);
    reader.skipped = 0;
  }
}

void Link::HandleMessage(const Message& m)
{
  ByteView p = m.payload;
  FieldReader in(p);  // its fields in order (Plausible checked the length)
  switch (m.type)
  {
    case Msg::kTouch:
    {
      auto action = in.Choice<TouchAction>();
      float x = in.Input();
      float y = in.Input();
      if (on_touch && action)
      {
        on_touch(*action, x, y);
      }
      break;
    }
    case Msg::kScroll:
    {
      auto gesture = in.Choice<ScrollKind>();
      auto phase = in.Choice<ScrollPhase>();
      bool last = in.U8() != 0;
      float x = in.Input();
      float y = in.Input();
      float dx = in.Input();
      float dy = in.Input();
      if (on_scroll && gesture && phase)
      {
        on_scroll(*gesture, *phase, last, x, y, dx, dy);
      }
      break;
    }
    case Msg::kZoom:
    {
      auto step = in.Choice<ZoomStep>();
      float x = in.Input();
      float y = in.Input();
      if (on_zoom && step)
      {
        on_zoom(*step, x, y);
      }
      break;
    }
    case Msg::kPen:
    {
      auto e = PenEvent::Parse(p);
      if (on_pen && e)
      {
        on_pen(*e);
      }
      break;
    }
    case Msg::kMouse:
    {
      auto e = MouseEvent::Parse(p);
      if (on_mouse && e)
      {
        on_mouse(*e);
      }
      break;
    }
    case Msg::kWheel:
    {
      float x = in.Input();
      float y = in.Input();
      float dx = in.Input();
      float dy = in.Input();
      if (on_wheel)
      {
        on_wheel(x, y, dx, dy);
      }
      break;
    }
    case Msg::kKey:
    {
      auto k = KeyEvent::Parse(p);
      if (k && on_key)
      {
        on_key(*k);
      }
      break;
    }
    case Msg::kTouches:
      if (on_touches)
      {
        on_touches(ParseTouches(p));
      }
      break;
    case Msg::kViewing:
      if (on_viewing)
      {
        on_viewing(p[0] != 0);
      }
      break;
    case Msg::kShareSize:
    {
      uint32_t w = in.U32();
      uint32_t h = in.U32();
      // A window of that shape: none for a size no screen has.
      if (on_share_size && w > 0 && h > 0 && w <= kMaxScreenSide &&
          h <= kMaxScreenSide)
      {
        on_share_size(static_cast<int>(w), static_cast<int>(h));
      }
      break;
    }
    case Msg::kShareConfig:
      if (on_share_config)
      {
        on_share_config(p);
      }
      break;
    case Msg::kShareFrame:
      if (on_share_frame)
      {
        on_share_frame(p.subspan(1));
      }
      break;
    case Msg::kShareAudio:
      if (on_share_audio)
      {
        on_share_audio(p);
      }
      break;
    case Msg::kMicAudio:
      if (on_mic_audio)
      {
        on_mic_audio(p);
      }
      break;
    case Msg::kShareStatus:
    {
      auto state = in.Choice<ShareState>();
      bool control = in.U8() != 0;
      if (on_share_status && state)
      {
        on_share_status(*state, control);
      }
      break;
    }
    case Msg::kKeyframeRequest:
      if (on_keyframe_request)
      {
        on_keyframe_request();
      }
      break;
    case Msg::kAck:
      if (on_ack)
      {
        on_ack(in.U32());
      }
      break;
    case Msg::kSetMode:
    {
      auto mode = in.Choice<Mode>();
      if (on_set_mode && mode)
      {
        on_set_mode(*mode);
      }
      break;
    }
    case Msg::kSetDisplayOptions:
    {
      auto resolution = in.Choice<Quality>();
      uint16_t text_size = in.U16();
      uint8_t fps = in.U8();
      if (on_set_display_options && resolution)
      {
        on_set_display_options(*resolution, text_size, fps);
      }
      break;
    }
    case Msg::kHello:
      // Its size shapes a display of its own: none for a size no screen has.
      if (on_hello && Hello::PlausibleScreen(p))
      {
        on_hello(Hello::Parse(p));
      }
      break;
    default:  // NOP, STANDBY (handled by the Wi-Fi link)
      break;
  }
}

}  // namespace spanly
