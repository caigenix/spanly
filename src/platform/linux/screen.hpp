// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_LINUX_SCREEN_HPP_
#define PLATFORM_LINUX_SCREEN_HPP_
// A screen that Spanly streams and controls. On Wayland the desktop portal
// shares it (portal.hpp: GNOME, KDE Plasma); on X11 the X server does
// (x11.hpp: every X11 desktop, the main monitor only). Capture, input and the
// displays reach either one through this interface, by display id.

#include <gst/gst.h>

#include <array>
#include <cstdint>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <string>

#include "platform/platform.hpp"

namespace spanly::platform::screen
{

/// evdev's mouse buttons (BTN_LEFT and on), and all in MouseEvent::Button's
/// order: left, right, middle, back (BTN_SIDE), forward (BTN_EXTRA).
constexpr int kButtonLeft = 0x110;
constexpr int kButtonRight = 0x111;
constexpr std::array kMouseButtons = {kButtonLeft, kButtonRight, 0x112, 0x113,
                                      0x114};
static_assert(kMouseButtons.size() == kEveryMouseButton.size());

/// X11 rather than Wayland: chosen once per run, from the session's
/// environment.
bool OnX11();

class Session
{
 public:
  virtual ~Session() = default;

  /// Its display id (DisplayId): the portal's PipeWire node, or X11's own.
  virtual uint32_t Id() const = 0;
  virtual int Width() const = 0;  // pixels
  virtual int Height() const = 0;
  /// Where it is, in CursorPosition's coordinates (a portal stream is a space
  /// of its own: 0, 0).
  virtual Rect Bounds() const
  {
    return {0, 0, static_cast<double>(Width()), static_cast<double>(Height())};
  }
  /// The computer's own cursor, where it is known (not on Wayland).
  virtual std::optional<Point> CursorPosition() const { return std::nullopt; }
  /// A virtual monitor (extend) takes any size; a real one has its own.
  virtual bool VirtualMonitor() const { return false; }
  /// Look again at where it is and how big (an X11 monitor can change; a
  /// portal stream follows its own).
  virtual void Update() {}

  /// The GStreamer source that captures it, an element named "src" for
  /// gst_parse_launch, at `fps` frames a second.
  virtual std::string Source(int fps) const = 0;
  /// The distribution package that has that element (Ubuntu's name).
  virtual const char* SourcePackage() const = 0;
  /// Sets up the source once the pipeline is made.
  virtual void SetUpSource(GstElement* /*src*/) const {}

  // Input, at positions in its own pixels. Fire and forget.
  virtual void PointerTo(double x, double y) = 0;
  virtual void Button(int evdev_code, bool pressed) = 0;
  /// A wheel turned by notches, or fractions of one (a touchpad); positive:
  /// down, right.
  virtual void Wheel(double dx, double dy) = 0;
  /// Content dragged by this many pixels (a two-finger swipe); positive:
  /// scrolls down, right.
  virtual void Swipe(double dx, double dy) = 0;
  virtual void SendKey(int evdev_code, bool pressed) = 0;
  /// A key by the character it types (an X keysym), whatever the layout.
  virtual void SendKeysym(int keysym, bool pressed) = 0;
};

/// The sessions open now, by display id. Each adds itself once it is open, and
/// removes itself as it goes.
class Screens
{
 public:
  /// The session that made display `id`, if any.
  Session* Find(uint32_t display_id) const;
  void Add(Session& s);
  void Remove(const Session& s);

 private:
  mutable std::mutex m_;
  std::map<uint32_t, Session*> sessions_;
};

}  // namespace spanly::platform::screen

#endif  // PLATFORM_LINUX_SCREEN_HPP_
