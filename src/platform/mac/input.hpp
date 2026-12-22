// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_MAC_INPUT_HPP_
#define PLATFORM_MAC_INPUT_HPP_
// The device's keyboard and pen on macOS, for MacPointer (pointer.cpp). Main
// thread only.

#include <ApplicationServices/ApplicationServices.h>

#include <cstdint>
#include <set>
#include <string>

#include "core/protocol/protocol.hpp"

namespace spanly::mac {

/// Keys by HID usage, as the Mac's own keyboard would send them. macOS keeps
/// no modifier state for posted events, so this does: every key, click and
/// wheel it posts carries the modifiers held.
class Keyboard {
 public:
  void Key(uint16_t usage, bool pressed);
  /// Types text as it is, whatever the keyboard layout (an on-screen keyboard).
  static void Text(const std::string& utf8);
  CGEventFlags Flags() const { return flags_; }
  void ReleaseAll();

 private:
  void UpdateFlags();
  std::set<uint16_t> down_;  // usages held
  CGEventFlags flags_ = 0;
};

/// A pen as a graphics tablet: proximity events when it comes into range and
/// leaves (drawing apps look for them before they read pressure), then
/// tablet-point mouse events with pressure, tilt and the barrel button.
class Pen {
 public:
  /// Posts `e` at `p`; `clicks`: the click count for a press; `flags`: the
  /// modifiers held.
  void Post(const PenEvent& e, CGPoint p, int clicks, CGEventFlags flags);
  bool Down() const { return down_; }
  /// It left (or the device went away): out of proximity, button up.
  void Leave(CGPoint p);

 private:
  void Proximity(bool enter, bool eraser);
  bool in_range_ = false;
  bool eraser_ = false;
  bool down_ = false;
  bool right_ = false;  // the press was the barrel button's
};

}  // namespace spanly::mac

#endif  // PLATFORM_MAC_INPUT_HPP_
