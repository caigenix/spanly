// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Displays on Windows. Windows can't create a monitor without a driver: extend
// mode uses the Virtual Display Driver's monitor
// (github.com/VirtualDrivers/Virtual-Display-Driver; the installer adds it,
// packaging/windows/driver/driver.ps1), set to the device's resolution. The
// monitor is on the desktop only while a device extends it: attached when the
// session starts, detached when it ends (and at startup, if a run before
// stopped without). Display ids are hashes of the monitor's device name
// (\\.\DISPLAY2).
#include <algorithm>
#include <chrono>
#include <fstream>
#include <memory>
#include <regex>
#include <sstream>
#include <string>
#include <thread>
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
  constexpr uint32_t kOffset = 2166136261U, kPrime = 16777619U;  // FNV-1a
  uint32_t hash = kOffset;
  for (wchar_t c : device) hash = (hash ^ static_cast<uint32_t>(c)) * kPrime;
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

bool IsVirtualName(const std::string& name) {
  std::string d = Lower(name);
  return d.find("virtual") != std::string::npos ||
         d.find("vdd") != std::string::npos ||
         d.find("idd") != std::string::npos;
}

/// The virtual display adapter, on the desktop or not.
struct Adapter {
  std::wstring device;  // \\.\DISPLAY3
  std::string description;
  bool attached;
};

std::optional<Adapter> VirtualAdapter() {
  for (DWORD i = 0;; ++i) {
    DISPLAY_DEVICEW a{};
    a.cb = sizeof a;
    if (!EnumDisplayDevicesW(nullptr, i, &a, 0)) break;
    if (a.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) continue;
    DISPLAY_DEVICEW monitor{};
    monitor.cb = sizeof monitor;
    std::string monitor_name;
    if (EnumDisplayDevicesW(a.DeviceName, 0, &monitor, 0))
      monitor_name = win::Utf8(monitor.DeviceString);
    std::string adapter_name = win::Utf8(a.DeviceString);
    if (IsVirtualName(adapter_name) || IsVirtualName(monitor_name)) {
      return Adapter{a.DeviceName, adapter_name,
                     (a.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP) != 0};
    }
  }
  return std::nullopt;
}

bool HasMode(const std::wstring& device, int w, int h) {
  DEVMODEW mode{};
  mode.dmSize = sizeof mode;
  for (DWORD i = 0; EnumDisplaySettingsW(device.c_str(), i, &mode); ++i) {
    if (static_cast<int>(mode.dmPelsWidth) == w &&
        static_cast<int>(mode.dmPelsHeight) == h) {
      return true;
    }
  }
  return false;
}

/// Puts the monitor on the desktop (to the right of the others) at w x h, or
/// takes it off (w = h = 0, as Settings' "Disconnect this display" does).
bool SetAttached(const std::wstring& device, int w, int h) {
  RECT all{};
  for (auto& m : Monitors()) {
    if (m.device != device) UnionRect(&all, &all, &m.rect);
  }
  DEVMODEW mode{};
  mode.dmSize = sizeof mode;
  mode.dmFields = DM_POSITION | DM_PELSWIDTH | DM_PELSHEIGHT;
  mode.dmPelsWidth = static_cast<DWORD>(w);
  mode.dmPelsHeight = static_cast<DWORD>(h);
  mode.dmPosition.x = w > 0 ? all.right : 0;
  LONG r = ChangeDisplaySettingsExW(device.c_str(), &mode, nullptr,
                                    CDS_UPDATEREGISTRY | CDS_NORESET, nullptr);
  if (r == DISP_CHANGE_SUCCESSFUL)
    r = ChangeDisplaySettingsExW(nullptr, nullptr, nullptr, 0, nullptr);
  if (r != DISP_CHANGE_SUCCESSFUL) {
    Log("could not {} the virtual monitor ({})", w > 0 ? "attach" : "detach",
        r);
  }
  return r == DISP_CHANGE_SUCCESSFUL;
}

/// The Virtual Display Driver's settings file, from where the driver looks
/// (`HKLM\SOFTWARE\MikeTheTech\VirtualDisplayDriver`, `VDDPATH`).
std::wstring VddSettingsFile() {
  wchar_t dir[MAX_PATH];
  DWORD size = sizeof dir;
  if (RegGetValueW(HKEY_LOCAL_MACHINE,
                   L"SOFTWARE\\MikeTheTech\\VirtualDisplayDriver", L"VDDPATH",
                   RRF_RT_REG_SZ, nullptr, dir, &size) != ERROR_SUCCESS) {
    return L"C:\\VirtualDisplayDriver\\vdd_settings.xml";  // its default
  }
  return std::wstring(dir) + L"\\vdd_settings.xml";
}

