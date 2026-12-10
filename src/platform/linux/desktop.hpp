// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_PLATFORM_LINUX_DESKTOP_HPP_
#define SRC_PLATFORM_LINUX_DESKTOP_HPP_
// Shared by the Linux backend: whether GTK could open the display, finding
// helper programs and GStreamer elements, and the session bus.

#include <gio/gio.h>

#include <string>

namespace spanly::platform::desktop {

/// GTK is up (there is a graphical session): dialogs and the tablet's window
/// can be shown.
bool GtkReady();
/// The full path of a program on $PATH, or "" if it isn't installed.
std::string FindProgram(const char* name);
/// A GStreamer element of this name is installed.
bool HasElement(const char* name);
/// A new reference to the user's session bus, which the caller unrefs (GLib
/// shares one connection while any reference is held), or null outside a
/// desktop session. Keep it for as long as what is registered on it.
GDBusConnection* SessionBus();

}  // namespace spanly::platform::desktop

#endif  // SRC_PLATFORM_LINUX_DESKTOP_HPP_
