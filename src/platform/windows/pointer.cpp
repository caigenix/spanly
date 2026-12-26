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

namespace spanly::platform {

namespace {

// Wheel units per pixel of finger movement (WHEEL_DELTA = one notch)
constexpr float kWheelPerPixel = 2.0F;
// SendInput's absolute coordinates across the whole virtual desktop.
constexpr double kFarEdge = 65535;

// What one gesture or button takes at most.
constexpr size_t kMaxInputs = 8;
using Inputs = InplaceVector<INPUT, kMaxInputs>;

class WinPointer : public Pointer {
 public:
  void Touch(uint8_t action, float x, float y) override {
    last_touch_ = Clock::now();
    Inputs in;
    in.push_back(MoveTo(x, y));
    if (action == kTouchDown) {
      down_ = true;
      in.push_back(Mouse(MOUSEEVENTF_LEFTDOWN));
    } else if (action == kTouchUp && down_) {
      down_ = false;
      in.push_back(Mouse(MOUSEEVENTF_LEFTUP));
    } else if (action == kTouchLongPress) {
      in.push_back(Mouse(MOUSEEVENTF_RIGHTDOWN));
      in.push_back(Mouse(MOUSEEVENTF_RIGHTUP));
    }
    Send(in);
  }

  void Pen(const PenEvent& e) override {
    if (pen_.Ready()) return pen_.Post(e, Pixel(e.x, e.y));
    // Before Windows 10 1809: a precise mouse (the barrel button: the right).
    bool right = (e.buttons & PenEvent::kBarrel) != 0;
    Inputs in;
    in.push_back(MoveTo(e.x, e.y));
    if (e.action == PenEvent::kDown) {
      pen_down_ = right ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP;
      in.push_back(Mouse(right ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN));
    } else if ((e.action == PenEvent::kUp || e.action == PenEvent::kOut) &&
               pen_down_) {
      in.push_back(Mouse(pen_down_));
      pen_down_ = 0;
    }
    Send(in);
  }

  void Touches(std::span<const Finger> fingers) override {
    last_touch_ = Clock::now();
    touch_.Post(fingers, [this](const Finger& f) { return Pixel(f.x, f.y); });
  }

  /// The device's own mouse: the cursor stays where it is put.
  void Mouse(const MouseEvent& m) override {
    Inputs in;
    in.push_back(MoveTo(m.x, m.y));
    if (m.action != MouseEvent::kMove) {
      bool down = m.action == MouseEvent::kDown;
      DWORD flags = 0;
      int data = 0;
      switch (m.button) {
        case MouseEvent::kLeft:
          flags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
          break;
        case MouseEvent::kRight:
          flags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
          break;
        case MouseEvent::kMiddle:
          flags = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP;
          break;
        default:  // back, forward
          flags = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
          data = m.button == MouseEvent::kBack ? XBUTTON1 : XBUTTON2;
      }
      auto bit = 1U << m.button;
      if (down) {
        buttons_ |= bit;
      } else if ((buttons_ & bit) == 0) {
        return Send(in);  // never pressed here
      } else {
        buttons_ &= ~bit;
      }
      in.push_back(Mouse(flags, data));
    }
    Send(in);
  }

  /// WHEEL_DELTA units a notch; dy > 0 (away from the user) scrolls up, as
  /// Windows' own wheel does.
  void Wheel(float x, float y, float dx, float dy) override {
    float fy = dy * WHEEL_DELTA + wheel_rest_y_,
          fx = dx * WHEEL_DELTA + wheel_rest_x_;
    auto v = static_cast<int>(std::trunc(fy)),
         h = static_cast<int>(std::trunc(fx));
    wheel_rest_y_ = fy - static_cast<float>(v);
    wheel_rest_x_ = fx - static_cast<float>(h);
    Inputs in;
    in.push_back(MoveTo(x, y));
    if (v) in.push_back(Mouse(MOUSEEVENTF_WHEEL, v));
    if (h) in.push_back(Mouse(MOUSEEVENTF_HWHEEL, h));
    Send(in);
  }

  void Key(uint16_t usage, bool pressed) override {
    keyboard_.Key(usage, pressed);
  }

  void Text(const std::string& utf8) override { win::Keyboard::Text(utf8); }

