// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_LINUX_LINUX_DESKTOP_HPP_
#define PLATFORM_LINUX_LINUX_DESKTOP_HPP_
// Linux's Desktop (platform.hpp): the screens open now, by display id, and the
// GPU's display, which the capture hands to the encoder. Its displays are in
// display.cpp, and each part in the file named for it.

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "platform/linux/screen.hpp"
#include "platform/linux/va.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

class LinuxDesktop : public Desktop {
 public:
  explicit LinuxDesktop(Store& store) : store_(store) {}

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

 private:
  Store& store_;
  // Shared with what is made here: a capture's threads may outlast it while
  // Spanly quits.
  const std::shared_ptr<screen::Screens> screens_ =
      std::make_shared<screen::Screens>();
  const std::shared_ptr<va::SharedDisplay> va_ =
      std::make_shared<va::SharedDisplay>();
  std::unique_ptr<screen::Session> main_;  // the main screen's (mirror mode)
};

}  // namespace spanly::platform

#endif  // PLATFORM_LINUX_LINUX_DESKTOP_HPP_
