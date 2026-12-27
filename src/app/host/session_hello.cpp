// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A device announcing itself (HELLO): make or reshape its display, or just
// resume the stream.
#include <algorithm>
#include <memory>

#include "app/host/session.hpp"
#include "core/log.hpp"

namespace spanly
{

namespace
{

/// Before starting the pipeline again, for a burst of changes to become one
/// restart: in another codec, on another display, and once a turned one has
/// its new mode.
constexpr double kCodecSeconds = 0.2;
constexpr double kSettleSeconds = 0.1;
constexpr double kTurnedSeconds = 0.3;
/// What the OS needs to publish a display's modes and geometry, or to remove
/// one.
constexpr double kDisplaySeconds = 0.5;

/// MODE: the choices offered, and a flag.
constexpr uint8_t kExtendChoice = 1U << 0U;
constexpr uint8_t kMirrorChoice = 1U << 1U;
constexpr uint8_t kWantsTouches = 1U << 1U;  // every finger as it is
/// DISPLAY_OPTIONS: what can be chosen.
constexpr uint8_t kResolutionChoice = 1U << 0U;
constexpr uint8_t kTextSizeChoice = 1U << 1U;
constexpr uint8_t kFrameRateChoice = 1U << 2U;

}  // namespace

void DeviceSession::OnHello(const Hello& h)
{
  last_hello_ = h;
  ++teardown_generation_;
  if (paused_)  // reconnecting doesn't undo the user's "stop sharing"
  {
    link()->Send(Msg::kStreamStop);
    SendDisplay(false);
    return;
  }
  bool hevc = (h.caps & kCanHevc) != 0;
  if (hevc != device_hevc_)
  {
    device_hevc_ = hevc;
    if (stream() && codec() != WantedCodec())
    {
      size_ = {// Force a SIZE (with the new codec) once the pipeline restarts.
               0, 0};
      Reschedule(kCodecSeconds, false);  // into a stream in that codec
      return;
    }
  }
  if (opts_.display_name || Mirroring())
  {
    virtual_.reset();
    if (size_.first > 0)
    {
      FollowLink();
    }
    else
    {
      size_ = {0, 0};
      Reschedule(kSettleSeconds,
                 false);  // another device's stream of it will do
    }
    return;
  }
  // as the device is held: landscape or portrait
  int tw = h.w;
  int th = h.h;
  if (virtual_ && virtual_->HiDpi() == WantHiDpi() &&
      virtual_->DeviceW() == th && virtual_->DeviceH() == tw)
  {
    // The device turned: reshape the same display so its windows stay on it.
    if (virtual_->Resize(tw, th))
    {
      Log("{} rotated: display is now {}x{}", Name(), tw, th);
      size_ = {0, 0};
      std::weak_ptr<DeviceSession> weak = weak_from_this();
      platform::RunAfter(kDisplaySeconds, [weak] {
        auto s = weak.lock();
        if (!s || !s->virtual_)
        {
          return;
        }
        s->virtual_->SelectMode();
        s->ScheduleRestart(kTurnedSeconds);
      });
      return;
    }
  }
  if (virtual_ && virtual_->DeviceW() == tw && virtual_->DeviceH() == th &&
      virtual_->HiDpi() == WantHiDpi())
  {
    // A repeated HELLO while the display is still being set up: the pipeline
    // start will send SIZE and a keyframe when it's ready.
    if (size_.first == 0)
    {
      return;
    }
    FollowLink();  // maybe a new link (e.g. USB -> Wi-Fi)
    return;
  }
  virtual_.reset();
  size_ = {0, 0};
  virtual_ = backend_.virtual_display(tw, th, h.dpi, WantHiDpi(), Serial(),
                                      DisplayRefresh());
  if (!virtual_)
  {
    // Usually the previous display (same serial) hasn't finished going away
    // yet.
    Log("could not create virtual display; retrying");
    std::weak_ptr<DeviceSession> weak = weak_from_this();
    platform::RunAfter(1, [weak] {
      auto s = weak.lock();
      if (s && !s->virtual_ && s->link()->Connected() && s->last_hello_)
      {
        s->OnHello(*s->last_hello_);
      }
    });
    return;
  }
  Log("created virtual display {} for {}, {}x{} ({}, over {})", virtual_->Id(),
      Name(), tw, th, virtual_->HiDpi() ? "HiDPI" : "standard",
      Link::KindName(link()->kind()));
  // The OS needs a moment to publish the new display's modes and geometry.
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunAfter(kDisplaySeconds, [weak] {
    auto s = weak.lock();
    if (!s || !s->virtual_)
    {
      return;
    }
    s->virtual_->SelectMode();
    s->virtual_->Place(s->host_.Position(), s->host_.VirtualDisplays());
    s->ApplyTextSize();
    s->ScheduleRestart(kDisplaySeconds);
  });
}

/// Where there is no extend mode (Linux on X11), every device mirrors.
bool DeviceSession::Mirroring() const
{
  return !opts_.display_name &&
         (settings_.ModeFor(id_) == Mode::kMirror ||
          !platform::Supports(platform::Feature::kExtend));
}

void DeviceSession::SendMode() const
{
  if (!last_hello_ || (last_hello_->caps & kCanMode) == 0)
  {
    return;
  }
  // A display named on the command line leaves nothing to choose; without
  // extend mode, mirror is the one choice.
  uint8_t choices = opts_.display_name ? 0 : kMirrorChoice;
  if (choices != 0 && platform::Supports(platform::Feature::kExtend))
  {
    choices |= kExtendChoice;
  }
  // Touch Input: Windows Touch.
  uint8_t flags = platform::Supports(platform::Feature::kNativeTouch) &&
                          settings_.native_touch()
                      ? kWantsTouches
                      : 0;
  FixedBytes<kModeLength> mode;
  link()->Send(Msg::kMode, mode.U8(Mirroring() ? Mode::kMirror : Mode::kExtend)
                               .U8(choices)
                               .U8(flags));
}

void DeviceSession::SendDisplayOptions() const
{
  if (!last_hello_ || (last_hello_->caps & kCanDisplayOptions) == 0)
  {
    return;
  }
  Quality q = settings_.QualityFor(id_);
  int text = settings_.TextSizeFor(id_);
  // The rate chosen, as far as this device can take it (0: Automatic).
  int fps = std::min(settings_.FrameRateFor(id_), MaxFps());
  // Mirror shows the main screen as it is; command-line options override.
  bool own = !Mirroring() && !opts_.display_name;
  uint8_t choices = 0;
  if (own && !opts_.hi_dpi)
  {
    choices |= kResolutionChoice;
  }
  if (own && platform::Supports(platform::Feature::kTextSize))
  {
    choices |= kTextSizeChoice;
  }
  if (!opts_.fps)
  {
    choices |= kFrameRateChoice;
  }
  FixedBytes<kDisplayOptionsLength> options;
  options.U8(q)
      .U16(static_cast<uint16_t>(text))
      .U8(static_cast<uint8_t>(fps))
      .U8(choices);
  link()->Send(Msg::kDisplayOptions, options);
}

void DeviceSession::ApplyFrameRate()
{
  if (!stream())
  {
    return;
  }
  if (virtual_ && virtual_->Refresh() < DisplayRefresh())
  {
    RecreateDisplay();  // a faster display, then capture at the new rate
  }
  else
  {
    RestartCapture();
  }
}

void DeviceSession::ApplyTextSize()
{
  if (virtual_ && platform::Supports(platform::Feature::kTextSize))
  {
    virtual_->SetTextSize(settings_.TextSizeFor(id_));
  }
}

void DeviceSession::RecreateDisplay()
{
  if (!last_hello_ || !link()->Connected())
  {
    return;
  }
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  Stop([weak] {
    // Give the OS a moment to remove the old display before making the new one.
    platform::RunAfter(kDisplaySeconds, [weak] {
      if (auto s = weak.lock(); s && s->last_hello_)
      {
        s->OnHello(*s->last_hello_);
      }
    });
  });
}

/// Keep the display briefly across reconnects so windows don't jump around;
/// then let go.
void DeviceSession::ScheduleTeardown()
{
  uint64_t gen = ++teardown_generation_;
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunAfter(opts_.linger_seconds, [weak, gen] {
    auto s = weak.lock();
    if (!s || gen != s->teardown_generation_ || s->link()->Connected())
    {
      return;
    }
    s->Stop([weak] {
      if (auto gone = weak.lock())
      {
        Log("{} gone; stopped streaming", gone->Name());
        gone->host_.Remove(gone);
      }
    });
  });
}

}  // namespace spanly
