// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_WIN_DESKTOP_HPP_
#define PLATFORM_WINDOWS_WIN_DESKTOP_HPP_
// Windows' Desktop (platform.hpp). Its displays are in display.cpp, and each
// part in the file named for it.

#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "platform/platform.hpp"

namespace spanly::platform {

class WinDesktop : public Desktop {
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
  void SetCpuEncoding(bool on) override { *cpu_encoding_ = on; }

 private:
  /// The menu's "Encoder: Processor (CPU)": pictures stay on the CPU, so the
  /// software encoder takes them (WinEncoder goes by where they are). Shared
  /// with the captures, whose threads look at it each time they start.
  std::shared_ptr<std::atomic<bool>> cpu_encoding_ =
      std::make_shared<std::atomic<bool>>(false);
  bool told_no_monitor_ = false;  // that there is no virtual monitor: once
};

/// Where a display is on the desktop, in pixels.
Rect DisplayBounds(DisplayId id);

}  // namespace spanly::platform

#endif  // PLATFORM_WINDOWS_WIN_DESKTOP_HPP_
