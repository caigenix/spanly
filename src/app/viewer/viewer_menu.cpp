// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// "Show Another Computer's Screen", the viewer's submenu: the paired computers
// to show (those nearby, and those with an address of their own), the ones
// open to pairing, and while one is shown, its choices.
#include <algorithm>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "app/i18n.hpp"
#include "app/menu_choices.hpp"
#include "app/viewer/viewer.hpp"

namespace spanly
{

using platform::MenuItem;

std::vector<MenuItem> Viewer::MenuItems()
{
  if (session_)
  {
    return SessionItems();
  }
  std::vector<MenuItem> m;
  std::vector<NearbyHost> nearby = discovery_->Nearby();
  std::vector<ViewerHost> paired = hosts_->List();
  for (const auto& h : paired)
  {
    auto at = AddressOf(h);
    bool here = std::ranges::any_of(
        nearby, [&](const NearbyHost& n) { return n.id == h.id; });
    std::string title =
        here || !at ? h.name : text_.Trf("{} (at {})", h.name, h.address);
    // Std::function owns it (analyzer false positive)
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    m.push_back(MenuItem::Item(
        title,
        [this, h] {
          if (auto a = AddressOf(h))
          {
            Connect({h.id, *a, false});
          }
        },
        false, at.has_value() && !connecting_));
  }
  for (const auto& n : nearby)
  {
    if (!n.pairable || hosts_->Find(n.id))
    {
      continue;
    }
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    m.push_back(MenuItem::Item(
        text_.Trf("Pair with {}…", n.name), [this, n] { Pair(n); }, false,
        !pairing_));
  }
  if (m.empty())
  {
    m.push_back(MenuItem::Label(text_.Tr("No computers nearby")));
    m.push_back(MenuItem::Label(text_.Tr(
        "To pair, choose Paired Devices › Pair a Device over Wi-Fi… on "
        "the other computer")));
  }
  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Item(
      text_.Tr("Connect by Address…"), [this] { ConnectByAddress(); }, false,
      !connecting_));
  m.push_back(MenuItem::Item(
      text_.Tr("Full Screen"), [this] { SetFullScreen(!full_screen_); },
      full_screen_));
  if (!paired.empty())
  {
    auto item = [this](const ViewerHost& h) {
      // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
      return MenuItem::Item(text_.Trf("{}…", h.name), [this, h] { Forget(h); });
    };
    std::vector<MenuItem> forget;
    forget.reserve(paired.size());
    std::ranges::transform(paired, std::back_inserter(forget), item);
    m.push_back(MenuItem::Submenu(text_.Tr("Forget"), std::move(forget)));
  }
  return m;
}

std::vector<MenuItem> Viewer::SessionItems()
{
  std::vector<MenuItem> m;
  std::string name = session_->HostName();
  m.push_back(MenuItem::Label(session_->Connected()
                                  ? text_.Trf("Showing {}", name)
                                  : text_.Trf("Reconnecting to {}…", name),
                              true));
  m.push_back(MenuItem::Item(text_.Trf("Stop Showing {}", name),
                             [this] { StopShowing(); }));
  m.push_back(MenuItem::Item(
      text_.Tr("Full Screen"), [this] { SetFullScreen(!full_screen_); },
      full_screen_));
  HostChoices c = session_->Choices();
  if ((c.modes & 3U) == 3U)
  {
    m.push_back(MenuItem::Separator());
    m.push_back(MenuItem::Item(
        text_.Tr("Extend (separate second screen)"),
        [this] {
          if (session_)
          {
            session_->SetMode(Mode::kExtend);
          }
        },
        c.mode == Mode::kExtend));
    m.push_back(MenuItem::Item(
        text_.Tr("Mirror (same as the main screen)"),
        [this] {
          if (session_)
          {
            session_->SetMode(Mode::kMirror);
          }
        },
        c.mode == Mode::kMirror));
  }
  if (c.known && (c.can_choose & 1U) != 0)
  {
    // The other computer's choices, as its own Resolution menu words them.
    const ChoiceList<Quality> resolutions = {
        {Quality::kAuto, text_.TrC("resolution", "Automatic")},
        {Quality::kRetina, text_.Tr("Full (sharpest)")},
        {Quality::kStandard, text_.Tr("Half (larger, lightest)")}};
    m.push_back(
        MenuItem::Submenu(text_.Tr("Resolution"),
                          Choices(resolutions, c.resolution, [this](Quality q) {
                            if (session_)
                            {
                              session_->SetResolution(q);
                            }
                          })));
  }
  return m;
}

}  // namespace spanly
