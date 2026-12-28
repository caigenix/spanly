// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// How a device's stream is tuned: its display's resolution, the bitrate (and
// how it adapts), the frame rate and the codec.
#include <algorithm>

#include "app/host/session.hpp"
#include "core/log.hpp"

namespace spanly
{

using platform::Codec;

namespace
{

/// Bitrates in Mbit/s: where each link starts, and the most Wi-Fi rises to.
constexpr double kUsbMbps = 40;
constexpr double kWifiMbps = 12;
constexpr double kWifiMaxMbps = 30;
/// The most frames per second, where displays go faster than the standard.
constexpr int kMaxFrameRate = 120;

}  // namespace

bool DeviceSession::WantHiDpi() const
{
  // One kind of display: asking for another would replace it at every HELLO
  // (the device turned, or came back over another link).
  if (!platform::Supports(platform::Feature::kHiDpi))
  {
    return false;
  }
  if (opts_.hi_dpi)
  {
    return *opts_.hi_dpi;
  }
  switch (settings_.QualityFor(id_))
  {
    case Quality::kRetina:
      return true;
    case Quality::kStandard:
      return false;
    case Quality::kAuto:
      // Keep the display (rebuilding it would scatter its windows).
      if (virtual_)
      {
        return virtual_->HiDpi();
      }
      // Text size set on its own (Windows): all the pixels, as a first link is
      // often Wi-Fi for a moment before USB (Wi-Fi scales down: StreamSize).
      if (platform::Supports(platform::Feature::kTextSize))
      {
        return true;
      }
      return OnUsb();  // Retina needs the bandwidth of the raw USB link
  }
  return false;
}

/// Starting bitrate. USB carries ~55 Mbit/s before frames back up (Redmi Pad 2,
/// full-screen noise).
double DeviceSession::BitrateMbps() const
{
  if (opts_.bitrate_mbps)
  {
    return *opts_.bitrate_mbps;
  }
  return OnUsb() ? kUsbMbps : kWifiMbps;
}

/// Wi-Fi varies from a crowded 2.4 GHz channel to fast 5 GHz: it starts low and
/// finds its level.
double DeviceSession::MaxBitrateMbps() const
{
  if (opts_.bitrate_mbps)
  {
    return *opts_.bitrate_mbps;
  }
  return OnWifi() ? kWifiMaxMbps : BitrateMbps();
}

/// The device's chosen frame rate, or Automatic: 60, or the battery rate while
/// on battery. --fps overrides the choice.
int DeviceSession::CurrentFps() const
{
  const auto& o = opts_;
  int chosen = o.fps.value_or(settings_.FrameRateFor(id_));
  int fps = chosen > 0 ? chosen : platform::kStandardRefresh;
  if (chosen <= 0 && host_.OnBattery() && o.battery_fps > 0)
  {
    fps = std::min(fps, o.battery_fps);
  }
  return std::clamp(fps, 1, MaxFps());
}

/// No faster than the device's screen refreshes, nor than this computer's
/// virtual displays can (60 Hz but on the Mac).
int DeviceSession::MaxFps() const
{
  int screen = last_hello_ ? last_hello_->refresh : Hello::kUsualRefresh;
  bool high = platform::Supports(platform::Feature::kHighFrameRate);
  return std::min(screen, high ? kMaxFrameRate : platform::kStandardRefresh);
}

/// The virtual display refreshes at least as often as it is captured.
int DeviceSession::DisplayRefresh() const
{
  return std::max(platform::kStandardRefresh, CurrentFps());
}

platform::Codec DeviceSession::WantedCodec() const
{
  return device_hevc_ && !hevc_failed_ ? opts_.codec : Codec::kH264;
}

void DeviceSession::AdaptBitrate()
{
  auto s = stream();
  if (!s || !link()->Connected())
  {
    return;
  }
  auto target = spanly::AdaptBitrate(current_bitrate_, MaxBitrateMbps(),
                                     flow_.TakeWindow());
  if (!target)
  {
    return;
  }
  current_bitrate_ = *target;
  s->SetBitrate(this, BitsPerSecond(*target));
  if (opts_.stats)
  {
    Log("{}: bitrate -> {:.1f} Mbit/s", Name(), *target);
  }
}

}  // namespace spanly
