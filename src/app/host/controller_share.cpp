// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Showing the device's own screen in a window, and controlling the device from
// there.
#include <memory>
#include <string>
#include <utility>

#include "app/host/controller.hpp"
#include "app/i18n.hpp"
#include "core/log.hpp"

namespace spanly
{

void Controller::ShowDeviceScreen()
{
  auto s = Primary();
  if (!s || !s->link()->Connected())
  {
    return;
  }
  if (window_)
  {
    return window_->Show();
  }
  std::weak_ptr<DeviceSession> weak = s;
  auto send = [weak](Msg type, ByteView payload) {
    if (auto shown = weak.lock())
    {
      shown->link()->Send(type, payload);
    }
  };
  platform::VideoWindow::Input input{
      .pointer =
          [send](TouchAction action, float x, float y) {
            send(Msg::kRemotePointer,
                 FixedBytes<kRemotePointerLength>().U8(action).F32(x).F32(y));
          },
      .scroll =
          [send](float x, float y, float dx, float dy) {
            FixedBytes<kRemoteScrollLength> p;
            send(Msg::kRemoteScroll, p.F32(x).F32(y).F32(dx).F32(dy));
          },
      .key = [send](ByteView k) { send(Msg::kRemoteKey, k); },
      .closed =
          [this, send] {
            send(Msg::kShareStop, {});
            platform::RunOnMain([this] { HideDeviceScreen(); });
          },
  };
  window_ = backend_.video_window(s->Name(), std::move(input));
  if (!window_)
  {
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

void Controller::HideDeviceScreen()
{
  if (!window_)
  {
    return;
  }
  {
    std::scoped_lock l(share_lock_);
    if (auto s = share_session_.lock())
    {
      s->link()->Send(Msg::kShareStop);
    }
    share_session_.reset();
    share_sound_.reset();
  }
  // Closing calls `closed` again; window_ is already empty then.
  auto w = std::move(window_);
  w.reset();
}

/// spanly://show-device and spanly://hide-device (e.g. from Shortcuts).
void Controller::OpenUrl(const std::string& url)
{
  if (url.ends_with("show-device"))
  {
    ShowDeviceScreen();
  }
  if (url.ends_with("hide-device"))
  {
    HideDeviceScreen();
  }
}

/// Only the device being shown reaches the window. Link threads.
void Controller::WireShare(const std::shared_ptr<Link>& link)
{
  std::weak_ptr<Link> weak = link;
  auto shown = [this, weak] {
    auto l = weak.lock();
    auto s = l ? l->Session() : nullptr;
    std::scoped_lock lock(share_lock_);
    return s && s == share_session_.lock();
  };
  link->on_share_size = [this, shown](int w, int h) {
    if (!shown())
    {
      return;
    }
    platform::RunOnMain([this, w, h] {
      if (!window_)
      {
        return;
      }
      window_->SetVideoSize(w, h);
      window_->Show();
    });
  };
  // The window decodes on its own queue; it outlives these calls (closed on the
  // main thread only after the device stops sending). Each picture goes by the
  // main thread, behind the size it belongs to, so it is copied for the trip.
  link->on_share_config = [this, shown](ByteView view) {
    if (shown())
    {
      platform::RunOnMain([this, d = Bytes(view.begin(), view.end())] {
        if (window_)
        {
          window_->Config(d);
        }
      });
    }
  };
  link->on_share_frame = [this, shown](ByteView view) {
    if (shown())
    {
      platform::RunOnMain([this, d = Bytes(view.begin(), view.end())] {
        if (window_)
        {
          window_->ShowFrame(d);
        }
      });
    }
  };
  link->on_share_audio = [this, shown](ByteView pcm) {
    if (!shown())
    {
      return;
    }
    std::scoped_lock lock(share_lock_);
    if (!share_sound_)
    {
      share_sound_ = backend_.player(2, {});
    }
    if (share_sound_)
    {
      share_sound_->Play(pcm);
    }
  };
  link->on_share_status = [this, shown](ShareState state, bool control) {
    if (!shown())
    {
      return;
    }
    platform::RunOnMain([this, state, control] {
      if (!window_)
      {
        return;
      }
      switch (state)
      {
        case ShareState::kOn:
          // The device asks about control right after its screen-capture
          // consent (Google Play wants its disclosure before Accessibility
          // settings), and again each time its screen is shown while control
          // is off.
          return window_->SetControlHint(
              control
                  ? std::string()
                  : text_.Tr(
                        "View only: to control it from here, tap Agree when "
                        "the device asks, then turn on “Spanly: remote "
                        "control”"));
        case ShareState::kDeclined:
          Log("the device declined to share its screen");
          return HideDeviceScreen();
        case ShareState::kStopped:
          return HideDeviceScreen();
      }
    });
  };
}

}  // namespace spanly
