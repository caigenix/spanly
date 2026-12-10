// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_APP_MENU_HPP_
#define SRC_APP_MENU_HPP_
// The menu bar / tray menu: status, which tablet to use, settings and updates.
// First launch: open at login, and a guide to the permissions the app needs.

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "platform/platform.hpp"

namespace spanly {

class Controller;
class Updater;

class Menu {
 public:
  Menu(Controller& controller, Updater& updater);
  static void OnboardIfNeeded();

 private:
  std::vector<platform::MenuItem> Build();
  std::vector<platform::MenuItem> TabletItems();
  std::vector<platform::MenuItem> SoundItems(const std::string& device);
  std::vector<platform::MenuItem> ModeItems();
  std::vector<platform::MenuItem> ResolutionItems();
  std::vector<platform::MenuItem> TextSizeItems();
  std::vector<platform::MenuItem> FrameRateItems();
  std::vector<platform::MenuItem> TouchItems();
  std::vector<platform::MenuItem> PairedItems();
  void Tick();

  Controller& c_;
  Updater& updater_;
  std::unique_ptr<platform::Tray> tray_;
  std::set<std::string> offered_;  // tablets already offered this session
};

}  // namespace spanly

#endif  // SRC_APP_MENU_HPP_
