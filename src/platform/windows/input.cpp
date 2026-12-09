// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/windows/input.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "core/hid.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform {

namespace win {

namespace {

// The synthetic pointer API (Windows 10 1809). The SDK declares it only for
// NTDDI_WIN10_RS5 builds, and Spanly still starts on older Windows 10, so it is
// looked up at run time with its types spelled out here as winuser.h has them.
struct PointerTypeInfo {
  POINTER_INPUT_TYPE type;
  union {
    POINTER_TOUCH_INFO touch;
    POINTER_PEN_INFO pen;
  };
};
constexpr int kFeedbackDefault = 1;  // POINTER_FEEDBACK_DEFAULT
// Function pointer types, not casts.
using CreateDevice = HANDLE(WINAPI*)(POINTER_INPUT_TYPE, ULONG, int);  // NOLINT
using InjectInput = BOOL(WINAPI*)(HANDLE, const PointerTypeInfo*,
                                  UINT32);    // NOLINT
using DestroyDevice = void(WINAPI*)(HANDLE);  // NOLINT

struct Api {
  CreateDevice create = nullptr;
  InjectInput inject = nullptr;
  DestroyDevice destroy = nullptr;
};

const Api& Synthetic() {
  static const Api api = [] {
    Api a;
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) return a;
    a.create = reinterpret_cast<CreateDevice>(
        GetProcAddress(user32, "CreateSyntheticPointerDevice"));
    a.inject = reinterpret_cast<InjectInput>(
        GetProcAddress(user32, "InjectSyntheticPointerInput"));
    a.destroy = reinterpret_cast<DestroyDevice>(
        GetProcAddress(user32, "DestroySyntheticPointerDevice"));
    if (!a.create || !a.inject || !a.destroy) a = {};
    return a;
  }();
  return api;
}

// Windows cancels a pen or touch that hasn't been updated lately, so a finger
// held still is sent again every so often.
constexpr double kRepeatSeconds = 0.05;

POINTER_INFO Info(POINTER_INPUT_TYPE type, uint32_t id, POINT at,
                  uint32_t flags) {
  POINTER_INFO p{};
  p.pointerType = type;
  p.pointerId = id;
  p.pointerFlags = flags;
  p.ptPixelLocation = at;
  return p;
}

void SendInputs(std::vector<INPUT> in) {
  SendInput(static_cast<UINT>(in.size()), in.data(), sizeof(INPUT));
}

INPUT ScanCode(uint16_t code, bool up) {
  INPUT i{};
  i.type = INPUT_KEYBOARD;
  i.ki.wScan = static_cast<WORD>(code & 0xFFU);
  i.ki.dwFlags = KEYEVENTF_SCANCODE | (up ? KEYEVENTF_KEYUP : 0) |
                 ((code & 0xFF00U) == 0xE000U ? KEYEVENTF_EXTENDEDKEY : 0);
  return i;
}

}  // namespace

bool SyntheticPointerAvailable() { return Synthetic().create != nullptr; }

// MARK: Pen

SyntheticPen::SyntheticPen() {
  if (const Api& api = Synthetic(); api.create)
    device_ = api.create(PT_PEN, 1, kFeedbackDefault);
}

SyntheticPen::~SyntheticPen() {
  if (device_) Synthetic().destroy(device_);
}

void SyntheticPen::Post(const PenEvent& e, POINT at) {
  if (!device_) return;
  if (e.action == PenEvent::kOut) return Leave();
  at_ = at;
  last_ = e;
  uint32_t flags = POINTER_FLAG_INRANGE;
  switch (e.action) {
    case PenEvent::kDown:
      down_ = true;
      flags |=
          POINTER_FLAG_DOWN | POINTER_FLAG_INCONTACT | POINTER_FLAG_FIRSTBUTTON;
      break;
    case PenEvent::kUp:
      if (!down_) return;
      down_ = false;
      flags |= POINTER_FLAG_UP;
      break;
    default:  // hover, move
      flags |= POINTER_FLAG_UPDATE;
      if (down_) flags |= POINTER_FLAG_INCONTACT | POINTER_FLAG_FIRSTBUTTON;
  }
  if (!in_range_) flags |= POINTER_FLAG_NEW;
  in_range_ = true;
  Inject(flags);
  // Keep it alive while it hovers or touches.
  uint64_t gen = ++generation_;
  RunAfter(kRepeatSeconds, [this, gen] { Repeat(gen); });
}

void SyntheticPen::Repeat(uint64_t generation) {
  if (generation != generation_ || !in_range_) return;
  uint32_t flags = POINTER_FLAG_INRANGE | POINTER_FLAG_UPDATE;
  if (down_) flags |= POINTER_FLAG_INCONTACT | POINTER_FLAG_FIRSTBUTTON;
  Inject(flags);
  RunAfter(kRepeatSeconds, [this, generation] { Repeat(generation); });
}

void SyntheticPen::Inject(uint32_t flags) {
  PointerTypeInfo info{};
  info.type = PT_PEN;
  POINTER_PEN_INFO& p = info.pen;
  p.pointerInfo = Info(PT_PEN, 0, at_, flags);
  bool eraser = (last_.buttons & PenEvent::kEraser) != 0;
  if ((last_.buttons & PenEvent::kBarrel) != 0) p.penFlags |= PEN_FLAG_BARREL;
  // The eraser end: "inverted" while it hovers, "eraser" while it rubs.
  if (eraser) p.penFlags |= down_ ? PEN_FLAG_ERASER : PEN_FLAG_INVERTED;
  p.penMask = PEN_MASK_PRESSURE | PEN_MASK_TILT_X | PEN_MASK_TILT_Y;
  p.pressure = down_ ? static_cast<UINT32>(std::lround(
                           std::clamp(last_.pressure, 0.F, 1.F) * 1024))
                     : 0;
  p.tiltX =
      static_cast<INT32>(std::lround(std::clamp(last_.tilt_x, -90.F, 90.F)));
  p.tiltY =
      static_cast<INT32>(std::lround(std::clamp(last_.tilt_y, -90.F, 90.F)));
  Synthetic().inject(device_, &info, 1);
}

