// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Spanly: use a device as a second screen for this computer.
#include <optional>
#include <utility>

#include "app/app.hpp"
#include "app/i18n.hpp"
#include "app/options.hpp"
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
  App app(std::move(*opts), platform::Store::Shared());
  return platform::RunApp([&app] { app.Start(); });
}

}  // namespace
}  // namespace spanly

int main(int argc, char** argv) { return spanly::Main(argc, argv); }
