// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Input on Linux, through the desktop portal's RemoteDesktop session (Wayland)
// or XTEST (X11), in evdev codes: touch gestures and the pen as a mouse
// (neither has a pen), the device's own mouse and keyboard as a mouse and
// keyboard.
#include <chrono>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>

#include "core/protocol/hid.hpp"
#include "core/utf8.hpp"
#include "platform/linux/screen.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

namespace {

constexpr int kKeyLeftCtrl = 29, kKeyEqual = 13, kKeyMinus = 12;

/// The X keysym that types `c`: Latin-1 as itself, the rest as Unicode.
int Keysym(uint32_t c) {
  constexpr int kReturn = 0xFF0D, kTab = 0xFF09;
  constexpr uint32_t kUnicode = 0x01000000;
  constexpr uint32_t kLastAscii = '~', kFirstLatin = 0xA0, kLastLatin = 0xFF;
  if (c == '\n' || c == '\r') return kReturn;
  if (c == '\t') return kTab;
  if ((c >= ' ' && c <= kLastAscii) || (c >= kFirstLatin && c <= kLastLatin))
    return static_cast<int>(c);
  return static_cast<int>(kUnicode | c);
}

class ScreenPointer : public Pointer {
 public:
  void Touch(uint8_t action, float x, float y) override {
    auto* s = Session();
    if (!s) return;
    last_touch_ = Clock::now();
    MoveTo(*s, x, y);
    if (action == kTouchDown) {
      down_ = true;
      s->Button(screen::kButtonLeft, true);
    } else if (action == kTouchUp && down_) {
      down_ = false;
      s->Button(screen::kButtonLeft, false);
    } else if (action == kTouchLongPress) {
      s->Button(screen::kButtonRight, true);
      s->Button(screen::kButtonRight, false);
    }
  }

  void Pen(const PenEvent& e) override {
    // A precise mouse: hover moves, touching presses (the barrel button: the
    // right one).
    auto* s = Session();
    if (!s) return;
    MoveTo(*s, e.x, e.y);
    if (e.action == PenEvent::kDown) {
      pen_button_ = (e.buttons & PenEvent::kBarrel) != 0 ? screen::kButtonRight
                                                         : screen::kButtonLeft;
      s->Button(pen_button_, true);
    } else if ((e.action == PenEvent::kUp || e.action == PenEvent::kOut) &&
               pen_button_ != 0) {
      s->Button(pen_button_, false);
      pen_button_ = 0;
    }
  }

  void Mouse(const MouseEvent& m) override {
    auto* s = Session();
    if (!s || m.button >= std::size(screen::kMouseButtons)) return;
    MoveTo(*s, m.x, m.y);
    if (m.action == MouseEvent::kMove) return;
    int button = screen::kMouseButtons[m.button];
    unsigned bit = 1U << m.button;
    if (m.action == MouseEvent::kDown) {
      buttons_ |= bit;
    } else if ((buttons_ & bit) == 0) {
      return;
    } else {
      buttons_ &= ~bit;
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
      keys_.Add(usage);
    } else if (!keys_.Remove(usage)) {
      return;
    }
    s->SendKey(key->evdev, pressed);
  }

  void Text(const std::string& utf8) override {
    auto* s = Session();
    if (!s) return;
    for (std::string_view left = utf8; !left.empty();) {
      int keysym = Keysym(NextCodePoint(left));
      s->SendKeysym(keysym, true);
      s->SendKeysym(keysym, false);
    }
  }

  void ReleaseAll() override {
    if (auto* s = Session()) {
      keys_.ForEach([s](uint16_t usage) {
        if (auto key = hid::ByUsage(usage)) s->SendKey(key->evdev, false);
      });
      for (size_t i = 0; i < std::size(screen::kMouseButtons); ++i) {
        if ((buttons_ & (1U << i)) != 0)
          s->Button(screen::kMouseButtons[i], false);
      }
      if (pen_button_ != 0) s->Button(pen_button_, false);
      if (down_) s->Button(screen::kButtonLeft, false);
    }
    keys_ = {};
    buttons_ = 0;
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
    return Clock::now() - last_touch_ < kTouchLinger;
  }

 private:
  screen::Session* Session() const { return screen::SessionFor(display); }
  static void MoveTo(screen::Session& s, float x, float y) {
    s.PointerTo(static_cast<double>(x) * s.Width(),
                static_cast<double>(y) * s.Height());
  }

  bool down_ = false;
  int pen_button_ = 0;    // the button a pen holds down, 0: none
  unsigned buttons_ = 0;  // its own mouse's held, a bit each
  hid::KeySet keys_;
  Clock::time_point last_touch_;
};

}  // namespace

std::unique_ptr<Pointer> Pointer::Create() {
  return std::make_unique<ScreenPointer>();
}

}  // namespace spanly::platform
