// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_PLATFORM_MAC_APP_SOUND_HPP_
#define SRC_PLATFORM_MAC_APP_SOUND_HPP_

namespace spanly::platform {

/// Whether this macOS can take apps' sound off the speakers (14.2+).
bool AppSoundAvailable();

}  // namespace spanly::platform

#endif  // SRC_PLATFORM_MAC_APP_SOUND_HPP_
