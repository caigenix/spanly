// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_PLATFORM_MAC_CURSOR_HPP_
#define SRC_PLATFORM_MAC_CURSOR_HPP_
// A cursor that shows nothing, for views that show another computer's screen:
// its own cursor is already in the picture.

#include "platform/mac/objc.hpp"

namespace spanly::mac {

/// An NSCursor with a transparent image; made once, kept for good.
Obj BlankCursor();

}  // namespace spanly::mac

#endif  // SRC_PLATFORM_MAC_CURSOR_HPP_
