// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/host/session.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "app/host/controller.hpp"
#include "core/log.hpp"

namespace spanly {

using platform::Codec;

DeviceSession::DeviceSession(std::string id, Controller& controller)
    : id_(std::move(id)), c_(controller) {}

/// Normally out of its stream by now (Stop). If not, it leaves on the main
/// thread: the last one out stops the capture, which can't be done from the
/// capture's own thread, where this may run.
DeviceSession::~DeviceSession() {
  app_sound_.reset();  // waits for the sound it is still sending
  if (!stream_) return;
  const StreamMember* me = this;  // only compared, never used, once gone
  platform::RunOnMain([s = std::move(stream_), me] { s->Leave(me, nullptr); });
}

// MARK: Link

void DeviceSession::Activate(const std::shared_ptr<Link>& l) {
  std::scoped_lock lock(m_);
  active_ = l;
}

std::shared_ptr<Link> DeviceSession::link() const {
  std::scoped_lock lock(m_);
  auto l = active_.lock();
  return l && l->Connected() ? l : Link::None();
}

std::shared_ptr<Stream> DeviceSession::stream() const {
  std::scoped_lock lock(m_);
  return stream_;
}

bool DeviceSession::Streaming() const {
  return !paused_ && link()->Connected() && stream();
}

void DeviceSession::Pause() {
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunOnMain([weak] {
    auto s = weak.lock();
    if (!s || s->paused_.exchange(true)) return;
    Log("stopped sharing to {}; choose \"Resume Sharing\" in the Spanly menu "
        "to share again",
        s->Name());
    s->link()->Send(Msg::kStreamStop);  // the device drops the last picture
    Bytes off{0};
    s->link()->Send(Msg::kDisplay, off);  // and may let its screen sleep
    s->Stop([weak] {
      if (auto s = weak.lock()) s->c_.UpdateSpeakers();
    });
  });
}

void DeviceSession::Resume() {
  if (!paused_.exchange(false)) return;
  Log("sharing to {} again", Name());
  if (last_hello_ && link()->Connected()) OnHello(*last_hello_);
}

std::string DeviceSession::Name() const {
  // On the Android accessory: the name the device has on USB.
  if (auto usb = c_.Usb(); usb && link() == usb) {
    if (auto t = usb->Device()) return t->name;
  }
  if (last_hello_ && !last_hello_->name.empty()) return last_hello_->name;
  return c_.settings().device_name().value_or("Android device");
}

uint32_t DeviceSession::Serial() const {
  if (id_ == Controller::kAnonymousDevice) return 1;
  uint32_t hash = std::accumulate(
      id_.begin(), id_.end(), 2166136261U, [](uint32_t h, char ch) {  // FNV-1a
        return (h ^ static_cast<unsigned char>(ch)) * 16777619U;
      });
  return std::max<uint32_t>(2, hash & 0x7fffffffU);
}

platform::Codec DeviceSession::codec() const {
  auto s = stream();
  return s ? s->codec() : Codec::kH264;
}

std::optional<platform::DisplayId> DeviceSession::VirtualDisplayId() const {
  return virtual_ ? std::optional(virtual_->Id()) : std::nullopt;
}

// MARK: Pipeline

std::optional<std::tuple<platform::DisplayId, int, int>>
DeviceSession::FindDisplay() const {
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

/// The size to encode at: the display's pixels, within the device's decoder
/// limits, and smaller on Wi-Fi (fewer pixels at a Wi-Fi bitrate: smoother,
/// with less lag).
std::pair<int, int> DeviceSession::StreamSize() const {
  auto [w, h] = pixels_;
  auto fit = [&](int max_w, int max_h) {
    if (max_w <= 0 || max_h <= 0 || (w <= max_w && h <= max_h)) return;
    double scale = std::min(static_cast<double>(max_w) / w,
                            static_cast<double>(max_h) / h);
    w = static_cast<int>(w * scale);
    h = static_cast<int>(h * scale);
  };
  if (c_.Opts().max_width > 0) fit(c_.Opts().max_width, 1 << 20);
  // The device's decoder limit, e.g. 2560x1440 on MediaTek.
  if (last_hello_) fit(last_hello_->max_w, last_hello_->max_h);
  // Unless the user asked for every pixel (Retina, or Full: e.g. a computer
  // viewing this one on a fast network).
  if (OnWifi() && c_.settings().QualityFor(id_) != Quality::kRetina)
    fit(1280, 1280);
  return {w & ~15, h & ~15};  // whole macroblocks
}

void DeviceSession::StartPipeline() {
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
  // Only the first device plays the computer's sound: two would echo.
  sound_ = CapturesSound() && c_.Primary().get() == this;
  waiting_for_key_ = true;  // a stream running already: from its next keyframe
  StreamSettings settings{.display = id,
                          .width = w,
                          .height = h,
                          .fps = CurrentFps(),
                          .codec = WantedCodec()};
  auto joined = c_.streams().Join(settings, shared_from_this(),
                                  static_cast<int>(mbps * 1'000'000), sound_,
                                  std::exchange(restart_mark_, 0));
  if (!joined) return;
  active_bitrate_ = current_bitrate_ = mbps;
  send_size_ = size_ != std::pair{w, h};
  {
    std::scoped_lock lock(m_);
    stream_ = joined;
  }
  display_id_ = id;
  size_ = {w, h};
}

void DeviceSession::ScheduleRestart(double delay) { Reschedule(delay, true); }

void DeviceSession::Reschedule(double delay, bool fresh) {
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunOnMain([weak, delay, fresh] {
    auto s = weak.lock();
    if (!s) return;
    uint64_t gen = ++s->restart_generation_;
    if (fresh) s->restart_mark_ = s->c_.streams().Mark();
    platform::RunAfter(delay, [weak, gen] {
      auto s = weak.lock();
      // Replaced by a later restart.
      if (!s || gen != s->restart_generation_) return;
      s->LeaveStream([weak] {
        platform::RunOnMain([weak] {
          if (auto s = weak.lock()) s->StartPipeline();
        });
      });
    });
  });
}

void DeviceSession::LeaveStream(std::function<void()> done) {
  std::unique_lock lock(m_);
  std::shared_ptr<Stream> s = std::move(stream_);
  stream_ = nullptr;
  lock.unlock();
  if (s) {
    s->Leave(this, std::move(done));
  } else if (done) {
    done();
  }
}

void DeviceSession::RestartCapture() {
  if (!stream()) return;
  size_ = {0, 0};  // re-send SIZE and a keyframe once capture restarts
  ScheduleRestart(0.1);
}

/// "Automatic" takes each app's sound instead (FollowApps), except when
/// mirroring: the picture is on both screens, and so is the sound.
bool DeviceSession::CapturesSound() const {
  switch (c_.settings().sound()) {
    case Sound::kMac:
      return false;
    case Sound::kBoth:
    case Sound::kDevice:
      return true;
    case Sound::kAuto:
      return Mirroring() || !platform::Supports(platform::Feature::kAppSound);
  }
  return false;
}

/// Capture thread: Opus, one AUDIO per 10 ms (over UDP on Wi-Fi).
void DeviceSession::SendAudio(const Bytes& pcm) {
  auto l = link();
  if (!l->Connected()) return;
  if (c_.Opts().stats) stats_.Audio(pcm);
  std::scoped_lock lock(audio_m_);
  audio_encoder_.Push(pcm,
                      [&l](ByteView packet) { l->Send(Msg::kAudio, packet); });
}

void DeviceSession::FollowApps(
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

/// The device moved to another link (e.g. the cable came out): new bitrate, and
/// a new stream size if that link wants one. A stream of its own keeps its
/// capture running, resized in place; from a shared one it moves to a stream of
/// that size.
void DeviceSession::FollowLink() {
  auto [w, h] = StreamSize();
  auto s = stream();
  int bps = static_cast<int>(BitrateMbps() * 1'000'000);
  if (s && size_ != std::pair{w, h} && pixels_.first > 0) {
    if (!c_.streams().Resize(s, this, w, h)) {
      flow_.Reset(OnWifi() ? 6 : 3);
      size_ = {0, 0};  // SIZE and a keyframe once it is in the other
      Reschedule(0.1, false);
      return;
    }
    size_ = {w, h};
    active_bitrate_ = current_bitrate_ = BitrateMbps();
    s->SetBitrate(this, bps);
    Log("{}: streaming at {}x{}, {} Mbit/s over {}", Name(), w, h,
        BitrateMbps(), Link::KindName(link()->kind()));
  } else if (s && active_bitrate_ != BitrateMbps()) {
    active_bitrate_ = current_bitrate_ = BitrateMbps();
    s->SetBitrate(this, bps);
  }
  StartStream();
}

void DeviceSession::Stop(std::function<void()> done) {
  ++restart_generation_;
  ++teardown_generation_;
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  LeaveStream([weak, done = std::move(done)] {
    platform::RunOnMain([weak, done] {
      if (auto s = weak.lock()) {
        s->virtual_.reset();
        s->size_ = {0, 0};
      }
      if (done) done();
    });
  });
}

void DeviceSession::SetViewing(bool on) {
  if (on == viewing_.exchange(on)) return;
  if (on && stream()) StartStream();
}

void DeviceSession::RequestKeyframe() {
  if (auto s = stream()) s->RequestKeyframe();
}

void DeviceSession::Acked(uint32_t frame_id) {
  if (auto ms = flow_.Acked(frame_id)) stats_.Latency(*ms);
}

void DeviceSession::StartStream() {
  c_.UpdateSpeakers();
  c_.UpdateMicrophone();
  flow_.Reset(OnWifi() ? 6 : 3);
  SendSize();
  Bytes on{static_cast<uint8_t>(c_.DisplayOn() ? 1 : 0)};
  link()->Send(Msg::kDisplay, on);
  waiting_for_key_ = true;
  if (auto s = stream()) {
    s->RequestKeyframe();
    s->ResendLast();
  }
}

void DeviceSession::SendSize() const {
  Bytes p;
  PutU32(p, static_cast<uint32_t>(size_.first));
  PutU32(p, static_cast<uint32_t>(size_.second));
  PutU32(p, static_cast<uint32_t>(codec()));
  link()->Send(Msg::kSize, p);
}

/// Show the cursor on the device only when the computer's own mouse put it
/// there, never because a touch borrowed it (that would leave a stray pointer
/// in the picture).
void DeviceSession::UpdateCursorVisibility(platform::Point cursor,
                                           bool touch_active) {
  auto s = stream();
  if (!s) return;
  s->SetShowsCursor(platform::DisplayBounds(display_id_).Contains(cursor) &&
                    !touch_active);
}

void DeviceSession::PlaceDisplay(
    const std::string& position,
    const std::vector<platform::DisplayId>& others) {
  if (virtual_) virtual_->Place(position, others);
}

void DeviceSession::SetDisplayAwake(bool on) {
  if (paused_) return;  // the device already knows it may sleep
  Bytes p{static_cast<uint8_t>(on ? 1 : 0)};
  link()->Send(Msg::kDisplay, p);
  if (on && stream()) ScheduleRestart(0.5);
}

}  // namespace spanly
