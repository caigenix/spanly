// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Input on Linux, through the desktop portal's RemoteDesktop session (Wayland)
// or XTEST (X11), in evdev codes: touch gestures and the pen as a mouse
// (neither has a pen), the tablet's own mouse and keyboard as a mouse and
// keyboard.
#include <chrono>
#include <iterator>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "core/protocol/hid.hpp"
#include "platform/linux/screen.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

namespace {

constexpr int kButtonLeft = 0x110, kButtonRight = 0x111;
constexpr int kKeyLeftCtrl = 29, kKeyEqual = 13, kKeyMinus = 12;
// BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE (back), BTN_EXTRA (forward), in
// MouseEvent's order.
constexpr int kMouseButtons[] = {0x110, 0x111, 0x112, 0x113, 0x114};

/// The X keysym that types `cp`: Latin-1 as itself, the rest as Unicode.
int Keysym(uint32_t cp) {
  if (cp == '\n' || cp == '\r') return 0xFF0D;  // Return
  if (cp == '\t') return 0xFF09;                // Tab
  if ((cp >= 0x20 && cp <= 0x7E) || (cp >= 0xA0 && cp <= 0xFF))
    return static_cast<int>(cp);
  return static_cast<int>(0x01000000U | cp);
}

std::vector<uint32_t> CodePoints(const std::string& s) {
  std::vector<uint32_t> out;
  for (size_t i = 0; i < s.size();) {
    auto c = static_cast<unsigned char>(s[i]);
    size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    uint32_t cp = n == 1 ? c : c & (0xFFU >> (n + 1));
    for (size_t k = 1; k < n && i + k < s.size(); ++k)
      cp = cp << 6U | (static_cast<unsigned char>(s[i + k]) & 0x3FU);
    out.push_back(cp);
    i += n;
  }
  return out;
}

class ScreenPointer : public Pointer {
 public:
  void Touch(uint8_t action, float x, float y) override {
    auto* s = Session();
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

  void Pen(const PenEvent& e) override {
    // A precise mouse: hover moves, touching presses (the barrel button: the
    // right one).
    auto* s = Session();
    if (!s) return;
    MoveTo(*s, e.x, e.y);
    if (e.action == PenEvent::kDown) {
      pen_button_ =
          (e.buttons & PenEvent::kBarrel) != 0 ? kButtonRight : kButtonLeft;
      s->Button(pen_button_, true);
    } else if ((e.action == PenEvent::kUp || e.action == PenEvent::kOut) &&
               pen_button_ != 0) {
      s->Button(pen_button_, false);
      pen_button_ = 0;
    }
  }

  void Mouse(const MouseEvent& m) override {
    auto* s = Session();
    if (!s || m.button >= std::size(kMouseButtons)) return;
    MoveTo(*s, m.x, m.y);
    if (m.action == MouseEvent::kMove) return;
    int button = kMouseButtons[m.button];
    if (m.action == MouseEvent::kDown) {
      buttons_.insert(button);
    } else if (buttons_.erase(button) == 0) {
      return;
    }
    s->Button(button, m.action == MouseEvent::kDown);
  }

  /// A wheel turned away from the user scrolls up.
  void Wheel(float x, float y, float dx, float dy) override {
    auto* s = Session();
    if (!s) return;
    MoveTo(*s, x, y);
    s->Wheel(dx, -static_cast<double>(dy));
  }

  void Key(uint16_t usage, bool pressed) override {
    auto* s = Session();
    auto key = hid::ByUsage(usage);
    if (!s || !key || key->evdev == 0) return;
    if (pressed) {
      keys_.insert(key->evdev);
    } else if (keys_.erase(key->evdev) == 0) {
      return;
    }
    s->SendKey(key->evdev, pressed);
  }

  void Text(const std::string& utf8) override {
    auto* s = Session();
    if (!s) return;
    for (uint32_t cp : CodePoints(utf8)) {
      s->SendKeysym(Keysym(cp), true);
      s->SendKeysym(Keysym(cp), false);
    }
  }

  void ReleaseAll() override {
    auto* s = Session();
    if (s) {
      for (int key : keys_) s->SendKey(key, false);
      for (int button : buttons_) s->Button(button, false);
      if (pen_button_ != 0) s->Button(pen_button_, false);
      if (down_) s->Button(kButtonLeft, false);
    }
    keys_.clear();
    buttons_.clear();
    pen_button_ = 0;
    down_ = false;
  }

  /// Content follows the fingers: dragged down, it scrolls up.
  void Scroll(uint8_t, uint8_t, bool, float x, float y, float dx,
              float dy) override {
    auto* s = Session();
    if (!s) return;
    last_touch_ = Clock::now();
    MoveTo(*s, x, y);
    s->Swipe(-static_cast<double>(dx) * s->Width(),
             -static_cast<double>(dy) * s->Height());
  }

  void Zoom(int8_t direction, float, float) override {
    auto* s = Session();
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
  screen::Session* Session() const { return screen::SessionFor(display); }
  static void MoveTo(screen::Session& s, float x, float y) {
    s.PointerTo(static_cast<double>(x) * s.Width(),
                static_cast<double>(y) * s.Height());
  }

  bool down_ = false;
  int pen_button_ = 0;     // the button a pen holds down, 0: none
  std::set<int> buttons_;  // the tablet mouse's, evdev
  std::set<int> keys_;     // held keys, evdev
  Clock::time_point last_touch_;
};

}  // namespace

std::unique_ptr<Pointer> Pointer::Create() {
  return std::make_unique<ScreenPointer>();
}

}  // namespace spanly::platform
