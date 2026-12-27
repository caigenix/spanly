// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/mac/input.hpp"

#include <IOKit/hidsystem/IOLLEvent.h>

#include <algorithm>
#include <string>
#include <string_view>

#include "core/inplace_vector.hpp"
#include "core/protocol/hid.hpp"
#include "core/utf8.hpp"

namespace spanly::mac
{

namespace
{

// One graphics tablet, one pen: the IDs only have to agree between the
// proximity events and the points.
constexpr int64_t kDeviceId = 0x5350;       // "SP"
constexpr int64_t kPenVendorType = 0x0802;  // Wacom's number for a pen
constexpr int64_t kPenCapabilities =
    NX_TABLET_CAPABILITY_DEVICEIDMASK | NX_TABLET_CAPABILITY_ABSXMASK |
    NX_TABLET_CAPABILITY_ABSYMASK | NX_TABLET_CAPABILITY_BUTTONSMASK |
    NX_TABLET_CAPABILITY_TILTXMASK | NX_TABLET_CAPABILITY_TILTYMASK |
    NX_TABLET_CAPABILITY_PRESSUREMASK;

void PostEvent(CGEventRef e)
{
  if (!e)
  {
    return;
  }
  CGEventPost(kCGHIDEventTap, e);
  CFRelease(e);
}

// Apps read at most this many characters (UTF-16 units) from one event.
constexpr size_t kMaxTyped = 20;
using TypedText = InplaceVector<UniChar, kMaxTyped>;

/// Up to an event's worth off the front of UTF-8 `text`.
TypedText NextTyped(std::string_view& text)
{
  // UTF-16 writes characters past the first 65536 as two units.
  constexpr uint32_t kFirstPair = 0x10000;
  constexpr uint32_t kHigh = 0xD800;
  constexpr uint32_t kLow = 0xDC00;
  constexpr unsigned kHalfBits = 10;
  TypedText out;
  while (!text.empty() && out.size() + 2 <= kMaxTyped)
  {
    uint32_t c = NextCodePoint(text);
    if (c < kFirstPair)
    {
      out.push_back(static_cast<UniChar>(c));
      continue;
    }
    c -= kFirstPair;
    out.push_back(static_cast<UniChar>(kHigh + (c >> kHalfBits)));
    out.push_back(static_cast<UniChar>(kLow + (c & ((1U << kHalfBits) - 1))));
  }
  return out;
}

}  // namespace

// MARK: Keyboard

void Keyboard::Key(uint16_t usage, bool pressed)
{
  auto key = hid::ByUsage(usage);
  if (!key || key->mac == hid::kNoMac)
  {
    return;
  }
  if (pressed)
  {
    down_.Add(usage);
  }
  else if (!down_.Remove(usage))
  {
    return;  // never pressed here (e.g. held before the device connected)
  }
  UpdateFlags();
  CGEventRef e = CGEventCreateKeyboardEvent(nullptr, key->mac, pressed);
  if (!e)
  {
    return;
  }
  if (hid::IsModifier(usage))
  {
    CGEventSetType(e, kCGEventFlagsChanged);
  }
  CGEventSetFlags(e, flags_);
  PostEvent(e);
}

void Keyboard::UpdateFlags()
{
  auto held = [this](uint16_t a, uint16_t b) {
    return down_.Contains(a) || down_.Contains(b);
  };
  flags_ = 0;
  if (held(hid::kLeftControl, hid::kRightControl))
  {
    flags_ |= kCGEventFlagMaskControl;
  }
  if (held(hid::kLeftShift, hid::kRightShift))
  {
    flags_ |= kCGEventFlagMaskShift;
  }
  if (held(hid::kLeftAlt, hid::kRightAlt))
  {
    flags_ |= kCGEventFlagMaskAlternate;
  }
  if (held(hid::kLeftGui, hid::kRightGui))
  {
    flags_ |= kCGEventFlagMaskCommand;
  }
}

void Keyboard::Text(const std::string& utf8)
{
  for (std::string_view left = utf8; !left.empty();)
  {
    TypedText text = NextTyped(left);
    for (bool down : {true, false})
    {
      CGEventRef e = CGEventCreateKeyboardEvent(nullptr, 0, down);
      if (!e)
      {
        continue;
      }
      CGEventKeyboardSetUnicodeString(e, text.size(), text.data());
      CGEventSetFlags(e, 0);
      PostEvent(e);
    }
  }
}

void Keyboard::ReleaseAll()
{
  down_.ForEach([this](uint16_t usage) { Key(usage, false); });
}

// MARK: Pen

void Pen::Proximity(bool enter, bool eraser)
{
  CGEventRef e = CGEventCreate(nullptr);
  if (!e)
  {
    return;
  }
  CGEventSetType(e, kCGEventTabletProximity);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventDeviceID, kDeviceId);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventSystemTabletID, 1);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventTabletID, 1);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventPointerID, 1);
  CGEventSetIntegerValueField(e, kCGTabletProximityEventVendorPointerType,
                              kPenVendorType);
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

