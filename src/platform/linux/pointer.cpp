// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Touch input on Linux, through the desktop portal's RemoteDesktop session
// (evdev codes).
#include <chrono>
#include <memory>

#include "platform/linux/portal.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

namespace {

constexpr int kButtonLeft = 0x110, kButtonRight = 0x111;
constexpr int kKeyLeftCtrl = 29, kKeyEqual = 13, kKeyMinus = 12;

class PortalPointer : public Pointer {
 public:
  void Touch(uint8_t action, float x, float y) override {
    const auto* s = Session();
    if (!s) return;
    last_touch_ = Clock::now();
    MoveTo(*s, x, y);
    if (action == 0) {
      down_ = true;
      s->Button(kButtonLeft, true);
    } else if (action == 2 && down_) {
      down_ = false;
      s->Button(kButtonLeft, false);
    } else if (action == 3) {
      s->Button(kButtonRight, true);
      s->Button(kButtonRight, false);
    }
  }

  void Pen(uint8_t action, uint8_t buttons, float x, float y, float) override {
    // A precise mouse: hover moves, touching presses (the barrel button: the
    // right one).
    const auto* s = Session();
    if (!s) return;
    MoveTo(*s, x, y);
    int button = (buttons & 1U) ? kButtonRight : kButtonLeft;
    if (action == 1) {
      down_ = true;
      s->Button(button, true);
    } else if (action == 3 && down_) {
      down_ = false;
      s->Button(button, false);
    }
  }

  /// Portal axis values scroll the view; content following the fingers is the
  /// opposite sign.
  void Scroll(uint8_t, uint8_t, bool, float x, float y, float dx,
              float dy) override {
    const auto* s = Session();
    if (!s) return;
    last_touch_ = Clock::now();
    MoveTo(*s, x, y);
    s->Axis(-static_cast<double>(dx) * s->Width(),
            -static_cast<double>(dy) * s->Height());
  }

  void Zoom(int8_t direction, float, float) override {
    const auto* s = Session();
    if (!s) return;
    int key = direction > 0 ? kKeyEqual : kKeyMinus;
    s->SendKey(kKeyLeftCtrl, true);
    s->SendKey(key, true);
    s->SendKey(key, false);
    s->SendKey(kKeyLeftCtrl, false);
  }

  bool TouchActive() const override {
    return Clock::now() - last_touch_ < std::chrono::milliseconds(600);
  }

 private:
  portal::PortalSession* Session() const { return portal::SessionFor(display); }
  static void MoveTo(const portal::PortalSession& s, float x, float y) {
    s.PointerTo(static_cast<double>(x) * s.Width(),
                static_cast<double>(y) * s.Height());
  }

  bool down_ = false;
  Clock::time_point last_touch_;
};

}  // namespace

std::unique_ptr<Pointer> Pointer::Create() {
  return std::make_unique<PortalPointer>();
}

}  // namespace spanly::platform
