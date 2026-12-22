// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/host/session.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "app/host/controller.hpp"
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
  // On the Android accessory: the name the device has on USB.
  if (auto usb = c_.Usb(); usb && link() == usb) {
    if (auto t = usb->Tablet()) return t->name;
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
  // Unless the user asked for every pixel (Retina, or Full: e.g. a computer
  // viewing this one on a fast network).
  if (OnWifi() && c_.settings().QualityFor(id_) != Quality::kRetina)
    fit(1280, 1280);
  return {w & ~15, h & ~15};  // whole macroblocks
}

std::shared_ptr<platform::Encoder> TabletSession::MakeEncoder(
    int w, int h, double bitrate_mbps, platform::DisplayId display) {
  int bps = static_cast<int>(bitrate_mbps * 1'000'000);
  std::shared_ptr<platform::Encoder> enc = platform::Encoder::Create(
      w, h, CurrentFps(), bps, WantedCodec(), display);
  if (!enc && WantedCodec() != Codec::kH264) {
    enc = platform::Encoder::Create(w, h, CurrentFps(), bps, Codec::kH264,
                                    display);
  }
  if (!enc) return nullptr;
  active_bitrate_ = current_bitrate_ = bitrate_mbps;
  std::weak_ptr<TabletSession> weak = weak_from_this();
  enc->on_frame = [weak](const Bytes& au, bool key,
                         const std::optional<Bytes>& config,
                         Clock::time_point captured) {
    if (auto s = weak.lock()) s->Send(au, key, config, captured);
  };
  enc->on_part = [weak](const Bytes& data, bool key,
                        const std::optional<Bytes>& config,
                        Clock::time_point captured, uint8_t part, bool last) {
    if (auto s = weak.lock()) s->Send(data, key, config, captured, part, last);
  };
  // HEVC turned out not to work here: H.264 from now on, for this tablet.
  enc->on_failure = [weak] {
    platform::RunOnMain([weak] {
      auto s = weak.lock();
      if (!s || s->hevc_failed_.exchange(true)) return;
      Log("{}: HEVC isn't available for this display; using H.264", s->Name());
      s->RestartCapture();
    });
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
  auto enc = MakeEncoder(w, h, mbps, id);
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

/// Capture thread: Opus, one AUDIO per 10 ms (over UDP on Wi-Fi).
void TabletSession::SendAudio(const Bytes& pcm) {
  auto l = link();
  if (!l->Connected()) return;
  if (c_.Opts().stats) stats_.Audio(pcm);
  std::scoped_lock lock(audio_m_);
  audio_encoder_.Push(pcm,
                      [&l](ByteView packet) { l->Send(Msg::kAudio, packet); });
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
    if (auto enc = MakeEncoder(w, h, BitrateMbps(), display_id_)) {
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
void TabletSession::Send(ByteView au, bool key,
                         const std::optional<Bytes>& config,
                         Clock::time_point captured, uint8_t part, bool last) {
  auto l = link();
  if (!l->Connected()) return;
  if (part == 0) {
    skipping_parts_ = !key && waiting_for_key_;
    if (skipping_parts_) return;
    waiting_for_key_ = false;
    part_frame_ = flow_.RegisterFrame(captured);
    part_bytes_ = 0;
    part_cost_ = {};
    part_time_ = {};
  } else if (skipping_parts_) {
    return;
  }
  bool measure = c_.Opts().stats;
  Clock::time_point start = measure ? Clock::now() : Clock::time_point{};
  SendCost cost;
  if (config) cost = l->Send(Msg::kConfig, *config);
  // Flags (bit 0 keyframe, bit 1 the last part), frame ID, part number, then
  // the picture as it is. All of it at once: a FRAME, without the part.
  bool whole = part == 0 && last;
  std::array<uint8_t, 6> head{
      static_cast<uint8_t>((key ? 1U : 0U) | (last && !whole ? 2U : 0U))};
  PutU32(head.data() + 1, part_frame_);
  head[5] = part;
  ByteView h(head.data(), whole ? 5 : 6);
  SendCost sent = l->Send(whole ? Msg::kFrame : Msg::kFramePart, h, au);
  if (!measure) return;
  part_cost_.datagrams += cost.datagrams + sent.datagrams;
  part_cost_.refused += cost.refused + sent.refused;
  part_cost_.in_system += cost.in_system + sent.in_system;
  part_bytes_ += h.size() + au.size();
  part_time_ += Clock::now() - start;
  if (last) stats_.CountFrame(part_bytes_, part_time_, part_cost_);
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
