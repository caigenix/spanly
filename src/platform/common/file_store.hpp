// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_COMMON_FILE_STORE_HPP_
#define PLATFORM_COMMON_FILE_STORE_HPP_
// The settings file of Windows and Linux (Store::Create() opens the one in
// ConfigDirectory()), at any path.

#include <memory>
#include <string>

#include "platform/platform.hpp"

namespace spanly::platform
{

/// Reads what `path` holds now; every change is written back to it.
std::unique_ptr<Store> OpenFileStore(const std::string& path);

}  // namespace spanly::platform

#endif  // PLATFORM_COMMON_FILE_STORE_HPP_
