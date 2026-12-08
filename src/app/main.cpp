// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Spanly: use a tablet or phone as a second screen for this computer.
#include <memory>
#include <string>
#include <utility>

#include "app/controller.hpp"
#include "app/menu.hpp"
#include "core/log.hpp"
#include "platform/platform.hpp"

namespace spanly {
namespace {

int Main(int argc, char** argv) {
  int exit_code = 0;
  std::optional<Options> opts = Options::Parse(argc, argv, exit_code);
  if (!opts) return exit_code;
  if (opts->keep_running) {
    if (auto code = platform::KeepRunning()) return *code;
  }
  // One Spanly per user.
  if (platform::HandOffToRunningApp(opts->url.value_or(""))) return 0;
  SetLogFile(platform::LogFilePath());
  // In case an earlier run stopped while muting them.
  platform::RestoreSpeakers();
  auto controller = std::make_unique<Controller>(std::move(*opts));
  std::unique_ptr<Menu> menu;
  return platform::RunApp([&] {
    controller->Start();
    platform::OnOpenUrl(
        [&](const std::string& url) { controller->OpenUrl(url); });
    if (auto url = controller->Opts().url) controller->OpenUrl(*url);
    menu = std::make_unique<Menu>(*controller);
    Menu::OnboardIfNeeded();
  });
}

}  // namespace
}  // namespace spanly

int main(int argc, char** argv) { return spanly::Main(argc, argv); }
