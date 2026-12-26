// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_OPTIONS_HPP_
#define APP_OPTIONS_HPP_
// Command-line options: they override the menu settings for one run.

#include <optional>
#include <string>

namespace spanly {

struct Options {
  static constexpr int kBatteryFps = 30;
  static constexpr double kLingerSeconds = 10;

  // Stream an existing display instead of a virtual one.
  std::optional<std::string> display_name;
  // Unset: Retina over USB, standard over Wi-Fi.
  std::optional<bool> hi_dpi;
  std::string codec = "hevc";
  // While on battery, on Automatic; 0: the same as on power.
  int battery_fps = kBatteryFps;
  bool stats = false;
  std::optional<std::string> position;
  double linger_seconds = kLingerSeconds;
  std::optional<int> fps;  // instead of each device's frame rate
  std::optional<double> bitrate_mbps;
  int max_width = 0;
  std::optional<bool> restore_cursor;
  bool usb = true;
  bool udp = true;  // Wi-Fi video over UDP when the device can take it
  // A spanly:// link to open (handed to the running app, if any)
  std::optional<std::string> url;

  /// Nothing when the app should exit right away (--help, --version, an unknown
  /// option), with the exit code in `exit_code`.
  static std::optional<Options> Parse(int argc, char** argv, int& exit_code);
};

}  // namespace spanly

#endif  // APP_OPTIONS_HPP_
