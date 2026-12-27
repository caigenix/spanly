// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Touch input from the device (already recognised as gestures by the app) as
// the mouse, scroll and keyboard events macOS understands (macOS has no touch
// input):
//
//   tap / drag               -> left click / drag (double-tap = double-click)
//   long press, 2-finger tap -> right click
//   2-finger drag            -> continuous (trackpad-style) scrolling, with
//                               momentum
//   pinch                    -> Cmd+= / Cmd+- in the app under the fingers
//   pen                      -> a pen tablet: proximity, pressure, tilt
//                               (input.cpp)
//   the device's mouse, keys -> a mouse and keyboard (modifiers kept here)
//
// macOS has one cursor, so a gesture borrows it and puts it back when it ends.
// Main thread only.
#include <ApplicationServices/ApplicationServices.h>
#include <dispatch/dispatch.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

#include "platform/mac/input.hpp"
#include "platform/mac/mac_desktop.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

using mac::Cls;
using mac::Obj;
using mac::Pool;
using mac::Send;

namespace
{

// kVK_ANSI_Equal, kVK_ANSI_Minus.
constexpr CGKeyCode kKeyEqual = 24;
constexpr CGKeyCode kKeyMinus = 27;
constexpr CGEventFlags kNoModifiers = 0;
// A second click this far from the first, in points, isn't a double click.
constexpr double kClickSlop = 12;
// Before the cursor goes back: the last event must land first.
constexpr double kReturnDelay = 0.05;  // seconds
// kCGMomentumScrollPhaseEnd; the others are SCROLL's phases.
constexpr int64_t kMomentumEnded = 3;

class MacPointer : public Pointer
{
  using Button = MouseEvent::Button;

 public:
  void Touch(TouchAction action, float x, float y) override
  {
    last_touch_ = Clock::now();
    CGPoint p = ScreenPoint(x, y);
    switch (action)
    {
      case TouchAction::kDown:
        BorrowCursor();
        CountClick(p);
        down_ = true;
        Mouse(kCGEventLeftMouseDown, p, Button::kLeft);
        break;
      case TouchAction::kMove:
        Mouse(down_ ? kCGEventLeftMouseDragged : kCGEventMouseMoved, p,
              Button::kLeft);
        break;
      case TouchAction::kUp:
        if (!down_)
        {
          return;
        }
        down_ = false;
        Mouse(kCGEventLeftMouseUp, p, Button::kLeft);
        ReturnCursor();
        break;
      case TouchAction::kLongPress:
        BorrowCursor();
        clicks_ = 1;
        Mouse(kCGEventRightMouseDown, p, Button::kRight);
        Mouse(kCGEventRightMouseUp, p, Button::kRight);
        ReturnCursor();
        break;
    }
  }

  void Pen(const PenEvent& e) override
  {
    CGPoint p = ScreenPoint(e.x, e.y);
    if (e.action == PenEvent::Action::kDown)
    {
      CountClick(p);
    }
    pen_.Post(e, p, clicks_, keyboard_.Flags());
  }

  /// The device's own mouse: it moves the cursor for good (no borrowing).
  void Mouse(const MouseEvent& m) override
  {
    CGPoint p = ScreenPoint(m.x, m.y);
    unsigned bit = ButtonBit(m.button);
    switch (m.action)
    {
      case MouseEvent::Action::kMove:
      {
        // Dragging, with the first button held.
        const auto* b = std::ranges::find_if(
            kEveryMouseButton,
            [this](Button b) { return (buttons_ & ButtonBit(b)) != 0; });
        if (b == std::end(kEveryMouseButton))
        {
          return Mouse(kCGEventMouseMoved, p, m.button);
        }
        return Mouse(
            EventFor(*b, kCGEventLeftMouseDragged, kCGEventRightMouseDragged,
                     kCGEventOtherMouseDragged),
            p, *b);
      }
      case MouseEvent::Action::kDown:
        buttons_ |= bit;
        CountClick(p);
        return Mouse(EventFor(m.button, kCGEventLeftMouseDown,
                              kCGEventRightMouseDown, kCGEventOtherMouseDown),
                     p, m.button);
      case MouseEvent::Action::kUp:
        if ((buttons_ & bit) == 0)
        {
          return;
        }
        buttons_ &= ~bit;
        return Mouse(UpEvent(m.button), p, m.button);
    }
  }

