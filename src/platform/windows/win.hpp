// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_PLATFORM_WINDOWS_WIN_HPP_
#define SRC_PLATFORM_WINDOWS_WIN_HPP_
// Shared by the Windows backend: the hidden window whose message loop is the
// app's main thread, and UTF-8 <-> UTF-16 conversion.

#include <objbase.h>
#include <windows.h>

#include <functional>
#include <string>

namespace spanly::platform::win {

/// The app's hidden top-level window (it receives power and display-change
/// broadcasts).
HWND MainWindow();
/// Handle `message` sent to that window (main thread).
void OnMessage(UINT message, std::function<void(WPARAM, LPARAM)> handler);

constexpr UINT kRunMessage = WM_APP + 1;
constexpr UINT kTrayMessage = WM_APP + 2;

/// COM on this thread for as long as it lives (multithreaded apartment).
/// Declare it before any COM object in the scope, so those are released first.
class ComScope {
 public:
  ComScope() : ok_(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {}
  ~ComScope() {
    if (ok_) CoUninitialize();
  }
  ComScope(const ComScope&) = delete;
  ComScope& operator=(const ComScope&) = delete;

 private:
  bool ok_;
};

std::wstring Wide(const std::string& s);
std::string Utf8(const std::wstring& s);

}  // namespace spanly::platform::win

namespace spanly::platform {
/// The monitor's device name (\\.\DISPLAY2) for a display id, or empty.
std::wstring DisplayDevice(uint32_t id);
}  // namespace spanly::platform

#endif  // SRC_PLATFORM_WINDOWS_WIN_HPP_
