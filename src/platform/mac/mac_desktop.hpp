// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_MAC_MAC_DESKTOP_HPP_
#define PLATFORM_MAC_MAC_DESKTOP_HPP_
// The Mac's Desktop (platform.hpp). macOS itself knows the displays, so it
// keeps nothing. Its displays are in display.cpp, and each part in the file
// named for it.

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "platform/platform.hpp"

namespace spanly::platform
{

class MacDesktop : public Desktop
{
 public:
  DisplayId Main() override;
  std::optional<std::pair<int, int>> Pixels(DisplayId id) const override;
  Rect Bounds(DisplayId id) const override;
  std::optional<DisplayId> Named(const std::string& fragment) const override;
  Point Cursor() const override;

  std::unique_ptr<VirtualDisplay> MakeDisplay(int device_w, int device_h,
                                              int dpi, bool hi_dpi,
                                              uint32_t serial,
                                              int refresh) override;
  std::unique_ptr<Capture> MakeCapture() override;
  std::unique_ptr<Encoder> MakeEncoder(int width, int height, int fps,
                                       int bitrate, Codec codec,
                                       DisplayId display) override;
  std::unique_ptr<Pointer> MakePointer() override;
};

/// Where the cursor is, in global coordinates.
Point CursorLocation();

}  // namespace spanly::platform

#endif  // PLATFORM_MAC_MAC_DESKTOP_HPP_
