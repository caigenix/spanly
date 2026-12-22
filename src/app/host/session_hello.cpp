// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A tablet announcing itself (HELLO): make or reshape its display, or just
// resume the stream.
#include <algorithm>
#include <memory>

#include "app/host/controller.hpp"
#include "app/host/session.hpp"
#include "core/log.hpp"

namespace spanly {

void TabletSession::OnHello(const Hello& h) {
  last_hello_ = h;
  ++teardown_generation_;
  if (paused_) {  // reconnecting doesn't undo the user's "stop sharing"
    link()->Send(Msg::kStreamStop);
    Bytes off{0};
    link()->Send(Msg::kDisplay, off);
    return;
  }
  bool hevc = (h.caps & 1U) != 0;
  if (hevc != tablet_hevc_) {
    tablet_hevc_ = hevc;
    if (stream() && codec() != WantedCodec()) {
      size_ = {// Force a SIZE (with the new codec) once the pipeline restarts.
               0, 0};
      Reschedule(0.2, false);  // into a stream in that codec
      return;
    }
  }
  if (c_.Opts().display_name || Mirroring()) {
    virtual_.reset();
    if (size_.first > 0) {
      FollowLink();
    } else {
      size_ = {0, 0};
      Reschedule(0.1, false);  // another device's stream of it will do
    }
    return;
  }
  int tw = h.w, th = h.h;  // as the tablet is held: landscape or portrait
  if (virtual_ && virtual_->HiDpi() == WantHiDpi() &&
      virtual_->TabletW() == th && virtual_->TabletH() == tw) {
    // The tablet turned: reshape the same display so its windows stay on it.
    if (virtual_->Resize(tw, th)) {
      Log("{} rotated: display is now {}x{}", Name(), tw, th);
      size_ = {0, 0};
      std::weak_ptr<TabletSession> weak = weak_from_this();
      platform::RunAfter(0.5, [weak] {
        auto s = weak.lock();
        if (!s || !s->virtual_) return;
        s->virtual_->SelectMode();
        s->ScheduleRestart(0.3);
      });
      return;
    }
  }
  if (virtual_ && virtual_->TabletW() == tw && virtual_->TabletH() == th &&
      virtual_->HiDpi() == WantHiDpi()) {
    // A repeated HELLO while the display is still being set up: the pipeline
    // start will send SIZE and a keyframe when it's ready.
    if (size_.first == 0) return;
    FollowLink();  // maybe a new link (e.g. USB -> Wi-Fi)
    return;
  }
  virtual_.reset();
  size_ = {0, 0};
  virtual_ = platform::VirtualDisplay::Create(tw, th, h.dpi, WantHiDpi(),
                                              Serial(), DisplayRefresh());
  if (!virtual_) {
    // Usually the previous display (same serial) hasn't finished going away
    // yet.
    Log("could not create virtual display; retrying");
    std::weak_ptr<TabletSession> weak = weak_from_this();
    platform::RunAfter(1, [weak] {
      auto s = weak.lock();
      if (s && !s->virtual_ && s->link()->Connected() && s->last_hello_)
        s->OnHello(*s->last_hello_);
    });
    return;
  }
  Log("created virtual display {} for {}, {}x{} ({}, over {})", virtual_->Id(),
      Name(), tw, th, virtual_->HiDpi() ? "HiDPI" : "standard",
      Link::KindName(link()->kind()));
  // The OS needs a moment to publish the new display's modes and geometry.
  std::weak_ptr<TabletSession> weak = weak_from_this();
  platform::RunAfter(0.5, [weak] {
    auto s = weak.lock();
    if (!s || !s->virtual_) return;
    s->virtual_->SelectMode();
    s->virtual_->Place(s->c_.Position(), s->c_.VirtualDisplays());
    s->ApplyTextSize();
    s->ScheduleRestart(0.5);
  });
}

/// Where there is no extend mode (Linux on X11), every tablet mirrors.
bool TabletSession::Mirroring() const {
  return !c_.Opts().display_name &&
         (c_.settings().ModeFor(id_) == Mode::kMirror ||
          !platform::Supports(platform::Feature::kExtend));
}

void TabletSession::SendMode() const {
  if (!last_hello_ || (last_hello_->caps & 8U) == 0) return;
  // A display named on the command line leaves nothing to choose; without
  // extend mode, mirror is the one choice.
  uint8_t choices = c_.Opts().display_name                           ? 0
                    : platform::Supports(platform::Feature::kExtend) ? 3
                                                                     : 2;
  // Flag bit 1: every finger as it is (Touch Input: Windows Touch).
  uint8_t flags = platform::Supports(platform::Feature::kNativeTouch) &&
                          c_.settings().native_touch()
                      ? 2
                      : 0;
  Bytes mode{static_cast<uint8_t>(Mirroring() ? 1 : 0), choices, flags};
  link()->Send(Msg::kMode, mode);
}

void TabletSession::SendDisplayOptions() const {
  if (!last_hello_ || (last_hello_->caps & 16U) == 0) return;
  Quality q = c_.settings().QualityFor(id_);
  int text = c_.settings().TextSizeFor(id_);
  // The rate chosen, as far as this tablet can take it (0: Automatic).
  int fps = std::min(c_.settings().FrameRateFor(id_), MaxFps());
  // Mirror shows the main screen as it is; command-line options override.
  bool own = !Mirroring() && !c_.Opts().display_name;
  uint8_t choices = 0;
  if (own && !c_.Opts().hi_dpi) choices |= 1;
  if (own && platform::Supports(platform::Feature::kTextSize)) choices |= 2;
  if (!c_.Opts().fps) choices |= 4;
  Bytes options{static_cast<uint8_t>(q == Quality::kRetina     ? 1
                                     : q == Quality::kStandard ? 2
                                                               : 0),
                static_cast<uint8_t>(text >> 8), static_cast<uint8_t>(text),
                static_cast<uint8_t>(fps), choices};
  link()->Send(Msg::kDisplayOptions, options);
}

void TabletSession::ApplyFrameRate() {
  if (!stream()) return;
  if (virtual_ && virtual_->Refresh() < DisplayRefresh()) {
    RecreateDisplay();  // a faster display, then capture at the new rate
  } else {
    RestartCapture();
  }
}

void TabletSession::ApplyTextSize() {
  if (virtual_ && platform::Supports(platform::Feature::kTextSize))
    virtual_->SetTextSize(c_.settings().TextSizeFor(id_));
}

void TabletSession::RecreateDisplay() {
  if (!last_hello_ || !link()->Connected()) return;
  std::weak_ptr<TabletSession> weak = weak_from_this();
  Stop([weak] {
    // Give the OS a moment to remove the old display before making the new one.
    platform::RunAfter(0.5, [weak] {
      if (auto s = weak.lock(); s && s->last_hello_)
        s->OnHello(*s->last_hello_);
    });
  });
}

/// Keep the display briefly across reconnects so windows don't jump around;
/// then let go.
void TabletSession::ScheduleTeardown() {
  uint64_t gen = ++teardown_generation_;
  std::weak_ptr<TabletSession> weak = weak_from_this();
  platform::RunAfter(c_.Opts().linger_seconds, [weak, gen] {
    auto s = weak.lock();
    if (!s || gen != s->teardown_generation_ || s->link()->Connected()) return;
    s->Stop([weak] {
      if (auto s = weak.lock()) {
        Log("{} gone; stopped streaming", s->Name());
        s->c_.Remove(s);
      }
    });
  });
}

}  // namespace spanly