  void ReleaseAll() override {
    keyboard_.ReleaseAll();
    pen_.Leave();
    touch_.CancelAll();
    Inputs in;
    if (down_) in.push_back(Mouse(MOUSEEVENTF_LEFTUP));
    if (pen_down_) in.push_back(Mouse(pen_down_));
    auto held = [this](MouseEvent::Button b) { return buttons_ & (1U << b); };
    if (held(MouseEvent::kLeft)) in.push_back(Mouse(MOUSEEVENTF_LEFTUP));
    if (held(MouseEvent::kRight)) in.push_back(Mouse(MOUSEEVENTF_RIGHTUP));
    if (held(MouseEvent::kMiddle)) in.push_back(Mouse(MOUSEEVENTF_MIDDLEUP));
    if (held(MouseEvent::kBack)) in.push_back(Mouse(MOUSEEVENTF_XUP, XBUTTON1));
    if (held(MouseEvent::kForward))
      in.push_back(Mouse(MOUSEEVENTF_XUP, XBUTTON2));
    down_ = false;
    pen_down_ = 0;
    buttons_ = 0;
    if (!in.empty()) Send(in);
  }

  /// Content follows the fingers: fingers down = wheel up, fingers right =
  /// wheel left.
  void Scroll(uint8_t, uint8_t, bool, float x, float y, float dx,
              float dy) override {
    last_touch_ = Clock::now();
    Rect b = DisplayBounds(display);
    auto v = static_cast<int>(dy * static_cast<float>(b.h) * kWheelPerPixel),
         h = -static_cast<int>(dx * static_cast<float>(b.w) * kWheelPerPixel);
    Inputs in;
    in.push_back(MoveTo(x, y));
    if (v) in.push_back(Mouse(MOUSEEVENTF_WHEEL, v));
    if (h) in.push_back(Mouse(MOUSEEVENTF_HWHEEL, h));
    Send(in);
  }

  /// Ctrl + plus / minus.
  void Zoom(int8_t direction, float, float) override {
    WORD k = direction > 0 ? VK_OEM_PLUS : VK_OEM_MINUS;
    Inputs in;
    in.push_back(KeyInput(VK_CONTROL, false));
    in.push_back(KeyInput(k, false));
    in.push_back(KeyInput(k, true));
    in.push_back(KeyInput(VK_CONTROL, true));
    Send(in);
  }

  bool TouchActive() const override {
    return Clock::now() - last_touch_ < kTouchLinger;
  }

 private:
  static INPUT Mouse(DWORD flags, int data = 0, LONG dx = 0, LONG dy = 0) {
    INPUT i{};
    i.type = INPUT_MOUSE;
    i.mi.dx = dx;
    i.mi.dy = dy;
    i.mi.mouseData = static_cast<DWORD>(data);
    i.mi.dwFlags = flags;
    return i;
  }

  static INPUT KeyInput(WORD vk, bool up) {
    INPUT i{};
    i.type = INPUT_KEYBOARD;
    i.ki.wVk = vk;
    i.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
    return i;
  }

  static void Send(Inputs& in) {
    SendInput(static_cast<UINT>(in.size()), in.data(), sizeof(INPUT));
  }

  /// A point on the monitor in screen pixels (Spanly is per-monitor DPI
  /// aware, so these are the monitor's own).
  POINT Pixel(float x, float y) const {
    Rect b = DisplayBounds(display);
    return {static_cast<LONG>(std::lround(b.x + x * b.w)),
            static_cast<LONG>(std::lround(b.y + y * b.h))};
  }

  /// Absolute coordinates (across the whole virtual desktop) for a
  /// point on the monitor.
  INPUT MoveTo(float x, float y) const {
    Rect b = DisplayBounds(display);
    double px = b.x + x * b.w, py = b.y + y * b.h;
    double vx = GetSystemMetrics(SM_XVIRTUALSCREEN),
           vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    double vw = std::max(1, GetSystemMetrics(SM_CXVIRTUALSCREEN)),
           vh = std::max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN));
    return Mouse(
        MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK, 0,
        static_cast<LONG>((px - vx) * kFarEdge / vw),
        static_cast<LONG>((py - vy) * kFarEdge / vh));
  }

  bool down_ = false;
  DWORD pen_down_ = 0;    // the button-up flag a mouse-style pen must send
  unsigned buttons_ = 0;  // its own mouse's buttons held, by MouseEvent
  float wheel_rest_x_ = 0, wheel_rest_y_ = 0;
  win::SyntheticPen pen_;
  win::SyntheticTouch touch_;
  win::Keyboard keyboard_;
  Clock::time_point last_touch_{};
};

}  // namespace

std::unique_ptr<Pointer> Pointer::Create() {
  return std::make_unique<WinPointer>();
}

}  // namespace spanly::platform
