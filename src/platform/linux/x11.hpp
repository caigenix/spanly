// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_LINUX_X11_HPP_
#define PLATFORM_LINUX_X11_HPP_
// X11 desktops (Cinnamon, Xfce, MATE, i3, and GNOME or KDE Plasma on X11): the
// X server's main monitor, captured by GStreamer's ximagesrc, with input
// through the XTEST extension. Any X client may read the screen and send input,
// so nothing asks. Mirror only: X11 has no virtual monitors to extend onto.
// The X headers stay in x11.cpp (their macros, such as None, clash with
// Spanly's names).

#include <memory>

#include "platform/linux/screen.hpp"

namespace spanly::platform::x11
{

/// The primary monitor (else the first), added to `screens`; null
/// if the X server can't be reached or has no XTEST. Main thread, as are all
/// its calls.
std::unique_ptr<screen::Session> OpenMain(
    const std::shared_ptr<screen::Screens>& screens);

}  // namespace spanly::platform::x11

#endif  // PLATFORM_LINUX_X11_HPP_
