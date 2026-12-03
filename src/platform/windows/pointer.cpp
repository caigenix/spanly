// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Touch input on Windows: mouse input with SendInput, positioned on the
// streamed monitor.
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <vector>

#include "platform/platform.hpp"

namespace spanly::platform {

namespace {

// Wheel units per pixel of finger movement (120 = one notch)
constexpr float kWheelPerPixel = 2.0F;

class WinPointer : public Pointer {
 public:
  void Touch(uint8_t action, float x, float y) override {
    last_touch_ = Clock::now();
    std::vector<INPUT> in{MoveTo(x, y)};
    if (action == 0) {
      down_ = true;
      in.push_back(Mouse(MOUSEEVENTF_LEFTDOWN));
    } else if (action == 2 && down_) {
      down_ = false;
      in.push_back(Mouse(MOUSEEVENTF_LEFTUP));
    } else if (action == 3) {
      in.push_back(Mouse(MOUSEEVENTF_RIGHTDOWN));
      in.push_back(Mouse(MOUSEEVENTF_RIGHTUP));
    }
    Send(in);
  }

  void Pen(uint8_t action, uint8_t buttons, float x, float y, float) override {
    bool right = (buttons & 1U) != 0;
    std::vector<INPUT> in{MoveTo(x, y)};
    if (action == 1) {
      down_ = true;
      in.push_back(Mouse(right ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN));
    } else if (action == 3 && down_) {
      down_ = false;
      in.push_back(Mouse(right ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP));
    }
    Send(in);
  }

  /// Content follows the fingers: fingers down = wheel up, fingers right =
  /// wheel left.
  void Scroll(uint8_t, uint8_t, bool, float x, float y, float dx,
              float dy) override {
    last_touch_ = Clock::now();
    Rect b = DisplayBounds(display);
    auto v = static_cast<int>(dy * static_cast<float>(b.h) * kWheelPerPixel),
         h = -static_cast<int>(dx * static_cast<float>(b.w) * kWheelPerPixel);
    std::vector<INPUT> in{MoveTo(x, y)};
    if (v) in.push_back(Mouse(MOUSEEVENTF_WHEEL, v));
    if (h) in.push_back(Mouse(MOUSEEVENTF_HWHEEL, h));
    Send(in);
  }

  /// Ctrl + plus / minus.
  void Zoom(int8_t direction, float, float) override {
    WORD k = direction > 0 ? VK_OEM_PLUS : VK_OEM_MINUS;
    Send({KeyInput(VK_CONTROL, false), KeyInput(k, false), KeyInput(k, true),
          KeyInput(VK_CONTROL, true)});
  }

  bool TouchActive() const override {
    return Clock::now() - last_touch_ < std::chrono::milliseconds(600);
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

  static void Send(std::vector<INPUT> in) {
    SendInput(static_cast<UINT>(in.size()), in.data(), sizeof(INPUT));
  }

  /// Absolute coordinates (0-65535 across the whole virtual desktop) for a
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
        static_cast<LONG>((px - vx) * 65535 / vw),
        static_cast<LONG>((py - vy) * 65535 / vh));
  }

  bool down_ = false;
  Clock::time_point last_touch_{};
};

}  // namespace

std::unique_ptr<Pointer> Pointer::Create() {
  return std::make_unique<WinPointer>();
}

}  // namespace spanly::platform
