// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_MAC_APPKIT_HPP_
#define PLATFORM_MAC_APPKIT_HPP_
// AppKit's numbers that more than one file here uses: its headers are for
// Objective-C only.

#include <cstdint>

namespace spanly::mac
{

// NSWindowStyleMask, NSBackingStoreType.
constexpr uint64_t kTitled = 1U << 0U;
constexpr uint64_t kClosable = 1U << 1U;
constexpr uint64_t kMiniaturizable = 1U << 2U;
constexpr uint64_t kResizable = 1U << 3U;
constexpr uint64_t kFullScreen = 1U << 14U;
constexpr uint64_t kUsualWindow =
    kTitled | kClosable | kMiniaturizable | kResizable;
constexpr uint64_t kBuffered = 2;

// NSEventModifierFlags.
constexpr uint64_t kShift = 1U << 17U;
constexpr uint64_t kControl = 1U << 18U;
constexpr uint64_t kOption = 1U << 19U;
constexpr uint64_t kCommand = 1U << 20U;

// NSAlertFirstButtonReturn.
constexpr int64_t kFirstButton = 1000;

/// How much of the screen a window showing another screen opens on.
constexpr double kScreenShare = 0.8;

}  // namespace spanly::mac

#endif  // PLATFORM_MAC_APPKIT_HPP_
