// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_APP_OPTIONS_HPP_
#define SRC_APP_OPTIONS_HPP_
// Command-line options: they override the menu settings for one run.

#include <optional>
#include <string>

namespace spanly {

struct Options {
  // Stream an existing display instead of a virtual one.
  std::optional<std::string> display_name;
  // Unset: Retina over USB, standard over Wi-Fi.
  std::optional<bool> hi_dpi;
  std::string codec = "hevc";
  int battery_fps = 30;  // while on battery, Automatic (0 = same as on power)
  bool stats = false;
  std::optional<std::string> position;
  double linger_seconds = 10;
  std::optional<int> fps;  // instead of each tablet's frame rate
  std::optional<double> bitrate_mbps;
  int max_width = 0;
  std::optional<bool> restore_cursor;
  bool usb = true;
  bool udp = true;  // Wi-Fi video over UDP when the tablet can take it
  // Started at login: open Spanly again if it crashes (platform::KeepRunning).
  bool keep_running = false;
  // A spanly:// link to open (handed to the running app, if any)
  std::optional<std::string> url;

  /// Nothing when the app should exit right away (--help, --version, an unknown
  /// option), with the exit code in `exit_code`.
  static std::optional<Options> Parse(int argc, char** argv, int& exit_code);
};

}  // namespace spanly

#endif  // SRC_APP_OPTIONS_HPP_
