// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_WIN_HPP_
#define PLATFORM_WINDOWS_WIN_HPP_
// Shared by the Windows backend: the hidden window whose message loop is the
// app's main thread, and UTF-8 <-> UTF-16 conversion.

#include <objbase.h>
#include <windows.h>

#include <functional>
#include <string>

namespace spanly::platform::win
{

/// The app's hidden top-level window (it receives power and display-change
/// broadcasts). Made by the first call, which RunApp makes on the main thread.
HWND MainWindow();
/// Handle `message` sent to that window (main thread). The window keeps the
/// handler for as long as it exists.
void OnMessage(UINT message, std::function<void(WPARAM, LPARAM)> handler);

constexpr UINT kRunMessage = WM_APP + 1;
constexpr UINT kTrayMessage = WM_APP + 2;
/// Sent by RunApp once its message loop has ended (SystemEvents::will_quit).
constexpr UINT kQuitMessage = WM_APP + 3;

/// Spanly's icon (assets/spanly.ico, resource 1 in
/// packaging/windows/spanly.rc.in), at the size Windows uses for small icons
/// (the tray) or large ones (Alt-Tab), for the display scaling when the main
/// window was made. Loaded with that window; never destroyed.
HICON AppIcon(bool small_size);

/// Takes the Virtual Display Driver's monitor off the desktop, if it is on it
/// (display.cpp): it is there only while a device extends it.
void DetachVirtualMonitor();

/// COM on this thread for as long as it lives (multithreaded apartment).
/// Declare it before any COM object in the scope, so those are released first.
class ComScope
{
 public:
  ComScope() : ok_(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {}
  ~ComScope()
  {
    if (ok_)
    {
      CoUninitialize();
    }
  }
  ComScope(const ComScope&) = delete;
  ComScope& operator=(const ComScope&) = delete;

 private:
  bool ok_;
};

std::wstring Wide(const std::string& s);
std::string Utf8(const std::wstring& s);

/// Windows can play synthetic pen and touch input (InjectSyntheticPointerInput,
/// Windows 10 1809 and later; input.cpp).
bool SyntheticPointerAvailable();

}  // namespace spanly::platform::win

namespace spanly::platform
{
/// The monitor's device name (`\\.\DISPLAY2`) for a display id, or empty.
std::wstring DisplayDevice(uint32_t id);
}  // namespace spanly::platform

#endif  // PLATFORM_WINDOWS_WIN_HPP_
