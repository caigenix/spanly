// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/mac/input.hpp"

#include <IOKit/hidsystem/IOLLEvent.h>

#include <algorithm>
#include <string>
#include <vector>

#include "core/protocol/hid.hpp"

namespace spanly::mac {

namespace {

// One graphics tablet, one pen: the IDs only have to agree between the
// proximity events and the points.
constexpr int64_t kDeviceId = 0x5350;  // "SP"
constexpr int64_t kPenCapabilities =
    NX_TABLET_CAPABILITY_DEVICEIDMASK | NX_TABLET_CAPABILITY_ABSXMASK |
    NX_TABLET_CAPABILITY_ABSYMASK | NX_TABLET_CAPABILITY_BUTTONSMASK |
    NX_TABLET_CAPABILITY_TILTXMASK | NX_TABLET_CAPABILITY_TILTYMASK |
    NX_TABLET_CAPABILITY_PRESSUREMASK;

void PostEvent(CGEventRef e) {
  if (!e) return;
  CGEventPost(kCGHIDEventTap, e);
  CFRelease(e);
}

/// UTF-8 to UTF-16, for CGEventKeyboardSetUnicodeString.
std::vector<UniChar> Utf16(const std::string& s) {
  std::vector<UniChar> out;
  for (size_t i = 0; i < s.size();) {
    auto c = static_cast<unsigned char>(s[i]);
    uint32_t cp = c;
    size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    if (n > 1) cp = c & (0xFFU >> (n + 1));
    for (size_t k = 1; k < n && i + k < s.size(); ++k)
      cp = cp << 6U | (static_cast<unsigned char>(s[i + k]) & 0x3FU);
    i += n;
    if (cp >= 0x10000) {
      cp -= 0x10000;
      out.push_back(static_cast<UniChar>(0xD800 + (cp >> 10U)));
      out.push_back(static_cast<UniChar>(0xDC00 + (cp & 0x3FFU)));
    } else {
      out.push_back(static_cast<UniChar>(cp));
    }
  }
  return out;
}

}  // namespace

// MARK: Keyboard

void Keyboard::Key(uint16_t usage, bool pressed) {
  auto key = hid::ByUsage(usage);
  if (!key || key->mac == 0xFFFF) return;
  if (pressed) {
    down_.insert(usage);
  } else if (down_.erase(usage) == 0) {
    return;  // never pressed here (e.g. held before the device connected)
  }
  UpdateFlags();
  CGEventRef e = CGEventCreateKeyboardEvent(nullptr, key->mac, pressed);
  if (!e) return;
  if (hid::IsModifier(usage)) CGEventSetType(e, kCGEventFlagsChanged);
  CGEventSetFlags(e, flags_);
  PostEvent(e);
}

void Keyboard::UpdateFlags() {
  auto held = [this](uint16_t a, uint16_t b) {
    return down_.contains(a) || down_.contains(b);
  };
  flags_ = 0;
  if (held(hid::kLeftControl, hid::kRightControl))
    flags_ |= kCGEventFlagMaskControl;
  if (held(hid::kLeftShift, hid::kRightShift)) flags_ |= kCGEventFlagMaskShift;
  if (held(hid::kLeftAlt, hid::kRightAlt)) flags_ |= kCGEventFlagMaskAlternate;
  if (held(hid::kLeftGui, hid::kRightGui)) flags_ |= kCGEventFlagMaskCommand;
}

void Keyboard::Text(const std::string& utf8) {
  std::vector<UniChar> text = Utf16(utf8);
  // Apps read at most 20 characters from one event.
  for (size_t at = 0; at < text.size(); at += 20) {
    auto n = static_cast<UniCharCount>(std::min<size_t>(20, text.size() - at));
    for (bool down : {true, false}) {
      CGEventRef e = CGEventCreateKeyboardEvent(nullptr, 0, down);
      if (!e) continue;
      CGEventKeyboardSetUnicodeString(e, n, text.data() + at);
      CGEventSetFlags(e, 0);
      PostEvent(e);
    }
  }
}

void Keyboard::ReleaseAll() {
  std::vector<uint16_t> held(down_.begin(), down_.end());
  for (uint16_t usage : held) Key(usage, false);
}

// MARK: Pen

void Pen::Proximity(bool enter, bool eraser) {
  CGEventRef e = CGEventCreate(nullptr);
  if (!e) return;
  CGEventSetType(e, kCGEventTabletProximity);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventDeviceID, kDeviceId);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventSystemTabletID, 1);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventTabletID, 1);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventPointerID, 1);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventVendorPointerType,
                              0x0802);  // a pen
  CGEventSetIntegerValueField(
      e, kCGTabletProximityEventPointerType,
      eraser ? NX_TABLET_POINTER_ERASER : NX_TABLET_POINTER_PEN);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventCapabilityMask,
                              kPenCapabilities);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventEnterProximity,
                              enter ? 1 : 0);
  PostEvent(e);
  in_range_ = enter;
  eraser_ = eraser;
}

