// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The menu's display settings, for each connected device (or, with none
// connected, for the next new one): resolution, text size, frame rate, and on
// Windows how touches arrive.
#include <algorithm>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "app/host/controller.hpp"
#include "app/host/session.hpp"
#include "app/i18n.hpp"
#include "app/menu.hpp"
#include "app/menu_choices.hpp"

namespace spanly
{

using platform::MenuItem;

namespace
{

ChoiceList<Quality> Resolutions(const Language& text)
{
  // TRANSLATORS: a choice under Resolution (Text Size has its own Automatic).
  std::string automatic = text.TrC("resolution", "Automatic");
  // All the pixels either way; Automatic sends fewer over Wi-Fi.
  if (!platform::Supports(platform::Feature::kHiDpi))
  {
    return {{Quality::kAuto, automatic},
            {Quality::kRetina, text.Tr("Full (sharpest)")}};
  }
#ifdef _WIN32
  // Windows scales by text size instead: Standard is half the pixels each way.
  return {{Quality::kAuto, automatic},
          {Quality::kRetina, text.Tr("Full (sharpest)")},
          {Quality::kStandard, text.Tr("Half (larger, lightest)")}};
#else
  return {{Quality::kAuto, automatic},
          {Quality::kRetina, text.Tr("Retina (sharpest)")},
          {Quality::kStandard, text.Tr("Standard (lightest)")}};
#endif
}

std::vector<std::shared_ptr<DeviceSession>> Connected(const Controller& c,
                                                      bool extending = false)
{
  std::vector<std::shared_ptr<DeviceSession>> devices;
  std::ranges::copy_if(
      c.Sessions(), std::back_inserter(devices), [extending](const auto& s) {
        return s->link()->Connected() && (!extending || !s->Mirroring());
      });
  return devices;
}

/// Each device's choices under its name (when there are several): `make`
/// gives one device's.
std::vector<MenuItem> PerDevice(
    const std::vector<std::shared_ptr<DeviceSession>>& devices,
    const std::function<
        std::vector<MenuItem>(const std::shared_ptr<DeviceSession>&)>& make)
{
  std::vector<MenuItem> items;
  for (const auto& s : devices)
  {
    if (devices.size() > 1)
    {
      items.push_back(MenuItem::Label(s->Name(), true));
    }
    auto choices = make(s);
    items.insert(items.end(), choices.begin(), choices.end());
  }
  return items;
}

}  // namespace

/// Resolution, for each connected device (and for the next new one), or with
/// none connected, for new devices.
std::vector<MenuItem> Menu::ResolutionItems()
{
  auto devices = Connected(c_);
  if (devices.empty())
  {
    return Choices(Resolutions(text_), settings_.quality(),
                   [this](Quality q) { settings_.set_quality(q); });
  }
  return PerDevice(devices, [this](const auto& s) {
    std::weak_ptr<DeviceSession> weak = s;
    return Choices(Resolutions(text_), settings_.QualityFor(s->Id()),
                   [this, weak](Quality q) {
                     auto device = weak.lock();
                     if (!device)
                     {
                       return;
                     }
                     settings_.set_quality(q);  // and the next
                     c_.SetDisplayOptions(device, q,
                                          settings_.TextSizeFor(device->Id()),
                                          settings_.FrameRateFor(device->Id()));
                   });
  });
}

/// Text size of each connected device's screen (they keep it for next time).
std::vector<MenuItem> Menu::TextSizeItems()
{
  auto devices = Connected(c_, true);
  if (devices.empty())
  {
    return {
        MenuItem::Label(text_.Tr("Connect a device in Extend mode to choose"))};
  }
  // TRANSLATORS: a choice under Text Size (Resolution has its own Automatic).
  const std::string automatic = text_.TrC("text size", "Automatic");
  ChoiceList<int> sizes;
  std::ranges::transform(
      kTextSizes, std::back_inserter(sizes), [this, &automatic](int percent) {
        return std::pair(percent,
                         percent == 0 ? automatic : text_.Trf("{}%", percent));
      });
  return PerDevice(devices, [this, sizes](const auto& s) {
    std::weak_ptr<DeviceSession> weak = s;
    return Choices(
        sizes, settings_.TextSizeFor(s->Id()), [this, weak](int percent) {
          auto device = weak.lock();
          if (!device)
          {
            return;
          }
          c_.SetDisplayOptions(device, settings_.QualityFor(device->Id()),
                               percent, settings_.FrameRateFor(device->Id()));
        });
  });
}

/// Frames per second for each connected device: Automatic (60, 30 on battery),
/// or a fixed rate up to what its screen shows.
std::vector<MenuItem> Menu::FrameRateItems()
{
  auto devices = Connected(c_);
  if (devices.empty())
  {
    return {MenuItem::Label(text_.Tr("Connect a device to choose"))};
  }
  if (opts_.fps)
  {
    return {MenuItem::Label(
        text_.Trf("{} fps (set on the command line)", *opts_.fps))};
  }
  return PerDevice(devices, [this](const auto& s) {
    constexpr int kLighterFps = 30;
    ChoiceList<int> rates;
    for (int fps : kFrameRates)
    {
      if (fps > s->MaxFps())
      {
        continue;
      }
      rates.emplace_back(fps,
                         fps == 0 ? text_.Tr("Automatic (60, or 30 on battery)")
                         : fps == kLighterFps ? text_.Tr("30 fps (lighter)")
                                              : text_.Trf("{} fps", fps));
    }
    std::weak_ptr<DeviceSession> weak = s;
    return Choices(
        rates, settings_.FrameRateFor(s->Id()), [this, weak](int fps) {
          auto device = weak.lock();
          if (!device)
          {
            return;
          }
          c_.SetDisplayOptions(device, settings_.QualityFor(device->Id()),
                               settings_.TextSizeFor(device->Id()), fps);
        });
  });
}

/// Windows: touches as Windows' own (its pinch, edge swipes and touch
/// keyboard), or as mouse gestures (scrolling with momentum, as on a Mac).
std::vector<MenuItem> Menu::TouchItems()
{
  return Choices<bool>(
      {{true, text_.Tr("Windows Touch (pinch, swipe from edges)")},
       {false, text_.Tr("Mouse Gestures (scroll with momentum)")}},
      settings_.native_touch(), [this](bool on) { c_.SetNativeTouch(on); });
}

}  // namespace spanly
