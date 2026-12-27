// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/windows/text_scale.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform::win
{

namespace
{

// No public API sets a display's scale; this is the undocumented DisplayConfig
// call Settings itself uses (as SetDPI and others do). The scale is relative to
// the display's recommended one, in steps of this list.
constexpr std::array kScales = {100, 125, 150, 175, 200, 225,
                                250, 300, 350, 400, 450, 500};
constexpr auto kGetDpiScale = static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(-3);
constexpr auto kSetDpiScale = static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(-4);
struct DpiScaleGet
{
  DISPLAYCONFIG_DEVICE_INFO_HEADER header;
  int32_t min_rel;
  int32_t cur_rel;
  int32_t max_rel;
};
struct DpiScaleSet
{
  DISPLAYCONFIG_DEVICE_INFO_HEADER header;
  int32_t rel;
};

/// The display source (adapter, id) of a monitor's device (`\\.\DISPLAY3`).
std::optional<std::pair<LUID, UINT32>> SourceOf(const std::wstring& device)
{
  UINT32 paths = 0;
  UINT32 modes = 0;
  if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &paths, &modes) !=
      ERROR_SUCCESS)
  {
    return std::nullopt;
  }
  std::vector<DISPLAYCONFIG_PATH_INFO> path(paths);
  std::vector<DISPLAYCONFIG_MODE_INFO> mode(modes);
  if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &paths, path.data(), &modes,
                         mode.data(), nullptr) != ERROR_SUCCESS)
  {
    return std::nullopt;
  }
  for (UINT32 i = 0; i < paths; ++i)
  {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME name{};
    name.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
    name.header.size = sizeof name;
    name.header.adapterId = path[i].sourceInfo.adapterId;
    name.header.id = path[i].sourceInfo.id;
    if (DisplayConfigGetDeviceInfo(&name.header) == ERROR_SUCCESS &&
        device == name.viewGdiDeviceName)
    {
      return std::pair{path[i].sourceInfo.adapterId, path[i].sourceInfo.id};
    }
  }
  return std::nullopt;
}

}  // namespace

void SetScale(const std::wstring& device, int percent)
{
  auto source = SourceOf(device);
  if (!source)
  {
    return;
  }
  DpiScaleGet get{};
  get.header.type = kGetDpiScale;
  get.header.size = sizeof get;
  get.header.adapterId = source->first;
  get.header.id = source->second;
  if (DisplayConfigGetDeviceInfo(&get.header) != ERROR_SUCCESS)
  {
    Log("can't read the virtual monitor's text size");
    return;
  }
  int recommended = -get.min_rel;  // its index in kScales
  int rel = 0;
  if (percent > 0)
  {
    auto it = std::ranges::find(kScales, percent);
    if (it == std::end(kScales))
    {
      return;
    }
    rel = static_cast<int>(it - std::begin(kScales)) - recommended;
    rel = std::clamp(rel, get.min_rel, get.max_rel);
  }
  if (rel == get.cur_rel)
  {
    return;
  }
  DpiScaleSet set{};
  set.header.type = kSetDpiScale;
  set.header.size = sizeof set;
  set.header.adapterId = source->first;
  set.header.id = source->second;
  set.rel = rel;
  if (DisplayConfigSetDeviceInfo(&set.header) != ERROR_SUCCESS)
  {
    Log("can't set the virtual monitor's text size");
    return;
  }
  int index = std::clamp(recommended + rel, 0,
                         static_cast<int>(std::size(kScales)) - 1);
  if (percent > 0 && kScales[index] != percent)
  {
    Log("virtual monitor's text size: {}% (the most Windows allows at this "
        "resolution; {}% asked)",
        kScales[index], percent);
  }
  else
  {
    Log("virtual monitor's text size: {}%{}", kScales[index],
        percent > 0 ? "" : " (Windows' choice)");
  }
}

}  // namespace spanly::platform::win
