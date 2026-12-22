// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The menu's display settings, for each connected tablet (or, with none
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

ChoiceList Resolutions() {
  // TRANSLATORS: a choice under Resolution (Text Size has its own Automatic).
  std::string automatic = TrC("resolution", "Automatic");
#ifdef _WIN32
  // Windows scales by text size instead: Standard is half the pixels each way.
  return {{"auto", automatic},
          {"retina", Tr("Full (sharpest)")},
          {"standard", Tr("Half (larger, lightest)")}};
#else
  return {{"auto", automatic},
          {"retina", Tr("Retina (sharpest)")},
          {"standard", Tr("Standard (lightest)")}};
#endif
}

std::vector<std::shared_ptr<TabletSession>> Connected(const Controller& c,
                                                      bool extending = false) {
  std::vector<std::shared_ptr<TabletSession>> tablets;
  std::ranges::copy_if(
      c.Sessions(), std::back_inserter(tablets), [extending](const auto& s) {
        return s->link()->Connected() && (!extending || !s->Mirroring());
      });
  return tablets;
}

/// Each tablet's choices under its name (when there are several): `make`
/// gives one tablet's.
std::vector<MenuItem> PerTablet(
    const std::vector<std::shared_ptr<TabletSession>>& tablets,
    const std::function<
        std::vector<MenuItem>(const std::shared_ptr<TabletSession>&)>& make) {
  std::vector<MenuItem> items;
  for (const auto& s : tablets) {
    if (tablets.size() > 1) items.push_back(MenuItem::Label(s->Name(), true));
    auto choices = make(s);
    items.insert(items.end(), choices.begin(), choices.end());
  }
  return items;
}

}  // namespace

/// Resolution, for each connected tablet (and for the next new one), or with
/// none connected, for new tablets.
std::vector<MenuItem> Menu::ResolutionItems() {
  auto tablets = Connected(c_);
  if (tablets.empty()) {
    return Choices(Resolutions(), QualityValue(c_.settings().quality()),
                   [this](const std::string& v) {
                     c_.settings().set_quality(QualityOf(v));
                   });
  }
  return PerTablet(tablets, [this](const auto& s) {
    std::weak_ptr<TabletSession> weak = s;
    return Choices(Resolutions(),
                   QualityValue(c_.settings().QualityFor(s->Id())),
                   [this, weak](const std::string& v) {
                     auto s = weak.lock();
                     if (!s) return;
                     c_.settings().set_quality(QualityOf(v));  // and the next
                     c_.SetDisplayOptions(s, QualityOf(v),
                                          c_.settings().TextSizeFor(s->Id()),
                                          c_.settings().FrameRateFor(s->Id()));
                   });
  });
}

/// Text size of each connected tablet's screen (they keep it for next time).
std::vector<MenuItem> Menu::TextSizeItems() {
  auto tablets = Connected(c_, true);
  if (tablets.empty())
    return {MenuItem::Label(Tr("Connect a device in Extend mode to choose"))};
  // TRANSLATORS: a choice under Text Size (Resolution has its own Automatic).
  const std::string automatic = TrC("text size", "Automatic");
  ChoiceList sizes;
  std::ranges::transform(
      kTextSizes, std::back_inserter(sizes), [&automatic](int percent) {
        return std::pair(std::to_string(percent),
                         percent == 0 ? automatic : Trf("{}%", percent));
      });
  return PerTablet(tablets, [this, sizes](const auto& s) {
    std::weak_ptr<TabletSession> weak = s;
    return Choices(sizes, std::to_string(c_.settings().TextSizeFor(s->Id())),
                   [this, weak](const std::string& v) {
                     auto s = weak.lock();
                     if (!s) return;
                     c_.SetDisplayOptions(s, c_.settings().QualityFor(s->Id()),
                                          std::stoi(v),
                                          c_.settings().FrameRateFor(s->Id()));
                   });
  });
}

/// Frames per second for each connected tablet: Automatic (60, 30 on battery),
/// or a fixed rate up to what its screen shows.
std::vector<MenuItem> Menu::FrameRateItems() {
  auto tablets = Connected(c_);
  if (tablets.empty())
    return {MenuItem::Label(Tr("Connect a device to choose"))};
  if (c_.Opts().fps) {
    return {MenuItem::Label(
        Trf("{} fps (set on the command line)", *c_.Opts().fps))};
  }
  return PerTablet(tablets, [this](const auto& s) {
    ChoiceList rates;
    for (int fps : kFrameRates) {
      if (fps > s->MaxFps()) continue;
      rates.emplace_back(std::to_string(fps),
                         fps == 0    ? Tr("Automatic (60, or 30 on battery)")
                         : fps == 30 ? Tr("30 fps (lighter)")
                                     : Trf("{} fps", fps));
    }
    std::weak_ptr<TabletSession> weak = s;
    return Choices(rates, std::to_string(c_.settings().FrameRateFor(s->Id())),
                   [this, weak](const std::string& v) {
                     auto s = weak.lock();
                     if (!s) return;
                     c_.SetDisplayOptions(s, c_.settings().QualityFor(s->Id()),
                                          c_.settings().TextSizeFor(s->Id()),
                                          std::stoi(v));
                   });
  });
}

/// Windows: touches as Windows' own (its pinch, edge swipes and touch
/// keyboard), or as mouse gestures (scrolling with momentum, as on a Mac).
std::vector<MenuItem> Menu::TouchItems() {
  return Choices(
      Translated({{"windows", "Windows Touch (pinch, swipe from edges)"},
                  {"mouse", "Mouse Gestures (scroll with momentum)"}}),
      c_.settings().native_touch() ? "windows" : "mouse",
      [this](const std::string& v) { c_.SetNativeTouch(v == "windows"); });
}

}  // namespace spanly
