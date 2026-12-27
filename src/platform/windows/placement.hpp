// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_PLACEMENT_HPP_
#define PLATFORM_WINDOWS_PLACEMENT_HPP_
// Where a device's display goes on the Windows desktop.

#include <windows.h>

#include <optional>

#include "platform/platform.hpp"

namespace spanly::platform::win
{

/// The top left corner of a display of `w` by `h` pixels put beside `taken`,
/// what the other displays cover; none when it stays where it is.
inline std::optional<POINT> Beside(const RECT& taken, Placement position,
                                   LONG w, LONG h)
{
  switch (position)
  {
    case Placement::kRight:
      return POINT{taken.right, 0};
    case Placement::kLeft:
      return POINT{taken.left - w, 0};
    case Placement::kAbove:
      return POINT{0, taken.top - h};
    case Placement::kBelow:
      return POINT{0, taken.bottom};
    case Placement::kKeep:
      break;
  }
  return std::nullopt;
}

}  // namespace spanly::platform::win

#endif  // PLATFORM_WINDOWS_PLACEMENT_HPP_