void Pen::Post(const PenEvent& pe, CGPoint p, int clicks, CGEventFlags flags)
{
  if (pe.action == PenEvent::Action::kOut)
  {
    return Leave(p);
  }
  bool eraser = (pe.buttons & PenEvent::kEraser) != 0;
  if (in_range_ && eraser != eraser_)
  {
    Proximity(false, eraser_);
  }
  if (!in_range_)
  {
    Proximity(true, eraser);
  }
  CGEventType type = kCGEventNull;
  switch (pe.action)
  {
    case PenEvent::Action::kDown:
      down_ = true;
      right_ = (pe.buttons & PenEvent::kBarrel) != 0;
      type = right_ ? kCGEventRightMouseDown : kCGEventLeftMouseDown;
      break;
    case PenEvent::Action::kMove:
      type = !down_   ? kCGEventMouseMoved
             : right_ ? kCGEventRightMouseDragged
                      : kCGEventLeftMouseDragged;
      break;
    case PenEvent::Action::kUp:
      if (!down_)
      {
        return;
      }
      down_ = false;
      type = right_ ? kCGEventRightMouseUp : kCGEventLeftMouseUp;
      break;
    case PenEvent::Action::kHover:
      type = kCGEventMouseMoved;
      break;
    case PenEvent::Action::kOut:
      return;  // Leave, above
  }
  CGEventRef e = CGEventCreateMouseEvent(
      nullptr, type, p, right_ ? kCGMouseButtonRight : kCGMouseButtonLeft);
  if (!e)
  {
    return;
  }
  CGEventSetIntegerValueField(e, kCGMouseEventClickState, std::max(clicks, 1));
  CGEventSetIntegerValueField(e, kCGMouseEventSubtype,
                              kCGEventMouseSubtypeTabletPoint);
  double pressure = down_ ? std::clamp(pe.pressure, 0.F, 1.F) : 0;
  CGEventSetDoubleValueField(e, kCGMouseEventPressure, pressure);
  CGEventSetDoubleValueField(e, kCGTabletEventPointPressure, pressure);
  // macOS tilt runs from -1 to 1, that far each way.
  constexpr float kFlat = 90;  // degrees
  CGEventSetDoubleValueField(e, kCGTabletEventTiltX,
                             std::clamp(pe.tilt_x / kFlat, -1.F, 1.F));
  CGEventSetDoubleValueField(e, kCGTabletEventTiltY,
                             std::clamp(pe.tilt_y / kFlat, -1.F, 1.F));
  CGEventSetIntegerValueField(e, kCGTabletEventPointButtons, down_ ? 1 : 0);
  CGEventSetIntegerValueField(e, kCGTabletEventDeviceID, kDeviceId);
  CGEventSetFlags(e, flags);
  PostEvent(e);
}

void Pen::Leave(CGPoint p)
{
  if (down_)
  {
    down_ = false;
    PostEvent(CGEventCreateMouseEvent(
        nullptr, right_ ? kCGEventRightMouseUp : kCGEventLeftMouseUp, p,
        right_ ? kCGMouseButtonRight : kCGMouseButtonLeft));
  }
  if (in_range_)
  {
    Proximity(false, eraser_);
  }
}

}  // namespace spanly::mac
