// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TESTS_FAKE_PLATFORM_HPP_
#define TESTS_FAKE_PLATFORM_HPP_
// A system for the tests of the host: the functions of platform.hpp it calls
// (the main thread, one 2560x1440 display, every permission given), linked in
// place of src/platform/<os>. What the system makes (displays, captures,
// encoders, sound) isn't here: the tests hand it over (Controller::Backend).

#include <chrono>
#include <functional>

namespace spanly::fake {

/// Plays the main thread: runs what was queued for it (platform::RunOnMain,
/// and RunAfter as it comes due) until `done` holds. False if it didn't within
/// `wait`.
bool RunMainUntil(const std::function<bool()>& done, std::chrono::seconds wait);

/// Drops what is still queued, once what it would call is gone.
void ClearMain();

}  // namespace spanly::fake

#endif  // TESTS_FAKE_PLATFORM_HPP_