void Pen::Post(const PenEvent& pe, CGPoint p, int clicks, CGEventFlags flags) {
  if (pe.action == PenEvent::kOut) return Leave(p);
  bool eraser = (pe.buttons & PenEvent::kEraser) != 0;
  if (in_range_ && eraser != eraser_) Proximity(false, eraser_);
  if (!in_range_) Proximity(true, eraser);
  CGEventType type = kCGEventNull;
  switch (pe.action) {
    case PenEvent::kDown:
      down_ = true;
      right_ = (pe.buttons & PenEvent::kBarrel) != 0;
      type = right_ ? kCGEventRightMouseDown : kCGEventLeftMouseDown;
      break;
    case PenEvent::kMove:
      type = !down_   ? kCGEventMouseMoved
             : right_ ? kCGEventRightMouseDragged
                      : kCGEventLeftMouseDragged;
      break;
    case PenEvent::kUp:
      if (!down_) return;
      down_ = false;
      type = right_ ? kCGEventRightMouseUp : kCGEventLeftMouseUp;
      break;
    default:  // hover
      type = kCGEventMouseMoved;
  }
  CGEventRef e = CGEventCreateMouseEvent(
      nullptr, type, p, right_ ? kCGMouseButtonRight : kCGMouseButtonLeft);
  if (!e) return;
  CGEventSetIntegerValueField(e, kCGMouseEventClickState, std::max(clicks, 1));
  CGEventSetIntegerValueField(e, kCGMouseEventSubtype,
                              kCGEventMouseSubtypeTabletPoint);
  double pressure = down_ ? std::clamp(pe.pressure, 0.F, 1.F) : 0;
  CGEventSetDoubleValueField(e, kCGMouseEventPressure, pressure);
  CGEventSetDoubleValueField(e, kCGTabletEventPointPressure, pressure);
  // macOS tilt runs from -1 to 1 (90° each way).
  CGEventSetDoubleValueField(e, kCGTabletEventTiltX,
                             std::clamp(pe.tilt_x / 90.F, -1.F, 1.F));
  CGEventSetDoubleValueField(e, kCGTabletEventTiltY,
                             std::clamp(pe.tilt_y / 90.F, -1.F, 1.F));
  CGEventSetIntegerValueField(e, kCGTabletEventPointButtons, down_ ? 1 : 0);
  CGEventSetIntegerValueField(e, kCGTabletEventDeviceID, kDeviceId);
  CGEventSetFlags(e, flags);
  PostEvent(e);
}

void Pen::Leave(CGPoint p) {
  if (down_) {
    down_ = false;
    PostEvent(CGEventCreateMouseEvent(
        nullptr, right_ ? kCGEventRightMouseUp : kCGEventLeftMouseUp, p,
        right_ ? kCGMouseButtonRight : kCGMouseButtonLeft));
  }
  if (in_range_) Proximity(false, eraser_);
}

}  // namespace spanly::mac
