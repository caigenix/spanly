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
#include <bit>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>

#include "platform/mac/input.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

using mac::Cls;
using mac::Obj;
using mac::Pool;
using mac::Send;

namespace {

// kVK_ANSI_Equal, kVK_ANSI_Minus.
constexpr CGKeyCode kKeyEqual = 24, kKeyMinus = 27;
constexpr CGEventFlags kNoModifiers = 0;
// A second click this far from the first, in points, isn't a double click.
constexpr double kClickSlop = 12;
// Before the cursor goes back: the last event must land first.
constexpr double kReturnDelay = 0.05;  // seconds
constexpr unsigned kButtons = MouseEvent::kForward + 1;
// kCGMomentumScrollPhaseEnd; the others are SCROLL's phases.
constexpr int64_t kMomentumEnded = 3;

class MacPointer : public Pointer {
 public:
  void Touch(uint8_t action, float x, float y) override {
    last_touch_ = Clock::now();
    CGPoint p = ScreenPoint(x, y);
    switch (action) {
      case kTouchDown:
        BorrowCursor();
        CountClick(p);
        down_ = true;
        Mouse(kCGEventLeftMouseDown, p, kCGMouseButtonLeft);
        break;
      case kTouchMove:
        Mouse(down_ ? kCGEventLeftMouseDragged : kCGEventMouseMoved, p,
              kCGMouseButtonLeft);
        break;
      case kTouchUp:
        if (!down_) return;
        down_ = false;
        Mouse(kCGEventLeftMouseUp, p, kCGMouseButtonLeft);
        ReturnCursor();
        break;
      case kTouchLongPress:
        BorrowCursor();
        clicks_ = 1;
        Mouse(kCGEventRightMouseDown, p, kCGMouseButtonRight);
        Mouse(kCGEventRightMouseUp, p, kCGMouseButtonRight);
        ReturnCursor();
        break;
      default:
        break;
    }
  }

  void Pen(const PenEvent& e) override {
    CGPoint p = ScreenPoint(e.x, e.y);
    if (e.action == PenEvent::kDown) CountClick(p);
    pen_.Post(e, p, clicks_, keyboard_.Flags());
  }

  /// The device's own mouse: it moves the cursor for good (no borrowing).
  void Mouse(const MouseEvent& m) override {
    if (m.button > MouseEvent::kForward) return;  // not a button we know
    CGPoint p = ScreenPoint(m.x, m.y);
    // The protocol numbers buttons as macOS does: left, right, middle, ...
    unsigned button = m.button;
    auto bit = 1U << button;
    CGEventType type = kCGEventNull;
    if (m.action == MouseEvent::kDown) {
      buttons_ |= bit;
      CountClick(p);
      type = button == MouseEvent::kLeft    ? kCGEventLeftMouseDown
             : button == MouseEvent::kRight ? kCGEventRightMouseDown
                                            : kCGEventOtherMouseDown;
    } else if (m.action == MouseEvent::kUp) {
      if ((buttons_ & bit) == 0) return;
      buttons_ &= ~bit;
      type = UpEvent(button);
    } else if ((buttons_ & (1U << MouseEvent::kLeft)) != 0) {
      type = kCGEventLeftMouseDragged;
      button = MouseEvent::kLeft;
    } else if ((buttons_ & (1U << MouseEvent::kRight)) != 0) {
      type = kCGEventRightMouseDragged;
      button = MouseEvent::kRight;
    } else if (buttons_ != 0) {
      type = kCGEventOtherMouseDragged;
      button = static_cast<unsigned>(std::countr_zero(buttons_));
    } else {
      type = kCGEventMouseMoved;
    }
    Mouse(type, p, button);
  }

