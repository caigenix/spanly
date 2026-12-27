// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_LINUX_PORTAL_HPP_
#define PLATFORM_LINUX_PORTAL_HPP_
// xdg-desktop-portal: one RemoteDesktop session that also casts the screen (a
// new virtual monitor in extend mode, or the main one in mirror mode). The user
// approves it once in the desktop's dialog; the restore token saved in the
// settings skips the dialog next time. Spanly uses it on Wayland: GNOME (46+)
// and KDE Plasma (6+), without root. (X11 has x11.hpp.)

#include <gio/gio.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "platform/linux/screen.hpp"

namespace spanly::platform::portal
{

class PortalSession : public screen::Session
{
 public:
  /// Blocks until the desktop has answered (the first time, the user approves
  /// in a dialog). Null if the desktop refused or has no portal. It is added to
  /// `screens`; `store` keeps the user's answer.
  static std::unique_ptr<PortalSession> Open(
      bool virtual_monitor, std::shared_ptr<screen::Screens> screens,
      Store& store);
  ~PortalSession() override;
  // Owns its D-Bus session and PipeWire fd.
  PortalSession(const PortalSession&) = delete;
  PortalSession& operator=(const PortalSession&) = delete;

  uint32_t Id() const override { return node_; }  // its PipeWire node
  int Width() const override { return width_; }
  int Height() const override { return height_; }
  bool VirtualMonitor() const override { return virtual_monitor_; }

  std::string Source(int fps) const override;
  const char* SourcePackage() const override { return "gstreamer1.0-pipewire"; }
  void SetUpSource(GstElement* src) const override;

  // Positions in the stream's logical pixels.
  void PointerTo(double x, double y) override;
  void Button(int evdev_code, bool pressed) override;
  void Wheel(double dx, double dy) override;
  void Swipe(double dx, double dy) override;
  void SendKey(int evdev_code, bool pressed) override;
  void SendKeysym(int keysym, bool pressed) override;

 private:
  explicit PortalSession(std::shared_ptr<screen::Screens> screens)
      : screens_(std::move(screens))
  {}
  void Axis(double dx, double dy) const;
  /// Whole wheel notches; axis 0 vertical (positive: down), 1 horizontal.
  void AxisDiscrete(unsigned axis, int steps) const;

  const std::shared_ptr<screen::Screens> screens_;
  GDBusConnection* bus_ = nullptr;
  std::string session_;
  int fd_ = -1;  // the PipeWire remote
  uint32_t node_ = 0;
  // Until the portal says.
  static constexpr int kUsualWidth = 1920;
  static constexpr int kUsualHeight = 1080;
  int width_ = kUsualWidth;
  int height_ = kUsualHeight;
  bool virtual_monitor_ = false;
};

}  // namespace spanly::platform::portal

#endif  // PLATFORM_LINUX_PORTAL_HPP_
