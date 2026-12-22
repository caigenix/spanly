// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Spanly: use a tablet or phone as a second screen for this computer.
#include <memory>
#include <string>
#include <utility>

#include "app/host/controller.hpp"
#include "app/i18n.hpp"
#include "app/menu.hpp"
#include "app/updater.hpp"
#include "app/viewer/viewer.hpp"
#include "core/log.hpp"
#include "platform/platform.hpp"

namespace spanly {
namespace {

int Main(int argc, char** argv) {
  int exit_code = 0;
  std::optional<Options> opts = Options::Parse(argc, argv, exit_code);
  if (!opts) return exit_code;
  // Started again after a crash, where the system doesn't do that.
  if (auto code = platform::KeepRunning()) return *code;
  // One Spanly per user.
  if (platform::HandOffToRunningApp(opts->url.value_or(""))) return 0;
  SetLogFile(platform::LogFilePath());
  SetLanguages(platform::PreferredLanguages());  // the menu's language
  // In case an earlier run stopped while muting them.
  platform::RestoreSpeakers();
  auto controller = std::make_unique<Controller>(std::move(*opts));
  std::unique_ptr<Updater> updater;  // before the menu, which shows it
  std::unique_ptr<Menu> menu;
  std::unique_ptr<Viewer> viewer;  // this computer showing another one
  return platform::RunApp([&] {
    controller->Start();
    platform::OnOpenUrl(
        [&](const std::string& url) { controller->OpenUrl(url); });
    if (auto url = controller->Opts().url) controller->OpenUrl(*url);
    viewer = std::make_unique<Viewer>(controller->settings().computer_id(),
                                      Controller::PairingName());
    viewer->Start();
    // A new version waits while a device is connected or shown.
    updater = std::make_unique<Updater>(
        controller->settings(), [c = controller.get()] {
          return !c->Sessions().empty() || c->Sharing();
        });
    updater->Start();
    menu = std::make_unique<Menu>(*controller, *updater);
    Menu::OnboardIfNeeded();
  });
}

}  // namespace
}  // namespace spanly

int main(int argc, char** argv) { return spanly::Main(argc, argv); }
