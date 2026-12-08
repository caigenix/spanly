// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/session.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "app/controller.hpp"
#include "core/log.hpp"

namespace spanly {

using platform::Codec;

TabletSession::TabletSession(std::string id, Controller& controller)
    : id_(std::move(id)),
      c_(controller),
      capture_(platform::Capture::Create()) {
  capture_->on_frame = [this](const platform::Frame& f) { OnCapturedFrame(f); };
  capture_->on_stop = [this](bool by_user) {
    if (by_user) {
      Pause();
    } else {
      ScheduleRestart();
    }
  };
  capture_->on_audio = [this](const Bytes& pcm) { SendAudio(pcm); };
}

TabletSession::~TabletSession() {
  app_sound_.reset();  // waits for the sound it is still sending
  capture_->on_frame = nullptr;
  capture_->on_audio = nullptr;
  capture_->on_stop = nullptr;
}

// MARK: Link

void TabletSession::Activate(const std::shared_ptr<Link>& l) {
  std::scoped_lock lock(m_);
  active_ = l;
}

std::shared_ptr<Link> TabletSession::link() const {
  std::scoped_lock lock(m_);
  auto l = active_.lock();
  return l && l->Connected() ? l : Link::None();
}

std::shared_ptr<platform::Encoder> TabletSession::encoder() const {
  std::scoped_lock lock(m_);
  return encoder_;
}

bool TabletSession::Streaming() const {
  return !paused_ && link()->Connected() && encoder();
}

void TabletSession::Pause() {
  std::weak_ptr<TabletSession> weak = weak_from_this();
  platform::RunOnMain([weak] {
    auto s = weak.lock();
    if (!s || s->paused_.exchange(true)) return;
    Log("stopped sharing to {}; choose \"Resume Sharing\" in the Spanly menu "
        "to share again",
        s->Name());
    s->link()->Send(Msg::kStreamStop);  // the tablet drops the last picture
    Bytes off{0};
    s->link()->Send(Msg::kDisplay, off);  // and may let its screen sleep
    s->Stop([weak] {
      if (auto s = weak.lock()) s->c_.UpdateSpeakers();
    });
  });
}

void TabletSession::Resume() {
  if (!paused_.exchange(false)) return;
  Log("sharing to {} again", Name());
  if (last_hello_ && link()->Connected()) OnHello(*last_hello_);
}

std::string TabletSession::Name() const {
  if (OnUsb() && c_.Usb()) {
    if (auto t = c_.Usb()->Tablet()) return t->name;
  }
  if (last_hello_ && !last_hello_->name.empty()) return last_hello_->name;
  return c_.settings().device_name().value_or("Android device");
}

uint32_t TabletSession::Serial() const {
  if (id_ == Controller::kAnonymousTablet) return 1;
  uint32_t hash = std::accumulate(
      id_.begin(), id_.end(), 2166136261U, [](uint32_t h, char ch) {  // FNV-1a
        return (h ^ static_cast<unsigned char>(ch)) * 16777619U;
      });
  return std::max<uint32_t>(2, hash & 0x7fffffffU);
}

platform::Codec TabletSession::codec() const {
  auto e = encoder();
  return e ? e->codec() : Codec::kH264;
}

std::optional<platform::DisplayId> TabletSession::VirtualDisplayId() const {
  return virtual_ ? std::optional(virtual_->Id()) : std::nullopt;
}

// MARK: Pipeline

std::optional<std::tuple<platform::DisplayId, int, int>>
TabletSession::FindDisplay() const {
  platform::DisplayId id = 0;
  if (Mirroring()) {
    id = platform::MainDisplay();
  } else if (c_.Opts().display_name) {
    auto named = platform::DisplayNamed(*c_.Opts().display_name);
    if (!named) return std::nullopt;
    id = *named;
  } else if (virtual_) {
    id = virtual_->Id();
  } else {
    return std::nullopt;
  }
  auto px = platform::DisplayPixels(id);
  if (!px) return std::nullopt;
  return std::tuple{id, px->first, px->second};
}

/// The size to encode at: the display's pixels, within the tablet's decoder
/// limits, and smaller on Wi-Fi (fewer pixels at a Wi-Fi bitrate: smoother,
/// with less lag).
std::pair<int, int> TabletSession::StreamSize() const {
  auto [w, h] = pixels_;
  auto fit = [&](int max_w, int max_h) {
    if (max_w <= 0 || max_h <= 0 || (w <= max_w && h <= max_h)) return;
    double scale = std::min(static_cast<double>(max_w) / w,
                            static_cast<double>(max_h) / h);
    w = static_cast<int>(w * scale);
    h = static_cast<int>(h * scale);
  };
  if (c_.Opts().max_width > 0) fit(c_.Opts().max_width, 1 << 20);
  // The tablet decoder's limit, e.g. 2560x1440 on MediaTek.
  if (last_hello_) fit(last_hello_->max_w, last_hello_->max_h);
  if (OnWifi()) fit(1280, 1280);
  return {w & ~15, h & ~15};  // whole macroblocks
}

std::shared_ptr<platform::Encoder> TabletSession::MakeEncoder(int w, int h,
                                                              double mbps) {
  int bps = static_cast<int>(mbps * 1'000'000);
  std::shared_ptr<platform::Encoder> enc =
      platform::Encoder::Create(w, h, CurrentFps(), bps, WantedCodec());
  if (!enc && WantedCodec() != Codec::kH264)
    enc = platform::Encoder::Create(w, h, CurrentFps(), bps, Codec::kH264);
  if (!enc) return nullptr;
  active_bitrate_ = current_bitrate_ = mbps;
  std::weak_ptr<TabletSession> weak = weak_from_this();
  enc->on_frame = [weak](Bytes au, bool key, std::optional<Bytes> config,
                         Clock::time_point captured) {
    if (auto s = weak.lock())
      s->Send(std::move(au), key, std::move(config), captured);
  };
  return enc;
}

void TabletSession::StartPipeline() {
  if (paused_) return;
  // A sleeping display can't be captured; waking restarts us.
  if (!c_.DisplayOn()) return;
  auto found = FindDisplay();
  if (!found) {
    if (c_.Opts().display_name) {
      Log("display \"{}\" not found; retrying", *c_.Opts().display_name);
      ScheduleRestart(3);
    }
    return;
  }
  auto [id, pw, ph] = *found;
  pixels_ = {pw, ph};
  auto [w, h] = StreamSize();
  double mbps = BitrateMbps();
  auto enc = MakeEncoder(w, h, mbps);
  if (!enc) return;
  bool size_changed = size_ != std::pair{w, h};
  {
    std::scoped_lock lock(m_);
    encoder_ = enc;
  }
  display_id_ = id;
  size_ = {w, h};
  // Only the first device plays the computer's sound: two would echo.
  bool audio = CapturesSound() && c_.Primary().get() == this;
  int fps = CurrentFps();
  std::weak_ptr<TabletSession> weak = weak_from_this();
  capture_->Start(
      id, w, h, fps, audio,
      [weak, id, w, h, fps, mbps, size_changed, enc,
       audio](const std::string& error) {
        platform::RunOnMain(
            [weak, id, w, h, fps, mbps, size_changed, enc, audio, error] {
              auto s = weak.lock();
              if (!s) return;
              if (!error.empty()) {
                Log("capture failed: {}{}", error,
                    platform::ScreenRecordingAllowed()
                        ? ""
                        : " (allow Spanly in Screen Recording settings)");
                s->ScheduleRestart(3);
                return;
              }
              Log("capturing display {} at {}x{} @ {} fps{}, {}, {} Mbit/s{}",
                  id, w, h, fps, s->c_.OnBattery() ? " (on battery)" : "",
                  enc->codec() == Codec::kHevc ? "hevc" : "h264", mbps,
                  audio ? ", with the computer's sound" : "");
              if (s->link()->Connected()) {
                s->flow_.SetMaxInFlight(s->OnWifi() ? 6 : 3);
                // Streaming again (e.g. after "Resume Sharing"): the tablet
                // keeps its screen on.
                Bytes awake{static_cast<uint8_t>(s->c_.DisplayOn() ? 1 : 0)};
                s->link()->Send(Msg::kDisplay, awake);
                if (size_changed) s->SendSize();
                enc->RequestKeyframe();
              }
              s->c_.UpdateSpeakers();
              s->c_.UpdateMicrophone();
            });
      });
}

void TabletSession::ScheduleRestart(double delay) {
  std::weak_ptr<TabletSession> weak = weak_from_this();
  platform::RunOnMain([weak, delay] {
    auto s = weak.lock();
    if (!s) return;
    uint64_t gen = ++s->restart_generation_;
    platform::RunAfter(delay, [weak, gen] {
      auto s = weak.lock();
      // Replaced by a later restart.
      if (!s || gen != s->restart_generation_) return;
      s->capture_->Stop([weak] {
        platform::RunOnMain([weak] {
          if (auto s = weak.lock()) s->StartPipeline();
        });
      });
    });
  });
}

void TabletSession::RestartCapture() {
  if (!encoder()) return;
  size_ = {0, 0};  // re-send SIZE and a keyframe once capture restarts
  ScheduleRestart(0.1);
}

/// "Automatic" takes each app's sound instead (FollowApps), except when
/// mirroring: the picture is on both screens, and so is the sound.
bool TabletSession::CapturesSound() const {
  switch (c_.settings().sound()) {
    case Sound::kMac:
      return false;
    case Sound::kBoth:
    case Sound::kTablet:
      return true;
    case Sound::kAuto:
      return Mirroring() || !platform::Supports(platform::Feature::kAppSound);
  }
  return false;
}

void TabletSession::SendAudio(const Bytes& pcm) {
  auto l = link();
  if (!l->Connected()) return;
  if (c_.Opts().stats) stats_.Audio(pcm);
  l->Send(Msg::kAudio, pcm);
}

void TabletSession::FollowApps(
    const std::optional<std::vector<platform::App>>& apps) {
  if (!apps) {
    if (app_sound_) Log("{} no longer plays apps' sound", Name());
    app_sound_.reset();
    app_names_.clear();
    return;
  }
  if (!app_sound_) {
    app_sound_ = platform::AppSound::Create();
    if (!app_sound_) return;
    app_sound_->on_audio = [this](const Bytes& pcm) { SendAudio(pcm); };
  }
  std::vector<int> pids;
  std::vector<std::string> names;
  for (const auto& app : *apps) {
    pids.push_back(app.pid);
    names.push_back(app.name);
  }
  std::ranges::sort(names);
  if (names != app_names_) {
    std::string list;
    for (const auto& n : names) list += (list.empty() ? "" : ", ") + n;
    Log("{} plays the sound of {}", Name(),
        list.empty() ? "no app (its display has no windows)" : list);
    app_names_ = std::move(names);
  }
  app_sound_->SetApps(pids);
}

/// The tablet moved to another link (e.g. the cable came out): new bitrate, and
/// a new stream size if that link wants one. Capture keeps running and is
/// resized in place.
void TabletSession::FollowLink() {
  auto [w, h] = StreamSize();
  if (size_ != std::pair{w, h} && pixels_.first > 0) {
    if (auto enc = MakeEncoder(w, h, BitrateMbps())) {
      {
        std::scoped_lock lock(m_);
        encoder_ = enc;
      }
      size_ = {w, h};
      capture_->Resize(w, h);
      Log("{}: streaming at {}x{}, {} Mbit/s over {}", Name(), w, h,
          BitrateMbps(), Link::KindName(link()->kind()));
    }
  } else if (active_bitrate_ != BitrateMbps()) {
    active_bitrate_ = current_bitrate_ = BitrateMbps();
    if (auto e = encoder())
      e->SetBitrate(static_cast<int>(BitrateMbps() * 1'000'000));
  }
  StartStream();
}

void TabletSession::Stop(std::function<void()> done) {
  ++restart_generation_;
  ++teardown_generation_;
  std::weak_ptr<TabletSession> weak = weak_from_this();
  capture_->Stop([weak, done = std::move(done)] {
    platform::RunOnMain([weak, done] {
      if (auto s = weak.lock()) {
        {
          std::scoped_lock lock(s->m_);
          s->encoder_.reset();
        }
        s->virtual_.reset();
        s->size_ = {0, 0};
      }
      if (done) done();
    });
  });
}

void TabletSession::SetViewing(bool on) {
  if (on == viewing_.exchange(on)) return;
  if (on && encoder()) StartStream();
}

void TabletSession::RequestKeyframe() {
  if (auto e = encoder()) e->RequestKeyframe();
}

void TabletSession::Acked(uint32_t frame_id) {
  if (auto ms = flow_.Acked(frame_id)) stats_.Latency(*ms);
}

void TabletSession::StartStream() {
  c_.UpdateSpeakers();
  c_.UpdateMicrophone();
  flow_.Reset(OnWifi() ? 6 : 3);
  SendSize();
  Bytes on{static_cast<uint8_t>(c_.DisplayOn() ? 1 : 0)};
  link()->Send(Msg::kDisplay, on);
  waiting_for_key_ = true;
  if (auto e = encoder()) e->RequestKeyframe();
  capture_->ResendLast();
}

void TabletSession::SendSize() const {
  Bytes p;
  PutU32(p, static_cast<uint32_t>(size_.first));
  PutU32(p, static_cast<uint32_t>(size_.second));
  PutU32(p, static_cast<uint32_t>(codec()));
  link()->Send(Msg::kSize, p);
}

/// Capture thread.
void TabletSession::OnCapturedFrame(const platform::Frame& f) {
  // Nothing to encode while the tablet's app is in the background.
  if (!viewing_ || !link()->Connected()) return;
  // Link backed up: skip this capture rather than encode it. Skipping before
  // the encoder keeps the reference chain intact, so no keyframe is needed to
  // recover.
  if (flow_.TooManyInFlight()) {
    stats_.Drop();
    return;
  }
  if (auto e = encoder()) e->Encode(f);
}

/// Encoder thread.
void TabletSession::Send(Bytes au, bool key, std::optional<Bytes> config,
                         Clock::time_point captured) {
  auto l = link();
  if (!l->Connected()) return;
  if (!key && waiting_for_key_) return;
  waiting_for_key_ = false;
  if (config) l->Send(Msg::kConfig, *config);
  uint32_t frame_id = flow_.RegisterFrame(captured);
  Bytes p;
  p.reserve(au.size() + 5);
  p.push_back(key ? 1 : 0);
  PutU32(p, frame_id);
  p.insert(p.end(), au.begin(), au.end());
  if (c_.Opts().stats) stats_.CountFrame(p.size());
  l->Send(Msg::kFrame, p);
}

// MARK: Tuning

bool TabletSession::WantHiDpi() const {
  if (c_.Opts().hi_dpi) return *c_.Opts().hi_dpi;
  switch (c_.settings().QualityFor(id_)) {
    case Quality::kRetina:
      return true;
    case Quality::kStandard:
      return false;
    case Quality::kAuto:
      // Keep an existing display when the link changes (rebuilding it would
      // scatter its windows).
      if (virtual_) return virtual_->HiDpi();
      // Where text size is set on its own (Windows), all the pixels: Wi-Fi
      // streams are scaled down anyway (StreamSize), and the tablet's first
      // link is often Wi-Fi for a moment before USB.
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

int TabletSession::CurrentFps() const {
  const auto& o = c_.Opts();
  return c_.OnBattery() && o.battery_fps > 0 ? std::min(o.battery_fps, o.fps)
                                             : o.fps;
}

platform::Codec TabletSession::WantedCodec() const {
  return c_.Opts().codec == "hevc" && tablet_hevc_ ? Codec::kHevc
                                                   : Codec::kH264;
}

void TabletSession::AdaptBitrate() {
  auto e = encoder();
  if (!e || !link()->Connected()) return;
  auto target = spanly::AdaptBitrate(current_bitrate_, MaxBitrateMbps(),
                                     flow_.TakeWindow());
  if (!target) return;
  current_bitrate_ = *target;
  e->SetBitrate(static_cast<int>(*target * 1'000'000));
  if (c_.Opts().stats) Log("{}: bitrate -> {:.1f} Mbit/s", Name(), *target);
}

/// Show the cursor on the tablet only when the computer's own mouse put it
/// there, never because a touch borrowed it (that would leave a stray pointer
/// in the picture).
void TabletSession::UpdateCursorVisibility(platform::Point cursor,
                                           bool touch_active) {
  if (!encoder()) return;
  capture_->SetShowsCursor(
      platform::DisplayBounds(display_id_).Contains(cursor) && !touch_active);
}

void TabletSession::PlaceDisplay(
    const std::string& position,
    const std::vector<platform::DisplayId>& others) {
  if (virtual_) virtual_->Place(position, others);
}

void TabletSession::SetDisplayAwake(bool on) {
  if (paused_) return;  // the tablet already knows it may sleep
  Bytes p{static_cast<uint8_t>(on ? 1 : 0)};
  link()->Send(Msg::kDisplay, p);
  if (on && encoder()) ScheduleRestart(0.5);
}

}  // namespace spanly