  /// Notches as pixels (about what a wheel notch scrolls), at (x, y).
  void Wheel(float x, float y, float dx, float dy) override {
    constexpr double kPixelsPerNotch = 40;
    // A wheel turned away from the user scrolls up (positive axis 1); axis 2
    // is positive to the left.
    double fy = dy * kPixelsPerNotch + wheel_rest_.y,
           fx = -dx * kPixelsPerNotch + wheel_rest_.x;
    auto iy = static_cast<int32_t>(std::trunc(fy)),
         ix = static_cast<int32_t>(std::trunc(fx));
    wheel_rest_ = {fy - iy, fx - ix};
    if (ix == 0 && iy == 0) return;
    CGEventRef e = CGEventCreateScrollWheelEvent2(
        nullptr, kCGScrollEventUnitPixel, 2, iy, ix, 0);
    if (!e) return;
    CGEventSetLocation(e, ScreenPoint(x, y));
    CGEventSetFlags(e, keyboard_.Flags());
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
  }

  void Key(uint16_t usage, bool pressed) override {
    keyboard_.Key(usage, pressed);
  }

  void Text(const std::string& utf8) override { mac::Keyboard::Text(utf8); }

  void ReleaseAll() override {
    keyboard_.ReleaseAll();
    CGPoint here{CursorLocation().x, CursorLocation().y};
    pen_.Leave(here);
    for (unsigned b = 0; b < kButtons; ++b)
      if ((buttons_ & (1U << b)) != 0) Mouse(UpEvent(b), here, b);
    buttons_ = 0;
    if (down_) {
      down_ = false;
      Mouse(kCGEventLeftMouseUp, here, kCGMouseButtonLeft);
    }
  }

  /// Deltas are fractions of the device view, positive when the
  /// fingers move right/down.
  void Scroll(uint8_t kind, uint8_t phase, bool, float x, float y, float dx,
              float dy) override {
    last_touch_ = Clock::now();
    if (kind == kScrollFingers && phase == kScrollBegan) remainder_ = {0, 0};
    CGRect b = CGDisplayBounds(display);
    // Content follows the fingers, like a trackpad with natural scrolling.
    double fx = static_cast<double>(dx) * b.size.width + remainder_.x;
    double fy = static_cast<double>(dy) * b.size.height + remainder_.y;
    auto ix = static_cast<int32_t>(std::trunc(fx)),
         iy = static_cast<int32_t>(std::trunc(fy));
    remainder_ = {fx - ix, fy - iy};
    CGEventRef e = CGEventCreateScrollWheelEvent2(
        nullptr, kCGScrollEventUnitPixel, 2, iy, ix, 0);
    if (!e) return;
    CGEventSetIntegerValueField(e, kCGScrollWheelEventIsContinuous, 1);
    if (kind == kScrollFingers) {
      CGEventSetIntegerValueField(e, kCGScrollWheelEventScrollPhase, phase);
    } else {
      CGEventSetIntegerValueField(
          e, kCGScrollWheelEventMomentumPhase,
          phase == kScrollEnded ? kMomentumEnded : phase);
    }
    // Aim it at the fingers without moving the cursor: scroll events are routed
    // by location.
    CGEventSetLocation(e, ScreenPoint(x, y));
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
  }

  /// Pinch steps: Cmd+= (in) or Cmd+- (out), to the app whose window is under
  /// the fingers.
  void Zoom(int8_t direction, float x, float y) override {
    ActivateApp(ScreenPoint(x, y));
    CGKeyCode key = direction > 0 ? kKeyEqual : kKeyMinus;
    for (bool down : {true, false}) {
      // The key, then whether it goes down.
      // NOLINTNEXTLINE(readability-suspicious-call-argument)
      CGEventRef e = CGEventCreateKeyboardEvent(nullptr, key, down);
      if (!e) continue;
      CGEventSetFlags(e, kCGEventFlagMaskCommand);
      CGEventPost(kCGHIDEventTap, e);
      CFRelease(e);
    }
  }

  bool TouchActive() const override {
    return borrowed_ > 0 || Clock::now() - last_touch_ < kTouchLinger;
  }

