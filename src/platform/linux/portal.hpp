// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_PLATFORM_LINUX_PORTAL_HPP_
#define SRC_PLATFORM_LINUX_PORTAL_HPP_
// xdg-desktop-portal: one RemoteDesktop session that also casts the screen (a
// new virtual monitor in extend mode, or the main one in mirror mode). The user
// approves it once in the desktop's dialog; the restore token saved in the
// settings skips the dialog next time. Works on GNOME (46+) and KDE Plasma
// (6+), Wayland and X11, without root.

#include <gio/gio.h>

#include <cstdint>
#include <memory>
#include <string>

namespace spanly::platform::portal {

class PortalSession {
 public:
  /// Blocks until the desktop has answered (the first time, the user approves
  /// in a dialog). Null if the desktop refused or has no portal.
  static std::unique_ptr<PortalSession> Open(bool virtual_monitor);
  ~PortalSession();
  // Owns its D-Bus session and PipeWire fd.
  PortalSession(const PortalSession&) = delete;
  PortalSession& operator=(const PortalSession&) = delete;

  int PipeWireFd() const {
    return fd_;
  }  // owned by the session; dup() it to keep it
  uint32_t Node() const { return node_; }
  int Width() const { return width_; }
  int Height() const { return height_; }
  /// A virtual monitor (extend) takes any size; a real one has its own.
  bool VirtualMonitor() const { return virtual_monitor_; }

  // Input, positions in the stream's logical pixels. Fire and forget.
  void PointerTo(double x, double y) const;
  void Button(int evdev_code, bool pressed) const;
  void Axis(double dx, double dy) const;
  /// Whole wheel notches; axis 0 vertical (positive: down), 1 horizontal.
  void AxisDiscrete(unsigned axis, int steps) const;
  void SendKey(int evdev_code, bool pressed) const;
  /// A key by the character it types (an X keysym), whatever the layout.
  void SendKeysym(int keysym, bool pressed) const;

 private:
  PortalSession() = default;
  GDBusConnection* bus_ = nullptr;
  std::string session_;
  int fd_ = -1;
  uint32_t node_ = 0;
  int width_ = 1920, height_ = 1080;
  bool virtual_monitor_ = false;
};

/// The session that made display `id` (its PipeWire node), if any.
PortalSession* SessionFor(uint32_t display_id);
void RegisterSession(PortalSession* s);
void UnregisterSession(PortalSession* s);

}  // namespace spanly::platform::portal

#endif  // SRC_PLATFORM_LINUX_PORTAL_HPP_
