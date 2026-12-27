// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/windows/input.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/protocol/hid.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

namespace win
{

namespace
{

constexpr int kFeedbackDefault = 1;  // POINTER_FEEDBACK_DEFAULT

// Windows cancels a pen or touch that hasn't been updated lately, so a finger
// held still is sent again every so often.
constexpr double kRepeatSeconds = 0.05;

POINTER_INFO Info(POINTER_INPUT_TYPE type, uint32_t id, POINT at,
                  uint32_t flags)
{
  POINTER_INFO p{};
  p.pointerType = type;
  p.pointerId = id;
  p.pointerFlags = flags;
  p.ptPixelLocation = at;
  return p;
}

INPUT ScanCode(uint16_t code, bool up)
{
  constexpr unsigned kCode = 0x00FF;
  constexpr unsigned kPrefix = 0xFF00;
  constexpr unsigned kExtended = 0xE000;
  INPUT i{};
  i.type = INPUT_KEYBOARD;
  i.ki.wScan = static_cast<WORD>(code & kCode);
  i.ki.dwFlags = KEYEVENTF_SCANCODE | (up ? KEYEVENTF_KEYUP : 0) |
                 ((code & kPrefix) == kExtended ? KEYEVENTF_EXTENDEDKEY : 0);
  return i;
}

}  // namespace

SyntheticApi SyntheticApi::Find()
{
  SyntheticApi a;
  HMODULE user32 = GetModuleHandleW(L"user32.dll");
  if (!user32)
  {
    return a;
  }
  a.create = reinterpret_cast<CreateDevice>(
      GetProcAddress(user32, "CreateSyntheticPointerDevice"));
  a.inject = reinterpret_cast<InjectInput>(
      GetProcAddress(user32, "InjectSyntheticPointerInput"));
  a.destroy = reinterpret_cast<DestroyDevice>(
      GetProcAddress(user32, "DestroySyntheticPointerDevice"));
  if (!a.create || !a.inject || !a.destroy)
  {
    a = {};
  }
  return a;
}

bool SyntheticPointerAvailable()
{
  return SyntheticApi::Find().create != nullptr;
}

// MARK: Pen

SyntheticPen::SyntheticPen()
{
  if (api_.create)
  {
    device_ = api_.create(PT_PEN, 1, kFeedbackDefault);
  }
}

SyntheticPen::~SyntheticPen()
{
  if (device_)
  {
    api_.destroy(device_);
  }
}

void SyntheticPen::Post(const PenEvent& e, POINT at)
{
  if (!device_)
  {
    return;
  }
  if (e.action == PenEvent::Action::kOut)
  {
    return Leave();
  }
  at_ = at;
  last_ = e;
  uint32_t flags = POINTER_FLAG_INRANGE;
  switch (e.action)
  {
    case PenEvent::Action::kDown:
      down_ = true;
      flags |=
          POINTER_FLAG_DOWN | POINTER_FLAG_INCONTACT | POINTER_FLAG_FIRSTBUTTON;
      break;
    case PenEvent::Action::kUp:
      if (!down_)
      {
        return;
      }
      down_ = false;
      flags |= POINTER_FLAG_UP;
      break;
    case PenEvent::Action::kHover:
    case PenEvent::Action::kMove:
      flags |= POINTER_FLAG_UPDATE;
      if (down_)
      {
        flags |= POINTER_FLAG_INCONTACT | POINTER_FLAG_FIRSTBUTTON;
      }
      break;
    case PenEvent::Action::kOut:
      return;  // Leave, above
  }
  if (!in_range_)
  {
    flags |= POINTER_FLAG_NEW;
  }
  in_range_ = true;
  Inject(flags);
  // Keep it alive while it hovers or touches.
  uint64_t gen = ++generation_;
  RunAfter(kRepeatSeconds, [this, gen] { Repeat(gen); });
}

void SyntheticPen::Repeat(uint64_t generation)
{
  if (generation != generation_ || !in_range_)
  {
    return;
  }
  uint32_t flags = POINTER_FLAG_INRANGE | POINTER_FLAG_UPDATE;
  if (down_)
  {
    flags |= POINTER_FLAG_INCONTACT | POINTER_FLAG_FIRSTBUTTON;
  }
  Inject(flags);
  RunAfter(kRepeatSeconds, [this, generation] { Repeat(generation); });
}

void SyntheticPen::Inject(uint32_t flags)
{
  constexpr float kFullPressure = 1024;
  constexpr float kFlat = 90;  // degrees
  PointerTypeInfo info{};
  info.type = PT_PEN;
  POINTER_PEN_INFO& p = info.pen;
  p.pointerInfo = Info(PT_PEN, 0, at_, flags);
  bool eraser = (last_.buttons & PenEvent::kEraser) != 0;
  if ((last_.buttons & PenEvent::kBarrel) != 0)
  {
    p.penFlags |= PEN_FLAG_BARREL;
  }
  // The eraser end: "inverted" while it hovers, "eraser" while it rubs.
  if (eraser)
  {
    p.penFlags |= down_ ? PEN_FLAG_ERASER : PEN_FLAG_INVERTED;
  }
  p.penMask = PEN_MASK_PRESSURE | PEN_MASK_TILT_X | PEN_MASK_TILT_Y;
  p.pressure = down_
                   ? static_cast<UINT32>(std::lround(
                         std::clamp(last_.pressure, 0.F, 1.F) * kFullPressure))
                   : 0;
  p.tiltX =
      static_cast<INT32>(std::lround(std::clamp(last_.tilt_x, -kFlat, kFlat)));
  p.tiltY =
      static_cast<INT32>(std::lround(std::clamp(last_.tilt_y, -kFlat, kFlat)));
  api_.inject(device_, &info, 1);
}

void SyntheticPen::Leave()
{
  if (!device_ || !in_range_)
  {
    return;
  }
  ++generation_;
  if (down_)
  {
    down_ = false;
    Inject(POINTER_FLAG_INRANGE | POINTER_FLAG_UP);
  }
  in_range_ = false;
  Inject(POINTER_FLAG_UPDATE);  // without "in range": it has gone
}

// MARK: Touch

SyntheticTouch::SyntheticTouch()
{
  if (api_.create)
  {
    device_ = api_.create(PT_TOUCH, static_cast<ULONG>(kMaxTouches),
                          kFeedbackDefault);
  }
}

SyntheticTouch::~SyntheticTouch()
{
  if (device_)
  {
    api_.destroy(device_);
  }
}

void SyntheticTouch::HoldStill()
{
  for (Contact& c : contacts_)
  {
    c.flags =
        POINTER_FLAG_INRANGE | POINTER_FLAG_INCONTACT | POINTER_FLAG_UPDATE;
  }
}

void SyntheticTouch::Change(const Finger& f, POINT at)
{
  Contact* c = std::ranges::find(contacts_, f.id, &Contact::id);
  if (c == contacts_.end())
  {
    if (contacts_.size() == kMaxTouches)
    {
      return;
    }
    contacts_.push_back({.id = f.id});
    c = contacts_.end() - 1;
  }
  c->at = at;
  switch (f.action)
  {
    case Finger::Action::kDown:
      c->flags = POINTER_FLAG_DOWN | POINTER_FLAG_INRANGE |
                 POINTER_FLAG_INCONTACT | POINTER_FLAG_NEW;
      break;
    case Finger::Action::kUp:
      c->flags = POINTER_FLAG_UP;
      break;
    case Finger::Action::kCancel:
      c->flags = POINTER_FLAG_UP | POINTER_FLAG_CANCELED;
      break;
    case Finger::Action::kMove:
      break;  // HoldStill's update
  }
}

void SyntheticTouch::Send()
{
  Inject();
  InplaceVector<Contact, kMaxTouches> down;
  for (const Contact& c : contacts_)
  {
    if ((c.flags & POINTER_FLAG_UP) == 0)
    {
      down.push_back(c);
    }
  }
  contacts_ = down;
  uint64_t gen = ++generation_;
  if (!contacts_.empty())
  {
    RunAfter(kRepeatSeconds, [this, gen] { Repeat(gen); });
  }
}

void SyntheticTouch::Repeat(uint64_t generation)
{
  if (generation != generation_ || contacts_.empty())
  {
    return;
  }
  HoldStill();
  Inject();
  RunAfter(kRepeatSeconds, [this, generation] { Repeat(generation); });
}

void SyntheticTouch::Inject()
{
  // A fingertip: how far it reaches from its middle in pixels, upright, and
  // winuser.h's usual pressure.
  constexpr LONG kReach = 2;
  constexpr UINT32 kUpright = 90;
  constexpr UINT32 kPressure = 32000;
  InplaceVector<PointerTypeInfo, kMaxTouches> frame;
  for (const Contact& c : contacts_)
  {
    PointerTypeInfo info{};
    info.type = PT_TOUCH;
    POINTER_TOUCH_INFO& t = info.touch;
    uint32_t flags = c.flags;
    if (frame.empty())
    {
      flags |= POINTER_FLAG_PRIMARY;
    }
    t.pointerInfo = Info(PT_TOUCH, c.id, c.at, flags);
    t.touchMask =
        TOUCH_MASK_CONTACTAREA | TOUCH_MASK_ORIENTATION | TOUCH_MASK_PRESSURE;
    t.rcContact = {c.at.x - kReach, c.at.y - kReach, c.at.x + kReach,
                   c.at.y + kReach};
    t.orientation = kUpright;
    t.pressure = kPressure;
    frame.push_back(info);
  }
  if (!frame.empty())
  {
    api_.inject(device_, frame.data(), static_cast<UINT32>(frame.size()));
  }
}

void SyntheticTouch::CancelAll()
{
  if (contacts_.empty())
  {
    return;
  }
  for (Contact& c : contacts_)
  {
    c.flags = POINTER_FLAG_UP | POINTER_FLAG_CANCELED;
  }
  Inject();
  contacts_.clear();
  ++generation_;
}

// MARK: Keyboard

void Keyboard::Key(uint16_t usage, bool pressed)
{
  auto key = hid::ByUsage(usage);
  if (!key || key->windows == 0)
  {
    return;
  }
  if (pressed)
  {
    down_.Add(usage);
  }
  else if (!down_.Remove(usage))
  {
    return;
  }
  INPUT in = ScanCode(key->windows, !pressed);
  SendInput(1, &in, sizeof in);
}

void Keyboard::Text(const std::string& utf8)
{
  constexpr size_t kAtOnce = 64;
  InplaceVector<INPUT, kAtOnce> in;
  auto send = [&in] {
    if (!in.empty())
    {
      SendInput(static_cast<UINT>(in.size()), in.data(), sizeof(INPUT));
    }
    in.clear();
  };
  for (wchar_t unit : Wide(utf8))
  {
    if (in.size() + 2 > kAtOnce)
    {
      send();
    }
    if (unit == L'\n' || unit == L'\r')  // a new line is Enter, not a char
    {
      INPUT down{};
      down.type = INPUT_KEYBOARD;
      down.ki.wVk = VK_RETURN;
      INPUT up = down;
      up.ki.dwFlags = KEYEVENTF_KEYUP;
      in.push_back(down);
      in.push_back(up);
      continue;
    }
    for (bool up : {false, true})
    {
      INPUT i{};
      i.type = INPUT_KEYBOARD;
      i.ki.wScan = static_cast<WORD>(unit);
      i.ki.dwFlags = KEYEVENTF_UNICODE | (up ? KEYEVENTF_KEYUP : 0);
      in.push_back(i);
    }
  }
  send();
}

void Keyboard::ReleaseAll()
{
  down_.ForEach([this](uint16_t usage) { Key(usage, false); });
}

}  // namespace win

}  // namespace spanly::platform