 private:
  CGPoint ScreenPoint(float x, float y) const {
    CGRect b = CGDisplayBounds(display);
    return {b.origin.x + x * b.size.width, b.origin.y + y * b.size.height};
  }

  void CountClick(CGPoint p) {
    auto now = Clock::now();
    bool near = std::hypot(p.x - last_down_point_.x, p.y - last_down_point_.y) <
                kClickSlop;
    auto interval = std::chrono::duration<double>(
        Send<double>(Cls("NSEvent"), "doubleClickInterval"));
    clicks_ = now - last_down_ < interval && near ? clicks_ + 1 : 1;
    last_down_ = now;
    last_down_point_ = p;
  }

  static CGEventType UpEvent(unsigned button) {
    return button == MouseEvent::kLeft    ? kCGEventLeftMouseUp
           : button == MouseEvent::kRight ? kCGEventRightMouseUp
                                          : kCGEventOtherMouseUp;
  }

  /// `button`: MouseEvent's, which are macOS's own numbers.
  void Mouse(CGEventType type, CGPoint p, unsigned button) const {
    // CGMouseButton names only the first three; the rest go by number.
    CGEventRef e = CGEventCreateMouseEvent(
        nullptr, type, p,
        button == MouseEvent::kLeft    ? kCGMouseButtonLeft
        : button == MouseEvent::kRight ? kCGMouseButtonRight
                                       : kCGMouseButtonCenter);
    if (!e) return;
    if (button > MouseEvent::kMiddle)
      CGEventSetIntegerValueField(e, kCGMouseEventButtonNumber, button);
    CGEventSetIntegerValueField(e, kCGMouseEventClickState,
                                std::max(clicks_, 1));
    // E.g. Command held on the device's keyboard while tapping.
    if (keyboard_.Flags() != kNoModifiers)
      CGEventSetFlags(e, keyboard_.Flags());
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
  }

  void BorrowCursor() {
    ++borrowed_;
    CGRect b = CGDisplayBounds(display);
    Point here = CursorLocation();
    if (!restore_cursor || saved_ || CGRectContainsPoint(b, {here.x, here.y}))
      return;
    saved_ = CGPoint{here.x, here.y};
  }

  void ReturnCursor() {
    borrowed_ = std::max(0, borrowed_ - 1);
    if (borrowed_ > 0 || !saved_) return;
    CGPoint back = *saved_;
    saved_.reset();
    // Let the last event land before moving the cursor away.
    RunAfter(kReturnDelay, [this, back] {
      if (borrowed_ > 0) return;
      CGWarpMouseCursorPosition(back);
      CGAssociateMouseAndMouseCursorPosition(1);
    });
  }

  static void ActivateApp(CGPoint p) {
    Pool pool;
    CFArrayRef windows = CGWindowListCopyWindowInfo(
        kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements,
        kCGNullWindowID);
    if (!windows) return;
    for (CFIndex i = 0; i < CFArrayGetCount(windows); ++i) {  // front to back
      const auto* w =
          static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(windows, i));
      int layer = -1, pid = 0;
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
          !CGRectContainsPoint(r, p)) {
        continue;
      }
      CFNumberGetValue(pid_ref, kCFNumberIntType, &pid);
      Obj app = Send(Cls("NSRunningApplication"),
                     "runningApplicationWithProcessIdentifier:", pid);
      Obj front = Send(Send(Cls("NSWorkspace"), "sharedWorkspace"),
                       "frontmostApplication");
      if (app && (!front || Send<int>(front, "processIdentifier") != pid))
        Send<BOOL>(app, "activateWithOptions:", 0UL);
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
  Clock::time_point last_down_, last_touch_;
  CGPoint last_down_point_{};
  std::optional<CGPoint> saved_;
  struct {
    double x = 0, y = 0;
  } remainder_;
  struct {
    double y = 0, x = 0;
  } wheel_rest_;
};

}  // namespace

std::unique_ptr<Pointer> Pointer::Create() {
  return std::make_unique<MacPointer>();
}

}  // namespace spanly::platform