void SyntheticPen::Leave() {
  if (!device_ || !in_range_) return;
  ++generation_;
  if (down_) {
    down_ = false;
    Inject(POINTER_FLAG_INRANGE | POINTER_FLAG_UP);
  }
  in_range_ = false;
  Inject(POINTER_FLAG_UPDATE);  // without "in range": it has gone
}

// MARK: Touch

SyntheticTouch::SyntheticTouch() {
  if (const Api& api = Synthetic(); api.create)
    device_ =
        api.create(PT_TOUCH, static_cast<ULONG>(kMaxTouches), kFeedbackDefault);
}

SyntheticTouch::~SyntheticTouch() {
  if (device_) Synthetic().destroy(device_);
}

void SyntheticTouch::Post(
    const std::vector<std::pair<Finger, POINT>>& changed) {
  if (!device_) return;
  // Fingers that didn't change are still down: an update each.
  for (auto& entry : contacts_)
    entry.second.flags =
        POINTER_FLAG_INRANGE | POINTER_FLAG_INCONTACT | POINTER_FLAG_UPDATE;
  for (const auto& [f, at] : changed) {
    Contact& c = contacts_[f.id];
    c.at = at;
    switch (f.action) {
      case Finger::kDown:
        c.flags = POINTER_FLAG_DOWN | POINTER_FLAG_INRANGE |
                  POINTER_FLAG_INCONTACT | POINTER_FLAG_NEW;
        break;
      case Finger::kUp:
        c.flags = POINTER_FLAG_UP;
        break;
      case Finger::kCancel:
        c.flags = POINTER_FLAG_UP | POINTER_FLAG_CANCELED;
        break;
      default:
        break;  // a move: the update above
    }
  }
  Inject();
  std::erase_if(contacts_, [](const auto& entry) {
    return (entry.second.flags & POINTER_FLAG_UP) != 0;
  });
  uint64_t gen = ++generation_;
  if (!contacts_.empty())
    RunAfter(kRepeatSeconds, [this, gen] { Repeat(gen); });
}

void SyntheticTouch::Repeat(uint64_t generation) {
  if (generation != generation_ || contacts_.empty()) return;
  for (auto& entry : contacts_)
    entry.second.flags =
        POINTER_FLAG_INRANGE | POINTER_FLAG_INCONTACT | POINTER_FLAG_UPDATE;
  Inject();
  RunAfter(kRepeatSeconds, [this, generation] { Repeat(generation); });
}

void SyntheticTouch::Inject() {
  std::vector<PointerTypeInfo> frame;
  frame.reserve(contacts_.size());
  bool primary = true;
  for (const auto& [id, c] : contacts_) {
    PointerTypeInfo info{};
    info.type = PT_TOUCH;
    POINTER_TOUCH_INFO& t = info.touch;
    uint32_t flags = c.flags;
    if (primary) flags |= POINTER_FLAG_PRIMARY;
    primary = false;
    t.pointerInfo = Info(PT_TOUCH, id, c.at, flags);
    t.touchMask =
        TOUCH_MASK_CONTACTAREA | TOUCH_MASK_ORIENTATION | TOUCH_MASK_PRESSURE;
    t.rcContact = {c.at.x - 2, c.at.y - 2, c.at.x + 2, c.at.y + 2};
    t.orientation = 90;
    t.pressure = 32000;
    frame.push_back(info);
  }
  if (!frame.empty())
    Synthetic().inject(device_, frame.data(),
                       static_cast<UINT32>(frame.size()));
}

void SyntheticTouch::CancelAll() {
  if (contacts_.empty()) return;
  for (auto& entry : contacts_)
    entry.second.flags = POINTER_FLAG_UP | POINTER_FLAG_CANCELED;
  Inject();
  contacts_.clear();
  ++generation_;
}

// MARK: Keyboard

void Keyboard::Key(uint16_t usage, bool pressed) {
  auto key = hid::ByUsage(usage);
  if (!key || key->windows == 0) return;
  if (pressed) {
    down_.insert(usage);
  } else if (down_.erase(usage) == 0) {
    return;
  }
  SendInputs({ScanCode(key->windows, !pressed)});
}

void Keyboard::Text(const std::string& utf8) {
  std::vector<INPUT> in;
  for (wchar_t unit : Wide(utf8)) {
    if (unit == L'\n' || unit == L'\r') {  // a new line is Enter, not a char
      INPUT down{};
      down.type = INPUT_KEYBOARD;
      down.ki.wVk = VK_RETURN;
      INPUT up = down;
      up.ki.dwFlags = KEYEVENTF_KEYUP;
      in.push_back(down);
      in.push_back(up);
      continue;
    }
    for (bool up : {false, true}) {
      INPUT i{};
      i.type = INPUT_KEYBOARD;
      i.ki.wScan = static_cast<WORD>(unit);
      i.ki.dwFlags = KEYEVENTF_UNICODE | (up ? KEYEVENTF_KEYUP : 0);
      in.push_back(i);
    }
  }
  if (!in.empty()) SendInputs(std::move(in));
}

void Keyboard::ReleaseAll() {
  std::vector<uint16_t> held(down_.begin(), down_.end());
  for (uint16_t usage : held) Key(usage, false);
}

}  // namespace win

}  // namespace spanly::platform
