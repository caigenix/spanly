// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Displays on Windows. Windows can't create a monitor without a driver: extend
// mode uses the Virtual Display Driver's monitor
// (github.com/VirtualDrivers/Virtual-Display-Driver), set to the tablet's
// resolution. Display ids are hashes of the monitor's device name
// (\\.\DISPLAY2).
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform {

namespace {

struct Monitor {
  DisplayId id;
  std::wstring device;
  std::string description;
  RECT rect;
  bool primary;
};

DisplayId IdFor(const std::wstring& device) {
  uint32_t hash = 2166136261U;  // FNV-1a
  for (wchar_t c : device) hash = (hash ^ static_cast<uint32_t>(c)) * 16777619U;
  return hash;
}

std::vector<Monitor> Monitors() {
  std::vector<Monitor> list;
  EnumDisplayMonitors(
      nullptr, nullptr,
      [](HMONITOR m, HDC, LPRECT, LPARAM out) -> BOOL {
        MONITORINFOEXW info{};
        info.cbSize = sizeof info;
        if (!GetMonitorInfoW(m, &info)) return TRUE;
        DISPLAY_DEVICEW dd{};
        dd.cb = sizeof dd;
        std::string description;
        if (EnumDisplayDevicesW(info.szDevice, 0, &dd, 0))
          description = win::Utf8(dd.DeviceString);
        reinterpret_cast<std::vector<Monitor>*>(out)->push_back(
            {IdFor(info.szDevice), info.szDevice, description, info.rcMonitor,
             (info.dwFlags & MONITORINFOF_PRIMARY) != 0});
        return TRUE;
      },
      reinterpret_cast<LPARAM>(&list));
  return list;
}

std::optional<Monitor> FindMonitor(DisplayId id) {
  for (auto& m : Monitors()) {
    if (m.id == id) return m;
  }
  return std::nullopt;
}

bool SetResolution(const std::wstring& device, int w, int h) {
  DEVMODEW mode{};
  mode.dmSize = sizeof mode;
  mode.dmPelsWidth = static_cast<DWORD>(w);
  mode.dmPelsHeight = static_cast<DWORD>(h);
  mode.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
  LONG r = ChangeDisplaySettingsExW(device.c_str(), &mode, nullptr, 0, nullptr);
  if (r != DISP_CHANGE_SUCCESSFUL)
    Log("could not set the virtual monitor to {}x{} ({})", w, h, r);
  return r == DISP_CHANGE_SUCCESSFUL;
}

std::string Lower(std::string s) {
  std::ranges::transform(s, s.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return s;
}

class WinVirtualDisplay : public VirtualDisplay {
 public:
  WinVirtualDisplay(Monitor m, int w, int h) : m_(std::move(m)), w_(w), h_(h) {}
  DisplayId Id() const override { return m_.id; }
  int TabletW() const override { return w_; }
  int TabletH() const override { return h_; }
  bool HiDpi() const override { return false; }  // Windows scales by DPI itself
  bool Resize(int w, int h) override {
    if (!SetResolution(m_.device, w, h)) return false;
    w_ = w;
    h_ = h;
    return true;
  }
  void SelectMode() override {}

  void Place(const std::string& position,
             const std::vector<DisplayId>& others) override {
    if (position == "keep") return;
    auto me = FindMonitor(m_.id);
    if (!me) return;
    RECT taken{};
    for (auto& m : Monitors()) {
      bool other = m.primary || std::ranges::find(others, m.id) != others.end();
      if (m.id == m_.id || !other) continue;
      UnionRect(&taken, &taken, &m.rect);
    }
    LONG w = me->rect.right - me->rect.left, h = me->rect.bottom - me->rect.top;
    POINT origin = position == "left"    ? POINT{taken.left - w, 0}
                   : position == "above" ? POINT{0, taken.top - h}
                   : position == "below" ? POINT{0, taken.bottom}
                                         : POINT{taken.right, 0};
    DEVMODEW mode{};
    mode.dmSize = sizeof mode;
    mode.dmPosition.x = origin.x;
    mode.dmPosition.y = origin.y;
    mode.dmFields = DM_POSITION;
    ChangeDisplaySettingsExW(m_.device.c_str(), &mode, nullptr,
                             CDS_UPDATEREGISTRY | CDS_NORESET, nullptr);
    ChangeDisplaySettingsExW(nullptr, nullptr, nullptr, 0, nullptr);
  }

 private:
  Monitor m_;
  int w_, h_;
};

}  // namespace

std::unique_ptr<VirtualDisplay> VirtualDisplay::Create(int w, int h, int, bool,
                                                       uint32_t) {
  auto list = Monitors();
  auto is_virtual = [](const Monitor& m) {
    std::string d = Lower(m.description);
    return !m.primary && (d.find("virtual") != std::string::npos ||
                          d.find("vdd") != std::string::npos ||
                          d.find("idd") != std::string::npos);
  };
  auto it = std::ranges::find_if(list, is_virtual);
  if (it == list.end()) {
    static bool told = false;
    if (!told) {
      Log("no virtual monitor found: install the Virtual Display Driver (see "
          "the README), or use Mirror");
    }
    told = true;
    return nullptr;
  }
  SetResolution(it->device, w, h);
  Log("using {} as the second screen", it->description);
  return std::make_unique<WinVirtualDisplay>(*it, w, h);
}

DisplayId MainDisplay() {
  for (auto& m : Monitors()) {
    if (m.primary) return m.id;
  }
  return 0;
}

std::optional<std::pair<int, int>> DisplayPixels(DisplayId id) {
  auto m = FindMonitor(id);
  if (!m) return std::nullopt;
  DEVMODEW mode{};
  mode.dmSize = sizeof mode;
  if (!EnumDisplaySettingsW(m->device.c_str(), ENUM_CURRENT_SETTINGS, &mode))
    return std::nullopt;
  return std::pair{static_cast<int>(mode.dmPelsWidth),
                   static_cast<int>(mode.dmPelsHeight)};
}

Rect DisplayBounds(DisplayId id) {
  auto m = FindMonitor(id);
  if (!m) return {};
  return {static_cast<double>(m->rect.left), static_cast<double>(m->rect.top),
          static_cast<double>(m->rect.right - m->rect.left),
          static_cast<double>(m->rect.bottom - m->rect.top)};
}

std::optional<DisplayId> DisplayNamed(const std::string& fragment) {
  for (auto& m : Monitors()) {
    if (Lower(m.description).find(Lower(fragment)) != std::string::npos ||
        Lower(win::Utf8(m.device)).find(Lower(fragment)) != std::string::npos) {
      return m.id;
    }
  }
  return std::nullopt;
}

Point CursorLocation() {
  POINT p{};
  GetCursorPos(&p);
  return {static_cast<double>(p.x), static_cast<double>(p.y)};
}

/// The monitor's device name for capture (\\.\DISPLAY2), or empty.
std::wstring DisplayDevice(DisplayId id) {
  auto m = FindMonitor(id);
  return m ? m->device : std::wstring();
}

}  // namespace spanly::platform
