// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_CHOICES_HPP_
#define CORE_PROTOCOL_CHOICES_HPP_
// The messages' fields with a fixed set of choices, each an enum class with the
// numbers docs/PROTOCOL.md gives (the pen's, the mouse's, a finger's and the
// keyboard's are with their events, in protocol.hpp). Known() says whether a
// number that came over the network is one of them (FieldReader::Choice): a
// message with any other is ignored.

#include <cstdint>

namespace spanly
{

/// TOUCH and REMOTE_POINTER actions. A long press is a right click on the
/// computer.
enum class TouchAction : uint8_t
{
  kDown = 0,
  kMove = 1,
  kUp = 2,
  kLongPress = 3
};
constexpr bool Known(TouchAction a)
{
  switch (a)
  {
    case TouchAction::kDown:
    case TouchAction::kMove:
    case TouchAction::kUp:
    case TouchAction::kLongPress:
      return true;
  }
  return false;
}

/// SCROLL's kind: the fingers, or the momentum after they lift.
enum class ScrollKind : uint8_t
{
  kFingers = 0,
  kMomentum = 1
};
constexpr bool Known(ScrollKind k)
{
  switch (k)
  {
    case ScrollKind::kFingers:
    case ScrollKind::kMomentum:
      return true;
  }
  return false;
}

/// SCROLL's phase, numbered as macOS does.
enum class ScrollPhase : uint8_t
{
  kBegan = 1,
  kChanged = 2,
  kEnded = 4
};
constexpr bool Known(ScrollPhase p)
{
  switch (p)
  {
    case ScrollPhase::kBegan:
    case ScrollPhase::kChanged:
    case ScrollPhase::kEnded:
      return true;
  }
  return false;
}

/// ZOOM: one step of a pinch, closer or further away.
enum class ZoomStep : int8_t
{
  kOut = -1,
  kIn = 1
};
constexpr bool Known(ZoomStep s)
{
  switch (s)
  {
    case ZoomStep::kOut:
    case ZoomStep::kIn:
      return true;
  }
  return false;
}

/// SHARE_STATUS: the device's screen isn't shown any more, is, or won't be.
enum class ShareState : uint8_t
{
  kStopped = 0,
  kOn = 1,
  kDeclined = 2
};
constexpr bool Known(ShareState s)
{
  switch (s)
  {
    case ShareState::kStopped:
    case ShareState::kOn:
    case ShareState::kDeclined:
      return true;
  }
  return false;
}

/// MODE and SET_MODE: a display of its own, or the computer's main one.
enum class Mode : uint8_t
{
  kExtend = 0,
  kMirror = 1
};
constexpr bool Known(Mode m)
{
  switch (m)
  {
    case Mode::kExtend:
    case Mode::kMirror:
      return true;
  }
  return false;
}

/// DISPLAY_OPTIONS' resolution: automatic, sharpest or lightest.
enum class Quality : uint8_t
{
  kAuto = 0,
  kRetina = 1,
  kStandard = 2
};
constexpr bool Known(Quality q)
{
  switch (q)
  {
    case Quality::kAuto:
    case Quality::kRetina:
    case Quality::kStandard:
      return true;
  }
  return false;
}

}  // namespace spanly

#endif  // CORE_PROTOCOL_CHOICES_HPP_
