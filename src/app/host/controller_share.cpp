// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Showing the tablet's own screen in a window, and controlling the tablet from
// there.
#include <memory>
#include <string>
#include <utility>

#include "app/host/controller.hpp"
#include "app/i18n.hpp"
#include "core/log.hpp"

namespace spanly {

void Controller::ShowTabletScreen() {
  auto s = Primary();
  if (!s || !s->link()->Connected()) return;
  if (window_) return window_->Show();
  std::weak_ptr<TabletSession> weak = s;
  auto send = [weak](Msg type, const Bytes& payload) {
    if (auto s = weak.lock()) s->link()->Send(type, payload);
  };
  platform::VideoWindow::Input input{
      .pointer =
          [send](uint8_t action, float x, float y) {
            Bytes p{action};
            PutU32(p, std::bit_cast<uint32_t>(x));
            PutU32(p, std::bit_cast<uint32_t>(y));
            send(Msg::kRemotePointer, p);
          },
      .scroll =
          [send](float x, float y, float dx, float dy) {
            Bytes p;
            for (float v : {x, y, dx, dy})
              PutU32(p, std::bit_cast<uint32_t>(v));
            send(Msg::kRemoteScroll, p);
          },
      .key = [send](const Bytes& k) { send(Msg::kRemoteKey, k); },
      .closed =
          [this, send] {
            send(Msg::kShareStop, {});
            platform::RunOnMain([this] { HideTabletScreen(); });
          },
  };
  window_ = platform::VideoWindow::Create(s->Name(), std::move(input));
  if (!window_) {
    Log("showing the device's screen isn't available on this system yet");
    return;
  }
  {
    std::scoped_lock l(share_lock_);
    share_session_ = s;
    share_sound_.reset();
  }
  s->link()->Send(Msg::kShareStart);
  Log("asked the device to share its screen");
}

void Controller::HideTabletScreen() {
  if (!window_) return;
  {
    std::scoped_lock l(share_lock_);
    if (auto s = share_session_.lock()) s->link()->Send(Msg::kShareStop);
    share_session_.reset();
    share_sound_.reset();
  }
  // Closing calls `closed` again; window_ is already empty then.
  auto w = std::move(window_);
  w.reset();
}

/// spanly://show-tablet and spanly://hide-tablet (e.g. from Shortcuts).
void Controller::OpenUrl(const std::string& url) {
  if (url.ends_with("show-tablet")) ShowTabletScreen();
  if (url.ends_with("hide-tablet")) HideTabletScreen();
}

/// Only the tablet being shown reaches the window. Link threads.
void Controller::WireShare(const std::shared_ptr<Link>& l) {
  std::weak_ptr<Link> weak = l;
  auto shown = [this, weak] {
    auto l = weak.lock();
    auto s = l ? l->Session() : nullptr;
    std::scoped_lock lock(share_lock_);
    return s && s == share_session_.lock();
  };
  l->on_share_size = [this, shown](int w, int h) {
    if (!shown()) return;
    platform::RunOnMain([this, w, h] {
      if (!window_) return;
      window_->SetVideoSize(w, h);
      window_->Show();
    });
  };
  // The window decodes on its own queue; it outlives these calls (closed on the
  // main thread only after the tablet stops sending).
  l->on_share_config = [this, shown](const Bytes& d) {
    if (shown()) {
      platform::RunOnMain([this, d] {
        if (window_) window_->Config(d);
      });
    }
  };
  l->on_share_frame = [this, shown](const Bytes& d) {
    if (shown()) {
      platform::RunOnMain([this, d] {
        if (window_) window_->ShowFrame(d);
      });
    }
  };
  l->on_share_audio = [this, shown](const Bytes& pcm) {
    if (!shown()) return;
    std::scoped_lock lock(share_lock_);
    if (!share_sound_) share_sound_ = platform::PcmPlayer::Create(2);
    if (share_sound_) share_sound_->Play(pcm);
  };
  l->on_share_status = [this, shown](uint8_t state, bool control) {
    if (!shown()) return;
    platform::RunOnMain([this, state, control] {
      if (!window_) return;
      // The tablet asks about control right after its screen-capture consent
      // (Google Play wants its disclosure before Accessibility settings), and
      // again each time its screen is shown while control is off.
      if (state == 1) {
        return window_->SetControlHint(
            control ? std::string()
                    : Tr("View only: to control it from here, tap Agree when "
                         "the device asks, then turn on “Spanly: remote "
                         "control”"));
      }
      if (state == 2) Log("the device declined to share its screen");
      HideTabletScreen();
    });
  };
}

}  // namespace spanly
