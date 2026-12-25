// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/viewer/viewer_session.hpp"

#include <cstring>
#include <memory>
#include <string>
#include <utility>

#include "app/i18n.hpp"
#include "core/log.hpp"

namespace spanly {

namespace {

void PutF32(Bytes& out, float f) {
  uint32_t bits = 0;
  std::memcpy(&bits, &f, sizeof bits);
  PutU32(out, bits);
}

/// At most `max` bytes of UTF-8, not cutting a character in two.
std::string Truncated(const std::string& s, size_t max) {
  if (s.size() <= max) return s;
  size_t n = max;
  while (n > 0 && (static_cast<uint8_t>(s[n]) & 0xC0U) == 0x80U) --n;
  return s.substr(0, n);
}

}  // namespace

ViewerSession::ViewerSession(std::string host_id, std::string host_name,
                             std::string own_id, std::string own_name,
                             Events events, const Backend& backend)
    : host_id_(std::move(host_id)),
      host_name_(std::move(host_name)),
      own_id_(std::move(own_id)),
      own_name_(std::move(own_name)),
      events_(std::move(events)),
      backend_(backend) {}

ViewerSession::~ViewerSession() {
  try {
    Stop();
    // Nothing more to do while going away.
    // NOLINTNEXTLINE(bugprone-empty-catch)
  } catch (...) {
  }
}

bool ViewerSession::Open(bool full_screen) {
  auto window = backend_.window(host_name_, WindowInput());
  if (!window) return false;
  sound_ = backend_.player(2);
  {
    std::scoped_lock l(video_m_);
    window_ = std::move(window);
  }
  UpdateTitle();
  window_->Show(full_screen);
  return true;
}

void ViewerSession::Attach(const std::shared_ptr<ViewerLink>& link) {
  if (stopped_) return link->Close("stopped");
  std::weak_ptr<ViewerSession> weak = weak_from_this();
  std::weak_ptr<ViewerLink> from = link;
  link->on_message = [weak, from](const Message& m) {
    auto s = weak.lock();
    auto l = from.lock();
    if (s && l) s->Handle(l, m);
  };
  link->on_closed = [weak, from](const std::string& reason) {
    platform::RunOnMain([weak, from, reason] {
      auto s = weak.lock();
      // A connection replaced since, or the user stopped: nothing to do.
      if (!s || s->stopped_ || s->Link() != from.lock()) return;
      s->UpdateTitle();
      if (s->events_.lost) s->events_.lost(reason);
    });
  };
  std::shared_ptr<ViewerLink> old;
  {
    std::scoped_lock l(m_);
    old = std::exchange(link_, link);
  }
  if (old) old->Close("replaced");
  link->Start();
  SendHello();
  UpdateTitle();
}

void ViewerSession::Stop() {
  if (stopped_) return;
  stopped_ = true;
  std::shared_ptr<ViewerLink> link;
  {
    std::scoped_lock l(m_);
    link.swap(link_);
  }
  if (link) link->Close("stopped showing");
  std::unique_ptr<platform::ViewerWindow> window;
  {
    std::scoped_lock l(video_m_);
    window = std::move(window_);
    sound_.reset();
  }
  window.reset();  // on the main thread, after the connection let go of it
}

bool ViewerSession::Connected() const {
  auto l = Link();
  return l && !l->Closed();
}

HostChoices ViewerSession::Choices() const {
  std::scoped_lock l(m_);
  return choices_;
}

std::shared_ptr<ViewerLink> ViewerSession::Link() const {
  std::scoped_lock l(m_);
  return link_;
}

void ViewerSession::Send(Msg type, ByteView payload) const {
  if (auto l = Link()) l->Send(type, payload);
}

void ViewerSession::SetMode(uint8_t mode) { Send(Msg::kSetMode, Bytes{mode}); }

void ViewerSession::SetResolution(uint8_t resolution) {
  HostChoices c = Choices();
  Send(Msg::kSetDisplayOptions,
       Bytes{resolution, static_cast<uint8_t>(c.text_size >> 8U),
             static_cast<uint8_t>(c.text_size & 0xFFU), c.frame_rate});
}

void ViewerSession::SetFullScreen(bool on) {
  if (window_) window_->SetFullScreen(on);
}

void ViewerSession::UpdateTitle() {
  if (!window_) return;
  window_->SetTitle(Connected() ? host_name_
                                : Trf("{} (reconnecting…)", host_name_));
}

/// The screen this window is on, as the host should shape its display: all
/// of its pixels, whatever size the window is, so resizing the window never
/// rebuilds the host's display.
void ViewerSession::SendHello() {
  if (!window_) return;
  platform::ScreenInfo screen = window_->Screen();
  hello_screen_ = screen;
  Hello h;
  h.w = screen.width;
  h.h = screen.height;
  h.dpi = screen.dpi;
  // IDENTITY, MODE and DISPLAY_OPTIONS; HEVC where decoded in hardware. No
  // UDP: the picture comes over the connection itself.
  h.caps = 4U | 8U | 16U | (platform::DecodesHevc() ? 1U : 0U);
  h.refresh = screen.refresh;
  h.id = own_id_;
  h.name = Truncated(own_name_, 24);
  Send(Msg::kHello, h.Encode());
  Log("viewer: asked {} for {}x{} at {} dpi, {} Hz", host_name_, h.w, h.h,
      h.dpi, h.refresh);
}

/// The connection's thread: the picture goes straight to the decoder, the
/// rest to the main thread.
void ViewerSession::Handle(const std::shared_ptr<ViewerLink>& from,
                           const Message& m) {
  if (from != Link()) return;  // an old connection, still draining
  const Bytes& p = m.payload;
  std::weak_ptr<ViewerSession> weak = weak_from_this();
  switch (static_cast<Msg>(m.type)) {
    case Msg::kSize: {
      std::scoped_lock l(video_m_);
      if (window_) {
        window_->SetVideo(static_cast<int>(U32At(p, 0)),
                          static_cast<int>(U32At(p, 4)),
                          p.size() >= 12 && U32At(p, 8) == 1);
      }
      break;
    }
    case Msg::kConfig: {
      std::scoped_lock l(video_m_);
      if (window_) window_->Config(p);
      break;
    }
    case Msg::kFrame: {
      std::scoped_lock l(video_m_);
      if (window_)
        window_->ShowFrame(Bytes(p.begin() + 5, p.end()), U32At(p, 1));
      break;
    }
    case Msg::kFramePart: {  // TCP: the parts come in order
      std::scoped_lock l(video_m_);
      uint32_t id = U32At(p, 1);
      if (p[5] == 0) {
        part_frame_ = id;
        next_part_ = 0;
        parts_.clear();
      }
      if (id != part_frame_ || std::cmp_not_equal(p[5], next_part_)) break;
      if (parts_.size() + p.size() > kMaxRecord) {  // no frame is this big
        next_part_ = -1;
        parts_.clear();
        break;
      }
      parts_.insert(parts_.end(), p.begin() + 6, p.end());
      ++next_part_;
      if ((p[0] & 2U) == 0) break;
      next_part_ = -1;
      if (window_) window_->ShowFrame(parts_, id);
      parts_.clear();
      break;
    }
    case Msg::kStreamStop: {
      std::scoped_lock l(video_m_);
      if (window_) window_->Clear();
      break;
    }
    case Msg::kAudio: {
      std::scoped_lock l(video_m_);
      ByteView pcm = sound_decoder_.Decode(p);
      if (sound_ && !pcm.empty()) sound_->Play(Bytes(pcm.begin(), pcm.end()));
      break;
    }
    case Msg::kHelloRequest:
      platform::RunOnMain([weak] {
        if (auto s = weak.lock()) s->SendHello();
      });
      break;
    case Msg::kShareStart:  // a computer's screen can't be shown back
      from->Send(Msg::kShareStatus, Bytes{2, 0});
      break;
    case Msg::kMode: {
      std::scoped_lock l(m_);
      choices_.mode = p[0];
      choices_.modes = p[1];
      break;
    }
    case Msg::kDisplayOptions: {
      std::scoped_lock l(m_);
      choices_.resolution = p[0];
      choices_.text_size = static_cast<uint16_t>((p[1] << 8U) | p[2]);
      choices_.frame_rate = p[3];
      choices_.can_choose = p[4];
      choices_.known = true;
      break;
    }
    case Msg::kIdentity: {
      std::string name(p.begin() + 16, p.end());
      platform::RunOnMain([weak, name] {
        auto s = weak.lock();
        if (!s || name.empty()) return;
        s->host_name_ = name;
        s->UpdateTitle();
      });
      break;
    }
    case Msg::kDenied:
      from->Close("the other computer didn't allow it");
      break;
    default:  // NOP, DISPLAY, microphone, UDP, PAIR: nothing for a computer
      break;
  }
}

platform::ViewerWindow::Input ViewerSession::WindowInput() {
  std::weak_ptr<ViewerSession> weak = weak_from_this();
  platform::ViewerWindow::Input in;
  in.mouse = [weak](uint8_t action, uint8_t button, float x, float y) {
    auto s = weak.lock();
    if (!s) return;
    Bytes p{action, button};
    PutF32(p, x);
    PutF32(p, y);
    s->Send(Msg::kMouse, p);
  };
  in.wheel = [weak](float x, float y, float dx, float dy) {
    auto s = weak.lock();
    if (!s) return;
    Bytes p;
    for (float f : {x, y, dx, dy}) PutF32(p, f);
    s->Send(Msg::kWheel, p);
  };
  in.key = [weak](bool pressed, uint16_t usage) {
    if (auto s = weak.lock()) {
      s->Send(Msg::kKey, Bytes{3, static_cast<uint8_t>(pressed ? 1 : 0),
                               static_cast<uint8_t>(usage >> 8U),
                               static_cast<uint8_t>(usage & 0xFFU)});
    }
  };
  in.shown = [weak](uint32_t id) {
    auto s = weak.lock();
    if (!s) return;
    Bytes p;
    PutU32(p, id);
    s->Send(Msg::kAck, p);
  };
  in.screen_changed = [weak] {
    auto s = weak.lock();
    if (!s || !s->window_) return;
    platform::ScreenInfo now = s->window_->Screen();
    if (now.width != s->hello_screen_.width ||
        now.height != s->hello_screen_.height ||
        now.dpi != s->hello_screen_.dpi) {
      s->SendHello();
    }
  };
  in.toggle_full_screen = [weak] {
    auto s = weak.lock();
    if (!s || !s->window_) return;
    bool on = !s->window_->FullScreen();
    s->window_->SetFullScreen(on);
    if (s->events_.full_screen) s->events_.full_screen(on);
  };
  in.closed = [weak] {
    // After the window's own close has run: end the session then.
    platform::RunOnMain([weak] {
      auto s = weak.lock();
      if (!s || s->stopped_) return;
      s->Stop();
      if (s->events_.closed) s->events_.closed();
    });
  };
  return in;
}

}  // namespace spanly
