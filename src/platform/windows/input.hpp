// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_INPUT_HPP_
#define PLATFORM_WINDOWS_INPUT_HPP_
// Pen and touch as Windows' own (synthetic pointer devices, Windows 10 1809
// and later), and the device's keyboard, for WinPointer (pointer.cpp). Main
// thread only.

#include <windows.h>

#include <cstdint>
#include <span>
#include <string>

#include "core/inplace_vector.hpp"
#include "core/protocol/hid.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly::platform::win
{

/// The synthetic pointer API (Windows 10 1809), found in user32 at run time:
/// the SDK declares it only for NTDDI_WIN10_RS5 builds, and Spanly still starts
/// on older Windows 10. Its types are spelled out as winuser.h has them.
struct PointerTypeInfo
{
  POINTER_INPUT_TYPE type;
  union
  {
    POINTER_TOUCH_INFO touch;
    POINTER_PEN_INFO pen;
  };
};
struct SyntheticApi
{
  // Function pointer types, not casts.
  using CreateDevice = HANDLE(WINAPI*)(POINTER_INPUT_TYPE, ULONG,  // NOLINT
                                       int);
  using InjectInput = BOOL(WINAPI*)(HANDLE, const PointerTypeInfo*,  // NOLINT
                                    UINT32);
  using DestroyDevice = void(WINAPI*)(HANDLE);  // NOLINT
  /// All three, or none (before Windows 10 1809).
  static SyntheticApi Find();
  CreateDevice create = nullptr;
  InjectInput inject = nullptr;
  DestroyDevice destroy = nullptr;
};

/// A pen with pressure, tilt, barrel button and eraser: Windows Ink, drawing
/// apps and handwriting see a real pen.
class SyntheticPen
{
 public:
  SyntheticPen();
  ~SyntheticPen();
  SyntheticPen(const SyntheticPen&) = delete;
  SyntheticPen& operator=(const SyntheticPen&) = delete;
  bool Ready() const { return device_ != nullptr; }
  /// `at`: the point in screen pixels.
  void Post(const PenEvent& e, POINT at);
  /// Out of range (or the device left): lifts it first if it is down.
  void Leave();

 private:
  void Inject(uint32_t flags);
  SyntheticApi api_ = SyntheticApi::Find();  // kept as long as the pen
  HANDLE device_ = nullptr;
  POINT at_{};
  PenEvent last_;
  bool in_range_ = false;
  bool down_ = false;
  uint64_t generation_ = 0;  // repeats stop when this changes
  void Repeat(uint64_t generation);
};

/// Up to ten fingers as real touches: Windows' own pinch, pan, edge swipes and
/// touch keyboard work.
class SyntheticTouch
{
 public:
  SyntheticTouch();
  ~SyntheticTouch();
  SyntheticTouch(const SyntheticTouch&) = delete;
  SyntheticTouch& operator=(const SyntheticTouch&) = delete;
  bool Ready() const { return device_ != nullptr; }
  /// The fingers that changed; `at` gives each one's screen pixel. Every finger
  /// still touching goes out in each frame, as Windows wants.
  template <class Where>
  void Post(std::span<const Finger> changed, Where at)
  {
    if (!device_)
    {
      return;
    }
    HoldStill();
    for (const Finger& f : changed)
    {
      Change(f, at(f));
    }
    Send();
  }
  void CancelAll();

 private:
  struct Contact
  {
    uint8_t id = 0;  // the finger's
    POINT at{};
    uint32_t flags = 0;
  };
  /// Every finger down: an update each.
  void HoldStill();
  void Change(const Finger& f, POINT at);
  void Send();
  void Inject();
  void Repeat(uint64_t generation);
  SyntheticApi api_ = SyntheticApi::Find();  // kept as long as the device
  HANDLE device_ = nullptr;
  InplaceVector<Contact, kMaxTouches> contacts_;
  uint64_t generation_ = 0;
};

/// Keys by HID usage (scan codes, so the PC's own layout applies), and text as
/// it is. Windows keeps the modifier state itself.
class Keyboard
{
 public:
  void Key(uint16_t usage, bool pressed);
  static void Text(const std::string& utf8);
  void ReleaseAll();

 private:
  hid::KeySet down_;
};

}  // namespace spanly::platform::win

#endif  // PLATFORM_WINDOWS_INPUT_HPP_
