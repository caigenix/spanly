// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/mac/cursor.hpp"

#include <CoreGraphics/CoreGraphics.h>

namespace spanly::mac {

Obj NewBlankCursor() {
  Pool pool;
  Obj image =
      Send(Send(Cls("NSImage"), "alloc"), "initWithSize:", CGSizeMake(1, 1));
  Obj cursor = Send(Send(Cls("NSCursor"), "alloc"),
                    "initWithImage:hotSpot:", image, CGPointMake(0, 0));
  Release(image);  // the cursor keeps it
  return cursor;
}

}  // namespace spanly::mac