  /// Notches as pixels (about what a wheel notch scrolls), at (x, y).
  void Wheel(float x, float y, float dx, float dy) override
  {
    constexpr double kPixelsPerNotch = 40;
    // A wheel turned away from the user scrolls up (positive axis 1); axis 2
    // is positive to the left.
    double fy = dy * kPixelsPerNotch + wheel_rest_.y;
    double fx = -dx * kPixelsPerNotch + wheel_rest_.x;
    auto iy = static_cast<int32_t>(std::trunc(fy));
    auto ix = static_cast<int32_t>(std::trunc(fx));
    wheel_rest_ = {fy - iy, fx - ix};
    if (ix == 0 && iy == 0)
    {
      return;
    }
    CGEventRef e = CGEventCreateScrollWheelEvent2(
        nullptr, kCGScrollEventUnitPixel, 2, iy, ix, 0);
    if (!e)
    {
      return;
    }
    CGEventSetLocation(e, ScreenPoint(x, y));
    CGEventSetFlags(e, keyboard_.Flags());
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
  }

  void Key(uint16_t usage, bool pressed) override
  {
    keyboard_.Key(usage, pressed);
  }

  void Text(const std::string& utf8) override { mac::Keyboard::Text(utf8); }

  void ReleaseAll() override
  {
    keyboard_.ReleaseAll();
    CGPoint here{CursorLocation().x, CursorLocation().y};
    pen_.Leave(here);
    for (Button b : kEveryMouseButton)
    {
      if ((buttons_ & ButtonBit(b)) != 0)
      {
        Mouse(UpEvent(b), here, b);
      }
    }
    buttons_ = 0;
    if (down_)
    {
      down_ = false;
      Mouse(kCGEventLeftMouseUp, here, Button::kLeft);
    }
  }

  /// Deltas are fractions of the device view, positive when the
  /// fingers move right/down.
  void Scroll(ScrollKind kind, ScrollPhase phase, bool, float x, float y,
              float dx, float dy) override
  {
    last_touch_ = Clock::now();
    if (kind == ScrollKind::kFingers && phase == ScrollPhase::kBegan)
    {
      remainder_ = {0, 0};
    }
    CGRect b = CGDisplayBounds(display);
    // Content follows the fingers, like a trackpad with natural scrolling.
    double fx = static_cast<double>(dx) * b.size.width + remainder_.x;
    double fy = static_cast<double>(dy) * b.size.height + remainder_.y;
    auto ix = static_cast<int32_t>(std::trunc(fx));
    auto iy = static_cast<int32_t>(std::trunc(fy));
    remainder_ = {fx - ix, fy - iy};
    CGEventRef e = CGEventCreateScrollWheelEvent2(
        nullptr, kCGScrollEventUnitPixel, 2, iy, ix, 0);
    if (!e)
    {
      return;
    }
    CGEventSetIntegerValueField(e, kCGScrollWheelEventIsContinuous, 1);
    int64_t number = std::to_underlying(phase);  // macOS's own
    switch (kind)
    {
      case ScrollKind::kFingers:
        CGEventSetIntegerValueField(e, kCGScrollWheelEventScrollPhase, number);
        break;
      case ScrollKind::kMomentum:
        CGEventSetIntegerValueField(
            e, kCGScrollWheelEventMomentumPhase,
            phase == ScrollPhase::kEnded ? kMomentumEnded : number);
        break;
    }
    // Aim it at the fingers without moving the cursor: scroll events are routed
    // by location.
    CGEventSetLocation(e, ScreenPoint(x, y));
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
  }

  /// Pinch steps: Cmd+= (in) or Cmd+- (out), to the app whose window is under
  /// the fingers.
  void Zoom(ZoomStep step, float x, float y) override
  {
    ActivateApp(ScreenPoint(x, y));
    CGKeyCode key = step == ZoomStep::kIn ? kKeyEqual : kKeyMinus;
    for (bool down : {true, false})
    {
      // The key, then whether it goes down.
      // NOLINTNEXTLINE(readability-suspicious-call-argument)
      CGEventRef e = CGEventCreateKeyboardEvent(nullptr, key, down);
      if (!e)
      {
        continue;
      }
      CGEventSetFlags(e, kCGEventFlagMaskCommand);
      CGEventPost(kCGHIDEventTap, e);
      CFRelease(e);
    }
  }

  bool TouchActive() const override
  {
    return borrowed_ > 0 || Clock::now() - last_touch_ < kTouchLinger;
  }

 private:
  CGPoint ScreenPoint(float x, float y) const
  {
    CGRect b = CGDisplayBounds(display);
    return {b.origin.x + x * b.size.width, b.origin.y + y * b.size.height};
  }

  void CountClick(CGPoint p)
  {
    auto now = Clock::now();
    bool near = std::hypot(p.x - last_down_point_.x, p.y - last_down_point_.y) <
                kClickSlop;
    auto interval = std::chrono::duration<double>(
        Send<double>(Cls("NSEvent"), "doubleClickInterval"));
    clicks_ = now - last_down_ < interval && near ? clicks_ + 1 : 1;
    last_down_ = now;
    last_down_point_ = p;
  }