/// Tells the driver, through its pipe (open to every user), to read its
/// settings again: it restarts its monitor with the modes listed there.
bool ReloadVdd() {
  const wchar_t* pipe = L"\\\\.\\pipe\\MTTVirtualDisplayPipe";
  constexpr DWORD kLongest = 2000;  // ms
  if (!WaitNamedPipeW(pipe, kLongest)) return false;
  HANDLE h = CreateFileW(pipe, GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                         OPEN_EXISTING, 0, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  DWORD mode = PIPE_READMODE_MESSAGE;
  SetNamedPipeHandleState(h, &mode, nullptr, nullptr);
  const wchar_t command[] = L"RELOAD_DRIVER";
  DWORD written = 0;
  BOOL ok = WriteFile(h, command, sizeof command, &written, nullptr);
  CloseHandle(h);
  return ok != 0;
}

/// Lists each size among the driver's resolutions (each device's own, as it
/// first connects) and has it reload them. False if it can't.
bool AddVddResolutions(const std::vector<std::pair<int, int>>& sizes) {
  std::wstring path = VddSettingsFile();
  std::string xml;
  {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
      Log("can't read the Virtual Display Driver's settings");
      return false;
    }
    std::ostringstream s;
    s << in.rdbuf();
    xml = s.str();
  }
  bool added = false;
  for (auto [w, h] : sizes) {
    std::regex listed("<width>\\s*" + std::to_string(w) +
                      "\\s*</width>\\s*<height>\\s*" + std::to_string(h) +
                      "\\s*</height>");
    if (std::regex_search(xml, listed)) continue;
    size_t end = xml.find("</resolutions>");
    if (end == std::string::npos) return false;
    std::string entry = "    <resolution>\r\n            <width>" +
                        std::to_string(w) + "</width>\r\n            <height>" +
                        std::to_string(h) +
                        "</height>\r\n            <refresh_rate>60</"
                        "refresh_rate>\r\n        </resolution>\r\n    ";
    xml.insert(end, entry);
    Log("adding {}x{} to the virtual monitor's resolutions", w, h);
    added = true;
  }
  if (added) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!(out << xml)) {
      Log("can't change the Virtual Display Driver's settings");
      return false;
    }
  }
  return ReloadVdd();
}

// Text size: Windows' per-display scale ("Scale" in Settings > Display). No
// public API sets it; this is the undocumented DisplayConfig call Settings
// itself uses (as SetDPI and others do). The scale is relative to the
// display's recommended one, in steps of this list.
constexpr int kScales[] = {100, 125, 150, 175, 200, 225,
                           250, 300, 350, 400, 450, 500};
constexpr auto kGetDpiScale = static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(-3);
constexpr auto kSetDpiScale = static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(-4);
struct DpiScaleGet {
  DISPLAYCONFIG_DEVICE_INFO_HEADER header;
  int32_t min_rel, cur_rel, max_rel;
};
struct DpiScaleSet {
  DISPLAYCONFIG_DEVICE_INFO_HEADER header;
  int32_t rel;
};

/// The display source (adapter, id) of a monitor's device (`\\.\DISPLAY3`).
std::optional<std::pair<LUID, UINT32>> SourceOf(const std::wstring& device) {
  UINT32 paths = 0, modes = 0;
  if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &paths, &modes) !=
      ERROR_SUCCESS) {
    return std::nullopt;
  }
  std::vector<DISPLAYCONFIG_PATH_INFO> path(paths);
  std::vector<DISPLAYCONFIG_MODE_INFO> mode(modes);
  if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &paths, path.data(), &modes,
                         mode.data(), nullptr) != ERROR_SUCCESS) {
    return std::nullopt;
  }
  for (UINT32 i = 0; i < paths; ++i) {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME name{};
    name.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
    name.header.size = sizeof name;
    name.header.adapterId = path[i].sourceInfo.adapterId;
    name.header.id = path[i].sourceInfo.id;
    if (DisplayConfigGetDeviceInfo(&name.header) == ERROR_SUCCESS &&
        device == name.viewGdiDeviceName) {
      return std::pair{path[i].sourceInfo.adapterId, path[i].sourceInfo.id};
    }
  }
  return std::nullopt;
}

