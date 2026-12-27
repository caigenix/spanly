// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Input on Windows, positioned on the streamed monitor: touch gestures as
// mouse input (SendInput), or every finger as a real touch (Touch Input:
// Windows Touch); the pen as a real pen with pressure and tilt; the device's
// own mouse and keyboard as a mouse and keyboard (input.cpp).
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <span>
#include <string>

#include "core/inplace_vector.hpp"
#include "platform/platform.hpp"
#include "platform/windows/input.hpp"
#include "platform/windows/win_desktop.hpp"

namespace spanly::platform
{

namespace
{

// Wheel units per pixel of finger movement (WHEEL_DELTA = one notch)
constexpr float kWheelPerPixel = 2.0F;
// SendInput's absolute coordinates across the whole virtual desktop.
constexpr double kFarEdge = 65535;

// What one gesture or button takes at most.
constexpr size_t kMaxInputs = 8;
using Inputs = InplaceVector<INPUT, kMaxInputs>;

class WinPointer : public Pointer
{
 public:
  void Touch(TouchAction action, float x, float y) override
  {
    last_touch_ = Clock::now();
    Inputs in;
    in.push_back(MoveTo(x, y));
    switch (action)
    {
      case TouchAction::kDown:
        down_ = true;
        in.push_back(Mouse(MOUSEEVENTF_LEFTDOWN));
        break;
      case TouchAction::kMove:
        break;
      case TouchAction::kUp:
        if (down_)
        {
          in.push_back(Mouse(MOUSEEVENTF_LEFTUP));
        }
        down_ = false;
        break;
      case TouchAction::kLongPress:
        in.push_back(Mouse(MOUSEEVENTF_RIGHTDOWN));
        in.push_back(Mouse(MOUSEEVENTF_RIGHTUP));
        break;
    }
    Send(in);
  }

  void Pen(const PenEvent& e) override
  {
    if (pen_.Ready())
    {
      return pen_.Post(e, Pixel(e.x, e.y));
    }
    // Before Windows 10 1809: a precise mouse (the barrel button: the right).
    bool right = (e.buttons & PenEvent::kBarrel) != 0;
    Inputs in;
    in.push_back(MoveTo(e.x, e.y));
    switch (e.action)
    {
      case PenEvent::Action::kDown:
        pen_down_ = right ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP;
        in.push_back(
            Mouse(right ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN));
        break;
      case PenEvent::Action::kUp:
      case PenEvent::Action::kOut:
        if (pen_down_)
        {
          in.push_back(Mouse(pen_down_));
        }
        pen_down_ = 0;
        break;
      case PenEvent::Action::kHover:
      case PenEvent::Action::kMove:
        break;
    }
    Send(in);
  }

  void Touches(std::span<const Finger> fingers) override
  {
    last_touch_ = Clock::now();
    touch_.Post(fingers, [this](const Finger& f) { return Pixel(f.x, f.y); });
  }

  /// The device's own mouse: the cursor stays where it is put.
  void Mouse(const MouseEvent& m) override
  {
    Inputs in;
    in.push_back(MoveTo(m.x, m.y));
    unsigned bit = ButtonBit(m.button);
    switch (m.action)
    {
      case MouseEvent::Action::kMove:
        break;
      case MouseEvent::Action::kDown:
        buttons_ |= bit;
        in.push_back(ButtonInput(m.button, true));
        break;
      case MouseEvent::Action::kUp:  // unless it was never pressed here
        if ((buttons_ & bit) != 0)
        {
          in.push_back(ButtonInput(m.button, false));
        }
        buttons_ &= ~bit;
        break;
    }
    Send(in);
  }

  /// WHEEL_DELTA units a notch; dy > 0 (away from the user) scrolls up, as
  /// Windows' own wheel does.
  void Wheel(float x, float y, float dx, float dy) override
  {
    float fy = dy * WHEEL_DELTA + wheel_rest_y_;
    float fx = dx * WHEEL_DELTA + wheel_rest_x_;
    auto v = static_cast<int>(std::trunc(fy));
    auto h = static_cast<int>(std::trunc(fx));
    wheel_rest_y_ = fy - static_cast<float>(v);
    wheel_rest_x_ = fx - static_cast<float>(h);
    Inputs in;
    in.push_back(MoveTo(x, y));
    if (v)
    {
      in.push_back(Mouse(MOUSEEVENTF_WHEEL, v));
    }
    if (h)
    {
      in.push_back(Mouse(MOUSEEVENTF_HWHEEL, h));
    }
    Send(in);
  }

  void Key(uint16_t usage, bool pressed) override
  {
    keyboard_.Key(usage, pressed);
  }

  void Text(const std::string& utf8) override { win::Keyboard::Text(utf8); }

