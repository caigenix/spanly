// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// How a tablet's stream is tuned: its display's resolution, the bitrate (and
// how it adapts), the frame rate and the codec.
#include <algorithm>

#include "app/host/controller.hpp"
#include "app/host/session.hpp"
#include "core/log.hpp"

namespace spanly {

using platform::Codec;

bool TabletSession::WantHiDpi() const {
  if (c_.Opts().hi_dpi) return *c_.Opts().hi_dpi;
  switch (c_.settings().QualityFor(id_)) {
    case Quality::kRetina:
      return true;
    case Quality::kStandard:
      return false;
    case Quality::kAuto:
      // Keep the display (rebuilding it would scatter its windows).
      if (virtual_) return virtual_->HiDpi();
      // Text size set on its own (Windows): all the pixels, as a first link is
      // often Wi-Fi for a moment before USB (Wi-Fi scales down: StreamSize).
      if (platform::Supports(platform::Feature::kTextSize)) return true;
      return OnUsb();  // Retina needs the bandwidth of the raw USB link
  }
  return false;
}

/// Starting bitrate. USB carries ~55 Mbit/s before frames back up (Redmi Pad 2,
/// full-screen noise).
double TabletSession::BitrateMbps() const {
  if (c_.Opts().bitrate_mbps) return *c_.Opts().bitrate_mbps;
  return OnUsb() ? 40 : 12;
}

/// Wi-Fi varies from a crowded 2.4 GHz channel to fast 5 GHz: it starts low and
/// finds its level.
double TabletSession::MaxBitrateMbps() const {
  if (c_.Opts().bitrate_mbps) return *c_.Opts().bitrate_mbps;
  return OnWifi() ? 30 : BitrateMbps();
}

/// The tablet's chosen frame rate, or Automatic: 60, or the battery rate while
/// on battery. --fps overrides the choice.
int TabletSession::CurrentFps() const {
  const auto& o = c_.Opts();
  int chosen = o.fps.value_or(c_.settings().FrameRateFor(id_));
  int fps = chosen > 0 ? chosen : 60;
  if (chosen <= 0 && c_.OnBattery() && o.battery_fps > 0)
    fps = std::min(fps, o.battery_fps);
  return std::clamp(fps, 1, MaxFps());
}

/// No faster than the tablet's screen refreshes, nor than this computer's
/// virtual displays can (60 Hz but on the Mac).
int TabletSession::MaxFps() const {
  int screen = last_hello_ ? last_hello_->refresh : 60;
  bool high = platform::Supports(platform::Feature::kHighFrameRate);
  return std::min(screen, high ? 120 : 60);
}

/// The virtual display refreshes at least as often as it is captured.
int TabletSession::DisplayRefresh() const { return std::max(60, CurrentFps()); }

platform::Codec TabletSession::WantedCodec() const {
  return c_.Opts().codec == "hevc" && tablet_hevc_ && !hevc_failed_
             ? Codec::kHevc
             : Codec::kH264;
}

void TabletSession::AdaptBitrate() {
  auto s = stream();
  if (!s || !link()->Connected()) return;
  auto target = spanly::AdaptBitrate(current_bitrate_, MaxBitrateMbps(),
                                     flow_.TakeWindow());
  if (!target) return;
  current_bitrate_ = *target;
  s->SetBitrate(this, static_cast<int>(*target * 1'000'000));
  if (c_.Opts().stats) Log("{}: bitrate -> {:.1f} Mbit/s", Name(), *target);
}

}  // namespace spanly