  /// The one for `button`, of what macOS has for the left button, the right
  /// one and any other.
  template <class T>
  static T EventFor(Button button, T left, T right, T other)
  {
    switch (button)
    {
      case Button::kLeft:
        return left;
      case Button::kRight:
        return right;
      case Button::kMiddle:
      case Button::kBack:
      case Button::kForward:
        return other;
    }
    return other;
  }

  static CGEventType UpEvent(Button button)
  {
    return EventFor(button, kCGEventLeftMouseUp, kCGEventRightMouseUp,
                    kCGEventOtherMouseUp);
  }

  void Mouse(CGEventType type, CGPoint p, Button button) const
  {
    CGEventRef e = CGEventCreateMouseEvent(
        nullptr, type, p,
        EventFor(button, kCGMouseButtonLeft, kCGMouseButtonRight,
                 kCGMouseButtonCenter));
    if (!e)
    {
      return;
    }
    // CGMouseButton names only the first three; the rest go by number, which
    // is MouseEvent's too.
    if (button > Button::kMiddle)
    {
      CGEventSetIntegerValueField(e, kCGMouseEventButtonNumber,
                                  std::to_underlying(button));
    }
    CGEventSetIntegerValueField(e, kCGMouseEventClickState,
                                std::max(clicks_, 1));
    // E.g. Command held on the device's keyboard while tapping.
    if (keyboard_.Flags() != kNoModifiers)
    {
      CGEventSetFlags(e, keyboard_.Flags());
    }
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
  }

  void BorrowCursor()
  {
    ++borrowed_;
    CGRect b = CGDisplayBounds(display);
    Point here = CursorLocation();
    if (!restore_cursor || saved_ || CGRectContainsPoint(b, {here.x, here.y}))
    {
      return;
    }
    saved_ = CGPoint{here.x, here.y};
  }

  void ReturnCursor()
  {
    borrowed_ = std::max(0, borrowed_ - 1);
    if (borrowed_ > 0 || !saved_)
    {
      return;
    }
    CGPoint back = *saved_;
    saved_.reset();
    // Let the last event land before moving the cursor away.
    RunAfter(kReturnDelay, [this, back] {
      if (borrowed_ > 0)
      {
        return;
      }
      CGWarpMouseCursorPosition(back);
      CGAssociateMouseAndMouseCursorPosition(1);
    });
  }

  static void ActivateApp(CGPoint p)
  {
    Pool pool;
    CFArrayRef windows = CGWindowListCopyWindowInfo(
        kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements,
        kCGNullWindowID);
    if (!windows)
    {
      return;
    }
    for (CFIndex i = 0; i < CFArrayGetCount(windows); ++i)  // front to back
    {
      const auto* w =
          static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(windows, i));
      int layer = -1;
      int pid = 0;
      CGRect r;
      const auto* layer_ref =
          static_cast<CFNumberRef>(CFDictionaryGetValue(w, kCGWindowLayer));
      const auto* bounds = static_cast<CFDictionaryRef>(
          CFDictionaryGetValue(w, kCGWindowBounds));
      const auto* pid_ref =
          static_cast<CFNumberRef>(CFDictionaryGetValue(w, kCGWindowOwnerPID));
      if (!layer_ref || !bounds || !pid_ref ||
          !CFNumberGetValue(layer_ref, kCFNumberIntType, &layer) ||
          layer != 0 || !CGRectMakeWithDictionaryRepresentation(bounds, &r) ||
          !CGRectContainsPoint(r, p))
      {
        continue;
      }
      CFNumberGetValue(pid_ref, kCFNumberIntType, &pid);
      Obj app = Send(Cls("NSRunningApplication"),
                     "runningApplicationWithProcessIdentifier:", pid);
      Obj front = Send(Send(Cls("NSWorkspace"), "sharedWorkspace"),
                       "frontmostApplication");
      if (app && (!front || Send<int>(front, "processIdentifier") != pid))
      {
        Send<BOOL>(app, "activateWithOptions:", 0UL);
      }
      break;
    }
    CFRelease(windows);
  }

  bool down_ = false;
  unsigned buttons_ = 0;  // its own mouse's buttons held, a bit each
  mac::Keyboard keyboard_;
  mac::Pen pen_;
  int clicks_ = 0;
  int borrowed_ = 0;
  Clock::time_point last_down_;
  Clock::time_point last_touch_;
  CGPoint last_down_point_{};
  std::optional<CGPoint> saved_;
  struct
  {
    double x = 0;
    double y = 0;
  } remainder_;
  struct
  {
    double y = 0;
    double x = 0;
  } wheel_rest_;
};

}  // namespace

std::unique_ptr<Pointer> MacDesktop::MakePointer()
{
  return std::make_unique<MacPointer>();
}

}  // namespace spanly::platform
