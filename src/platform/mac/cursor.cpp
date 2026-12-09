// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/mac/cursor.hpp"

#include <CoreGraphics/CoreGraphics.h>

namespace spanly::mac {

Obj BlankCursor() {
  static Obj cursor = [] {
    Pool pool;
    Obj image =
        Send(Send(Cls("NSImage"), "alloc"), "initWithSize:", CGSizeMake(1, 1));
    return Send(Send(Cls("NSCursor"), "alloc"), "initWithImage:hotSpot:", image,
                CGPointMake(0, 0));
  }();
  return cursor;
}

}  // namespace spanly::mac