  void ReleaseAll() override
  {
    keyboard_.ReleaseAll();
    pen_.Leave();
    touch_.CancelAll();
    Inputs in;
    if (down_)
    {
      in.push_back(Mouse(MOUSEEVENTF_LEFTUP));
    }
    if (pen_down_)
    {
      in.push_back(Mouse(pen_down_));
    }
    for (MouseEvent::Button b : kEveryMouseButton)
    {
      if (buttons_ & ButtonBit(b))
      {
        in.push_back(ButtonInput(b, false));
      }
    }
    down_ = false;
    pen_down_ = 0;
    buttons_ = 0;
    if (!in.empty())
    {
      Send(in);
    }
  }

  /// Content follows the fingers: fingers down = wheel up, fingers right =
  /// wheel left.
  void Scroll(ScrollKind, ScrollPhase, bool, float x, float y, float dx,
              float dy) override
  {
    last_touch_ = Clock::now();
    Rect b = DisplayBounds(display);
    auto v = static_cast<int>(dy * static_cast<float>(b.h) * kWheelPerPixel);
    auto h = -static_cast<int>(dx * static_cast<float>(b.w) * kWheelPerPixel);
    Inputs in;
    in.push_back(MoveTo(x, y));
    if (v)
    {
      in.push_back(Mouse(MOUSEEVENTF_WHEEL, v));
    }
    if (h)
    {
      in.push_back(Mouse(MOUSEEVENTF_HWHEEL, h));
    }
    Send(in);
  }

  /// Ctrl + plus / minus.
  void Zoom(ZoomStep step, float, float) override
  {
    WORD k = step == ZoomStep::kIn ? VK_OEM_PLUS : VK_OEM_MINUS;
    Inputs in;
    in.push_back(KeyInput(VK_CONTROL, false));
    in.push_back(KeyInput(k, false));
    in.push_back(KeyInput(k, true));
    in.push_back(KeyInput(VK_CONTROL, true));
    Send(in);
  }

  bool TouchActive() const override
  {
    return Clock::now() - last_touch_ < kTouchLinger;
  }

 private:
  static INPUT Mouse(DWORD flags, int data = 0, LONG dx = 0, LONG dy = 0)
  {
    INPUT i{};
    i.type = INPUT_MOUSE;
    i.mi.dx = dx;
    i.mi.dy = dy;
    i.mi.mouseData = static_cast<DWORD>(data);
    i.mi.dwFlags = flags;
    return i;
  }

  /// A mouse button going down or up.
  static INPUT ButtonInput(MouseEvent::Button button, bool down)
  {
    switch (button)
    {
      case MouseEvent::Button::kLeft:
        return Mouse(down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP);
      case MouseEvent::Button::kRight:
        return Mouse(down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP);
      case MouseEvent::Button::kMiddle:
        return Mouse(down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP);
      case MouseEvent::Button::kBack:
        return Mouse(down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP, XBUTTON1);
      case MouseEvent::Button::kForward:
        return Mouse(down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP, XBUTTON2);
    }
    return Mouse(0);
  }

  static INPUT KeyInput(WORD vk, bool up)
  {
    INPUT i{};
    i.type = INPUT_KEYBOARD;
    i.ki.wVk = vk;
    i.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
    return i;
  }

  static void Send(Inputs& in)
  {
    SendInput(static_cast<UINT>(in.size()), in.data(), sizeof(INPUT));
  }

  /// A point on the monitor in screen pixels (Spanly is per-monitor DPI
  /// aware, so these are the monitor's own).
  POINT Pixel(float x, float y) const
  {
    Rect b = DisplayBounds(display);
    return {static_cast<LONG>(std::lround(b.x + x * b.w)),
            static_cast<LONG>(std::lround(b.y + y * b.h))};
  }

  /// Absolute coordinates (across the whole virtual desktop) for a
  /// point on the monitor.
  INPUT MoveTo(float x, float y) const
  {
    Rect b = DisplayBounds(display);
    double px = b.x + x * b.w;
    double py = b.y + y * b.h;
    double vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    double vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    double vw = std::max(1, GetSystemMetrics(SM_CXVIRTUALSCREEN));
    double vh = std::max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN));
    return Mouse(
        MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK, 0,
        static_cast<LONG>((px - vx) * kFarEdge / vw),
        static_cast<LONG>((py - vy) * kFarEdge / vh));
  }

  bool down_ = false;
  DWORD pen_down_ = 0;    // the button-up flag a mouse-style pen must send
  unsigned buttons_ = 0;  // its own mouse's buttons held, by MouseEvent
  float wheel_rest_x_ = 0;
  float wheel_rest_y_ = 0;
  win::SyntheticPen pen_;
  win::SyntheticTouch touch_;
  win::Keyboard keyboard_;
  Clock::time_point last_touch_{};
};

}  // namespace

std::unique_ptr<Pointer> WinDesktop::MakePointer()
{
  return std::make_unique<WinPointer>();
}

}  // namespace spanly::platform