/// Sets the monitor's scale to `percent`, or (0) back to the one Windows
/// recommends for it.
void SetScale(const std::wstring& device, int percent) {
  auto source = SourceOf(device);
  if (!source) return;
  DpiScaleGet get{};
  get.header.type = kGetDpiScale;
  get.header.size = sizeof get;
  get.header.adapterId = source->first;
  get.header.id = source->second;
  if (DisplayConfigGetDeviceInfo(&get.header) != ERROR_SUCCESS) {
    Log("can't read the virtual monitor's text size");
    return;
  }
  int recommended = -get.min_rel;  // its index in kScales
  int rel = 0;
  if (percent > 0) {
    auto it = std::ranges::find(kScales, percent);
    if (it == std::end(kScales)) return;
    rel = static_cast<int>(it - std::begin(kScales)) - recommended;
    rel = std::clamp(rel, get.min_rel, get.max_rel);
  }
  if (rel == get.cur_rel) return;
  DpiScaleSet set{};
  set.header.type = kSetDpiScale;
  set.header.size = sizeof set;
  set.header.adapterId = source->first;
  set.header.id = source->second;
  set.rel = rel;
  if (DisplayConfigSetDeviceInfo(&set.header) != ERROR_SUCCESS) {
    Log("can't set the virtual monitor's text size");
    return;
  }
  int index = std::clamp(recommended + rel, 0,
                         static_cast<int>(std::size(kScales)) - 1);
  if (percent > 0 && kScales[index] != percent) {
    Log("virtual monitor's text size: {}% (the most Windows allows at this "
        "resolution; {}% asked)",
        kScales[index], percent);
  } else {
    Log("virtual monitor's text size: {}%{}", kScales[index],
        percent > 0 ? "" : " (Windows' choice)");
  }
}

/// The monitor's pixels for a device: all of its own (hi_dpi, "Retina"), or
/// half each way ("Standard": larger things, fewer pixels to send).
std::pair<int, int> PixelsFor(int w, int h, bool hi_dpi) {
  if (hi_dpi) return {w, h};
  return {(w / 2) & ~1, (h / 2) & ~1};
}

class WinVirtualDisplay : public VirtualDisplay {
 public:
  WinVirtualDisplay(Monitor m, int w, int h, bool hi_dpi)
      : m_(std::move(m)), w_(w), h_(h), hi_dpi_(hi_dpi) {}
  ~WinVirtualDisplay() override {
    // Off the desktop until a device extends it again.
    if (SetAttached(m_.device, 0, 0)) Log("virtual monitor detached");
  }
  DisplayId Id() const override { return m_.id; }
  int DeviceW() const override { return w_; }
  int DeviceH() const override { return h_; }
  bool HiDpi() const override { return hi_dpi_; }
  bool Resize(int w, int h) override {
    auto [pw, ph] = PixelsFor(w, h, hi_dpi_);
    if (!SetResolution(m_.device, pw, ph)) return false;
    w_ = w;
    h_ = h;
    if (text_size_ > 0) SetScale(m_.device, text_size_);
    return true;
  }
  void SelectMode() override {}
  void SetTextSize(int percent) override {
    text_size_ = percent;
    SetScale(m_.device, percent);
  }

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
  int w_, h_;  // the device's
  bool hi_dpi_;
  int text_size_ = 0;
};

}  // namespace

std::unique_ptr<VirtualDisplay> VirtualDisplay::Create(int device_w,
                                                       int device_h, int,
                                                       bool hi_dpi, uint32_t,
                                                       int) {
  auto adapter = VirtualAdapter();
  if (!adapter) {
    static bool told = false;
    if (!told) {
      Log("no virtual monitor found: install Spanly with its setup program "
          "(it adds the Virtual Display Driver), or use Mirror");
    }
    told = true;
    return nullptr;
  }
  auto [w, h] = PixelsFor(device_w, device_h, hi_dpi);
  // The device's resolution, both ways up (it may turn): listed for the driver
  // the first time, after which the driver restarts its monitor (its device
  // name can change).
  if ((!HasMode(adapter->device, w, h) || !HasMode(adapter->device, h, w)) &&
      AddVddResolutions({{w, h}, {h, w}})) {
    constexpr int kLooks = 40;  // for 10 s
    constexpr auto kBetween = std::chrono::milliseconds(250);
    for (int i = 0; i < kLooks; ++i) {
      std::this_thread::sleep_for(kBetween);
      auto again = VirtualAdapter();
      if (again && HasMode(again->device, w, h)) {
        adapter = again;
        break;
      }
    }
  }
  if (adapter->attached) {
    SetResolution(adapter->device, w, h);
  } else {
    SetAttached(adapter->device, w, h);
  }
  auto list = Monitors();
  auto it = std::ranges::find_if(
      list, [&](const Monitor& m) { return m.device == adapter->device; });
  if (it == list.end()) {
    Log("the virtual monitor didn't come onto the desktop: use Mirror");
    return nullptr;
  }
  Log("using {} as the second screen ({}x{})", adapter->description, w, h);
  return std::make_unique<WinVirtualDisplay>(*it, device_w, device_h, hi_dpi);
}

namespace win {

void DetachVirtualMonitor() {
  auto adapter = VirtualAdapter();
  if (adapter && adapter->attached && SetAttached(adapter->device, 0, 0))
    Log("virtual monitor detached (no device is using it)");
}

}  // namespace win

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

/// The monitor's device name for capture (`\\.\DISPLAY2`), or empty.
std::wstring DisplayDevice(DisplayId id) {
  auto m = FindMonitor(id);
  return m ? m->device : std::wstring();
}

}  // namespace spanly::platform
