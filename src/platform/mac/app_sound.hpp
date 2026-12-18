// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_MAC_APP_SOUND_HPP_
#define PLATFORM_MAC_APP_SOUND_HPP_

namespace spanly::platform {

/// Whether this macOS can take apps' sound off the speakers (14.2+).
bool AppSoundAvailable();

}  // namespace spanly::platform

#endif  // PLATFORM_MAC_APP_SOUND_HPP_
