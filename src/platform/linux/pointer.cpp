// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Input on Linux, through the desktop portal's RemoteDesktop session (Wayland)
// or XTEST (X11), in evdev codes: touch gestures and the pen as a mouse
// (neither has a pen), the device's own mouse and keyboard as a mouse and
// keyboard.
#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "core/protocol/hid.hpp"
#include "core/utf8.hpp"
#include "platform/linux/linux_desktop.hpp"
#include "platform/linux/screen.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

constexpr int kKeyLeftCtrl = 29;
constexpr int kKeyEqual = 13;
constexpr int kKeyMinus = 12;

/// The X keysym that types `c`: Latin-1 as itself, the rest as Unicode.
int Keysym(uint32_t c)
{
  constexpr int kReturn = 0xFF0D;
  constexpr int kTab = 0xFF09;
  constexpr uint32_t kUnicode = 0x01000000;
  constexpr uint32_t kLastAscii = '~';
  constexpr uint32_t kFirstLatin = 0xA0;
  constexpr uint32_t kLastLatin = 0xFF;
  if (c == '\n' || c == '\r')
  {
    return kReturn;
  }
  if (c == '\t')
  {
    return kTab;
  }
  if ((c >= ' ' && c <= kLastAscii) || (c >= kFirstLatin && c <= kLastLatin))
  {
    return static_cast<int>(c);
  }
  return static_cast<int>(kUnicode | c);
}

class ScreenPointer : public Pointer
{
 public:
  explicit ScreenPointer(std::shared_ptr<const screen::Screens> screens)
      : screens_(std::move(screens))
  {}
  void Touch(TouchAction action, float x, float y) override
  {
    auto* s = Session();
    if (!s)
    {
      return;
    }
    last_touch_ = Clock::now();
    MoveTo(*s, x, y);
    switch (action)
    {
      case TouchAction::kDown:
        down_ = true;
        s->Button(screen::kButtonLeft, true);
        break;
      case TouchAction::kMove:
        break;
      case TouchAction::kUp:
        if (down_)
        {
          s->Button(screen::kButtonLeft, false);
        }
        down_ = false;
        break;
      case TouchAction::kLongPress:
        s->Button(screen::kButtonRight, true);
        s->Button(screen::kButtonRight, false);
        break;
    }
  }

  void Pen(const PenEvent& e) override
  {
    // A precise mouse: hover moves, touching presses (the barrel button: the
    // right one).
    auto* s = Session();
    if (!s)
    {
      return;
    }
    MoveTo(*s, e.x, e.y);
    switch (e.action)
    {
      case PenEvent::Action::kDown:
        pen_button_ = (e.buttons & PenEvent::kBarrel) != 0
                          ? screen::kButtonRight
                          : screen::kButtonLeft;
        s->Button(pen_button_, true);
        break;
      case PenEvent::Action::kUp:
      case PenEvent::Action::kOut:
        if (pen_button_ != 0)
        {
          s->Button(pen_button_, false);
        }
        pen_button_ = 0;
        break;
      case PenEvent::Action::kHover:
      case PenEvent::Action::kMove:
        break;
    }
  }

  void Mouse(const MouseEvent& m) override
  {
    auto* s = Session();
    if (!s)
    {
      return;
    }
    MoveTo(*s, m.x, m.y);
    int button = screen::kMouseButtons[std::to_underlying(m.button)];
    unsigned bit = ButtonBit(m.button);
    switch (m.action)
    {
      case MouseEvent::Action::kMove:
        break;
      case MouseEvent::Action::kDown:
        buttons_ |= bit;
        s->Button(button, true);
        break;
      case MouseEvent::Action::kUp:
        if ((buttons_ & bit) != 0)
        {
          s->Button(button, false);
        }
        buttons_ &= ~bit;
        break;
    }
  }

  /// A wheel turned away from the user scrolls up.
  void Wheel(float x, float y, float dx, float dy) override
  {
    auto* s = Session();
    if (!s)
    {
      return;
    }
    MoveTo(*s, x, y);
    s->Wheel(dx, -static_cast<double>(dy));
  }

  void Key(uint16_t usage, bool pressed) override
  {
    auto* s = Session();
    auto key = hid::ByUsage(usage);
    if (!s || !key || key->evdev == 0)
    {
      return;
    }
    if (pressed)
    {
      keys_.Add(usage);
    }
    else if (!keys_.Remove(usage))
    {
      return;
    }
    s->SendKey(key->evdev, pressed);
  }

  void Text(const std::string& utf8) override
  {
    auto* s = Session();
    if (!s)
    {
      return;
    }
    for (std::string_view left = utf8; !left.empty();)
    {
      int keysym = Keysym(NextCodePoint(left));
      s->SendKeysym(keysym, true);
      s->SendKeysym(keysym, false);
    }
  }

  void ReleaseAll() override
  {
    if (auto* s = Session())
    {
      keys_.ForEach([s](uint16_t usage) {
        if (auto key = hid::ByUsage(usage))
        {
          s->SendKey(key->evdev, false);
        }
      });
      for (MouseEvent::Button b : kEveryMouseButton)
      {
        if ((buttons_ & ButtonBit(b)) != 0)
        {
          s->Button(screen::kMouseButtons[std::to_underlying(b)], false);
        }
      }
      if (pen_button_ != 0)
      {
        s->Button(pen_button_, false);
      }
      if (down_)
      {
        s->Button(screen::kButtonLeft, false);
      }
    }
    keys_ = {};
    buttons_ = 0;
    pen_button_ = 0;
    down_ = false;
  }

  /// Content follows the fingers: dragged down, it scrolls up.
  void Scroll(ScrollKind, ScrollPhase, bool, float x, float y, float dx,
              float dy) override
  {
    auto* s = Session();
    if (!s)
    {
      return;
    }
    last_touch_ = Clock::now();
    MoveTo(*s, x, y);
    s->Swipe(-static_cast<double>(dx) * s->Width(),
             -static_cast<double>(dy) * s->Height());
  }

  void Zoom(ZoomStep step, float, float) override
  {
    auto* s = Session();
    if (!s)
    {
      return;
    }
    int key = step == ZoomStep::kIn ? kKeyEqual : kKeyMinus;
    s->SendKey(kKeyLeftCtrl, true);
    s->SendKey(key, true);
    s->SendKey(key, false);
    s->SendKey(kKeyLeftCtrl, false);
  }

  bool TouchActive() const override
  {
    return Clock::now() - last_touch_ < kTouchLinger;
  }

 private:
  screen::Session* Session() const { return screens_->Find(display); }
  static void MoveTo(screen::Session& s, float x, float y)
  {
    s.PointerTo(static_cast<double>(x) * s.Width(),
                static_cast<double>(y) * s.Height());
  }

  const std::shared_ptr<const screen::Screens> screens_;
  bool down_ = false;
  int pen_button_ = 0;    // the button a pen holds down, 0: none
  unsigned buttons_ = 0;  // its own mouse's held, a bit each
  hid::KeySet keys_;
  Clock::time_point last_touch_;
};

}  // namespace

std::unique_ptr<Pointer> LinuxDesktop::MakePointer()
{
  return std::make_unique<ScreenPointer>(screens_);
}

}  // namespace spanly::platform
