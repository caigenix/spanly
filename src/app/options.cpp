// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/options.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>

#include "app/words.hpp"
#include "core/log.hpp"
#include "spanly/version.hpp"

namespace spanly
{

namespace
{

constexpr const char* kUsage =
    R"(usage: spanly [--hidpi | --standard] [--codec hevc|h264] [--position right|left|above|below|keep]
              [--display NAME] [--fps N] [--battery-fps N] [--bitrate MBPS] [--max-width PX] [--stats]
              [--no-usb] [--no-udp] [--no-restore-cursor] [--version] [spanly://LINK]
Options override the menu settings for this run only. A spanly:// link (show-device, hide-device)
goes to Spanly if it is already running.
  --hidpi        always use a Retina virtual display (Automatic: Retina over USB)
  --standard     always use a non-Retina display at half the device's resolution
  --codec        hevc (default; h264 if the device can't decode HEVC) or h264
  --position     right|left|above|below next to the main display, or keep
  --display      stream an existing display with this name instead of creating a virtual one
  --fps          frame rate for every device (default: each device's, Automatic = 60)
  --battery-fps  Automatic frame rate on battery (default 30; 0 = same as on power)
  --bitrate      video bitrate in Mbit/s (default 40 over USB, 12 over Wi-Fi)
  --stats        log frame rate, latency and bitrate every 5 seconds
  --max-width    downscale if the display is wider than this many pixels
  --no-usb       don't use USB accessory mode
  --no-udp       keep Wi-Fi video on TCP (by default it goes over UDP when the device can take it)
  --no-restore-cursor  leave the cursor on the device after a touch
)";

double Number(const char* s)
{
  return s ? std::strtod(s, nullptr) : 0;
}

/// `value` is none of the words `option` takes: a mistake to tell, not to guess
/// at.
std::nullopt_t Refuse(std::string_view option, std::string_view value,
                      int& exit_code)
{
  Log("{} can't be {}", option, value);
  exit_code = 2;
  return std::nullopt;
}

/// Whether `option` is one that takes a value: a word or number after it.
bool TakesValue(std::string_view option)
{
  constexpr std::array<std::string_view, 7> kWithValue = {
      "--display", "--codec",   "--battery-fps", "--position",
      "--fps",     "--bitrate", "--max-width"};
  return std::ranges::find(kWithValue, option) != kWithValue.end();
}

}  // namespace

std::optional<Options> Options::Parse(int argc, char** argv, int& exit_code)
{
  Options o;
  for (int i = 1; i < argc; ++i)
  {
    std::string_view a = argv[i];
    const char* next = i + 1 < argc ? argv[i + 1] : nullptr;
    auto take = [&] {
      ++i;
      return next;
    };
    if (a == "--display" && next)
    {
      o.display_name = take();
    }
    else if (a == "--hidpi")
    {
      o.hi_dpi = true;
    }
    else if (a == "--standard")
    {
      o.hi_dpi = false;
    }
    else if (a == "--codec" && next)
    {
      auto codec = FromWord<platform::Codec>(take());
      if (!codec)
      {
        return Refuse(a, next, exit_code);
      }
      o.codec = *codec;
    }
    else if (a == "--battery-fps" && next)
    {
      o.battery_fps = static_cast<int>(Number(take()));
    }
    else if (a == "--stats")
    {
      o.stats = true;
    }
    else if (a == "--position" && next)
    {
      o.position = FromWord<platform::Placement>(take());
      if (!o.position)
      {
        return Refuse(a, next, exit_code);
      }
    }
    else if (a == "--fps" && next)
    {
      o.fps = static_cast<int>(Number(take()));
    }
    else if (a == "--bitrate" && next)
    {
      o.bitrate_mbps = Number(take());
    }
    else if (a == "--max-width" && next)
    {
      o.max_width = static_cast<int>(Number(take()));
    }
    else if (a == "--no-restore-cursor")
    {
      o.restore_cursor = false;
    }
    else if (a == "--no-usb")
    {
      o.usb = false;
    }
    else if (a == "--no-udp")
    {
      o.udp = false;
    }
    else if (a == "--version")
    {
      (void)std::printf("spanly %.*s\n", static_cast<int>(kVersion.size()),
                        kVersion.data());
      exit_code = 0;
      return std::nullopt;
    }
    else if (a == "-h" || a == "--help")
    {
      (void)std::fputs(kUsage, stdout);
      exit_code = 0;
      return std::nullopt;
    }
    else if (a.starts_with("spanly:"))
    {
      o.url = std::string(a);
    }
    else if (a.starts_with("-psn_"))
    {
      // macOS may pass a process serial number.
      continue;
    }
    else if (TakesValue(a))
    {
      Log("{} needs a value (spanly --help)", a);
      exit_code = 2;
      return std::nullopt;
    }
    else
    {
      Log("unknown option {} (spanly --help lists them)", a);
      exit_code = 2;
      return std::nullopt;
    }
  }
  return o;
}

}  // namespace spanly
