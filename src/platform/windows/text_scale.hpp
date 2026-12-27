// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_TEXT_SCALE_HPP_
#define PLATFORM_WINDOWS_TEXT_SCALE_HPP_
// Text size: Windows' per-display scale ("Scale" in Settings > Display).

#include <string>

namespace spanly::platform::win
{

/// Sets the scale of a monitor's device (`\\.\DISPLAY3`) to `percent`, or
/// (0) back to the one Windows recommends for it.
void SetScale(const std::wstring& device, int percent);

}  // namespace spanly::platform::win

#endif  // PLATFORM_WINDOWS_TEXT_SCALE_HPP_
