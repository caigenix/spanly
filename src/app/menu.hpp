// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_MENU_HPP_
#define APP_MENU_HPP_
// The menu bar / tray menu: status, which device to use, settings and updates.
// First launch: open at login, and a guide to the permissions the app needs.

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "app/i18n.hpp"
#include "app/options.hpp"
#include "app/settings.hpp"
#include "platform/platform.hpp"

namespace spanly
{

class Controller;
class Updater;
class Viewer;

class Menu
{
 public:
  /// Makes the tray icon that shows the menu: platform::Tray::Create.
  using MakeTray = std::function<std::unique_ptr<platform::Tray>(
      std::function<std::vector<platform::MenuItem>()> build)>;

  /// Once the event loop runs: the icon shows at once.
  Menu(const Options& opts, Settings& settings, Controller& controller,
       Updater& updater, Viewer& viewer, Language text,
       const MakeTray& make_tray);
  void OnboardIfNeeded();

 private:
  std::vector<platform::MenuItem> Build();
  std::vector<platform::MenuItem> DeviceItems();
  std::vector<platform::MenuItem> SoundItems(const std::string& device);
  std::vector<platform::MenuItem> ModeItems();
  std::vector<platform::MenuItem> ResolutionItems();
  std::vector<platform::MenuItem> TextSizeItems();
  std::vector<platform::MenuItem> FrameRateItems();
  std::vector<platform::MenuItem> TouchItems();
  std::vector<platform::MenuItem> PairedItems();
  void Tick();
  /// The menu's first line, for the icon's tooltip: what is streaming,
  /// stopped or awaited, or the permissions it needs.
  std::string TrayTip(bool permissions) const;

  const Options& opts_;
  Settings& settings_;
  Controller& c_;
  Updater& updater_;
  Viewer& viewer_;
  const Language text_;
  std::unique_ptr<platform::Tray> tray_;
  std::set<std::string> offered_;  // devices already offered this session
};

}  // namespace spanly

#endif  // APP_MENU_HPP_
