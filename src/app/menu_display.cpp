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

namespace spanly {

using platform::MenuItem;

namespace {

ChoiceList<Quality> Resolutions() {
  // TRANSLATORS: a choice under Resolution (Text Size has its own Automatic).
  std::string automatic = TrC("resolution", "Automatic");
#ifdef _WIN32
  // Windows scales by text size instead: Standard is half the pixels each way.
  return {{Quality::kAuto, automatic},
          {Quality::kRetina, Tr("Full (sharpest)")},
          {Quality::kStandard, Tr("Half (larger, lightest)")}};
#else
  return {{Quality::kAuto, automatic},
          {Quality::kRetina, Tr("Retina (sharpest)")},
          {Quality::kStandard, Tr("Standard (lightest)")}};
#endif
}

std::vector<std::shared_ptr<DeviceSession>> Connected(const Controller& c,
                                                      bool extending = false) {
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
        std::vector<MenuItem>(const std::shared_ptr<DeviceSession>&)>& make) {
  std::vector<MenuItem> items;
  for (const auto& s : devices) {
    if (devices.size() > 1) items.push_back(MenuItem::Label(s->Name(), true));
    auto choices = make(s);
    items.insert(items.end(), choices.begin(), choices.end());
  }
  return items;
}

}  // namespace

/// Resolution, for each connected device (and for the next new one), or with
/// none connected, for new devices.
std::vector<MenuItem> Menu::ResolutionItems() {
  auto devices = Connected(c_);
  if (devices.empty()) {
    return Choices(Resolutions(), settings_.quality(),
                   [this](Quality q) { settings_.set_quality(q); });
  }
  return PerDevice(devices, [this](const auto& s) {
    std::weak_ptr<DeviceSession> weak = s;
    return Choices(Resolutions(), settings_.QualityFor(s->Id()),
                   [this, weak](Quality q) {
                     auto s = weak.lock();
                     if (!s) return;
                     settings_.set_quality(q);  // and the next
                     c_.SetDisplayOptions(s, q, settings_.TextSizeFor(s->Id()),
                                          settings_.FrameRateFor(s->Id()));
                   });
  });
}

/// Text size of each connected device's screen (they keep it for next time).
std::vector<MenuItem> Menu::TextSizeItems() {
  auto devices = Connected(c_, true);
  if (devices.empty())
    return {MenuItem::Label(Tr("Connect a device in Extend mode to choose"))};
  // TRANSLATORS: a choice under Text Size (Resolution has its own Automatic).
  const std::string automatic = TrC("text size", "Automatic");
  ChoiceList<int> sizes;
  std::ranges::transform(
      kTextSizes, std::back_inserter(sizes), [&automatic](int percent) {
        return std::pair(percent,
                         percent == 0 ? automatic : Trf("{}%", percent));
      });
  return PerDevice(devices, [this, sizes](const auto& s) {
    std::weak_ptr<DeviceSession> weak = s;
    return Choices(
        sizes, settings_.TextSizeFor(s->Id()), [this, weak](int percent) {
          auto s = weak.lock();
          if (!s) return;
          c_.SetDisplayOptions(s, settings_.QualityFor(s->Id()), percent,
                               settings_.FrameRateFor(s->Id()));
        });
  });
}

/// Frames per second for each connected device: Automatic (60, 30 on battery),
/// or a fixed rate up to what its screen shows.
std::vector<MenuItem> Menu::FrameRateItems() {
  auto devices = Connected(c_);
  if (devices.empty())
    return {MenuItem::Label(Tr("Connect a device to choose"))};
  if (opts_.fps) {
    return {
        MenuItem::Label(Trf("{} fps (set on the command line)", *opts_.fps))};
  }
  return PerDevice(devices, [this](const auto& s) {
    constexpr int kLighterFps = 30;
    ChoiceList<int> rates;
    for (int fps : kFrameRates) {
      if (fps > s->MaxFps()) continue;
      rates.emplace_back(fps, fps == 0 ? Tr("Automatic (60, or 30 on battery)")
                              : fps == kLighterFps ? Tr("30 fps (lighter)")
                                                   : Trf("{} fps", fps));
    }
    std::weak_ptr<DeviceSession> weak = s;
    return Choices(rates, settings_.FrameRateFor(s->Id()),
                   [this, weak](int fps) {
                     auto s = weak.lock();
                     if (!s) return;
                     c_.SetDisplayOptions(s, settings_.QualityFor(s->Id()),
                                          settings_.TextSizeFor(s->Id()), fps);
                   });
  });
}

/// Windows: touches as Windows' own (its pinch, edge swipes and touch
/// keyboard), or as mouse gestures (scrolling with momentum, as on a Mac).
std::vector<MenuItem> Menu::TouchItems() {
  return Choices<bool>({{true, Tr("Windows Touch (pinch, swipe from edges)")},
                        {false, Tr("Mouse Gestures (scroll with momentum)")}},
                       settings_.native_touch(),
                       [this](bool on) { c_.SetNativeTouch(on); });
}

}  // namespace spanly
