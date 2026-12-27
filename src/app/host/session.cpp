// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/host/session.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"

namespace spanly
{

using platform::Codec;

namespace
{

/// Before starting the pipeline again: long enough for a burst of changes to
/// become one restart.
constexpr double kSettleSeconds = 0.1;

}  // namespace

DeviceSession::DeviceSession(std::string id, const Parts& parts)
    : id_(std::move(id)),
      opts_(parts.opts),
      settings_(parts.settings),
      streams_(parts.streams),
      displays_(parts.displays),
      backend_(parts.backend),
      host_(parts.host)
{}

/// Normally out of its stream by now (Stop). If not, it leaves on the main
/// thread: the last one out stops the capture, which can't be done from the
/// capture's own thread, where this may run.
DeviceSession::~DeviceSession()
{
  app_sound_.reset();  // waits for the sound it is still sending
  if (!stream_)
  {
    return;
  }
  const StreamMember* me = this;  // only compared, never used, once gone
  platform::RunOnMain([s = std::move(stream_), me] { s->Leave(me, nullptr); });
}

// MARK: Link

void DeviceSession::Activate(const std::shared_ptr<Link>& l)
{
  std::scoped_lock lock(m_);
  active_ = l;
}

std::shared_ptr<Link> DeviceSession::link() const
{
  std::scoped_lock lock(m_);
  auto l = active_.lock();
  return l && l->Connected() ? l : none_;
}

std::shared_ptr<Stream> DeviceSession::stream() const
{
  std::scoped_lock lock(m_);
  return stream_;
}

bool DeviceSession::Streaming() const
{
  return !paused_ && link()->Connected() && stream();
}

void DeviceSession::Pause()
{
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunOnMain([weak] {
    auto s = weak.lock();
    if (!s || s->paused_.exchange(true))
    {
      return;
    }
    Log("stopped sharing to {}; choose \"Resume Sharing\" in the Spanly menu "
        "to share again",
        s->Name());
    s->link()->Send(Msg::kStreamStop);  // the device drops the last picture
    s->SendDisplay(false);              // and may let its screen sleep
    s->Stop([weak] {
      if (auto stopped = weak.lock())
      {
        stopped->host_.UpdateSpeakers();
      }
    });
  });
}

void DeviceSession::Resume()
{
  if (!paused_.exchange(false))
  {
    return;
  }
  Log("sharing to {} again", Name());
  if (last_hello_ && link()->Connected())
  {
    OnHello(*last_hello_);
  }
}

std::string DeviceSession::Name() const
{
  // On the Android accessory: the name the device has on USB.
  if (auto name = host_.AccessoryName(link()))
  {
    return *name;
  }
  if (last_hello_ && !last_hello_->name.empty())
  {
    return last_hello_->name;
  }
  return settings_.device_name().value_or("Android device");
}

uint32_t DeviceSession::Serial() const
{
  if (id_ == kAnonymousDevice)
  {
    return 1;
  }
  // FNV-1a of its ID, as a positive int.
  constexpr uint32_t kOffsetBasis = 2166136261;
  constexpr uint32_t kPrime = 16777619;
  constexpr uint32_t kMaxSerial = std::numeric_limits<int32_t>::max();
  uint32_t hash = std::accumulate(
      id_.begin(), id_.end(), kOffsetBasis, [](uint32_t h, char ch) {
        return (h ^ static_cast<unsigned char>(ch)) * kPrime;
      });
  return std::max<uint32_t>(2, hash & kMaxSerial);
}

platform::Codec DeviceSession::codec() const
{
  auto s = stream();
  return s ? s->codec() : Codec::kH264;
}

std::optional<platform::DisplayId> DeviceSession::VirtualDisplayId() const
{
  return virtual_ ? std::optional(virtual_->Id()) : std::nullopt;
}

// MARK: Pipeline

std::optional<std::tuple<platform::DisplayId, int, int>>
DeviceSession::FindDisplay() const
{
  platform::DisplayId id = 0;
  if (Mirroring())
  {
    id = displays_.Main();
  }
  else if (opts_.display_name)
  {
    auto named = displays_.Named(*opts_.display_name);
    if (!named)
    {
      return std::nullopt;
    }
    id = *named;
  }
  else if (virtual_)
  {
    id = virtual_->Id();
  }
  else
  {
    return std::nullopt;
  }
  auto px = displays_.Pixels(id);
  if (!px)
  {
    return std::nullopt;
  }
  return std::tuple{id, px->first, px->second};
}

/// The size to encode at: the display's pixels, within the device's decoder
/// limits, and smaller on Wi-Fi (fewer pixels at a Wi-Fi bitrate: smoother,
/// with less lag).
std::pair<int, int> DeviceSession::StreamSize() const
{
  constexpr int kAnyHeight = kMaxScreenSide;
  constexpr int kWifiSide = 1280;
  constexpr int kMacroblock = 16;
  auto [w, h] = pixels_;
  auto fit = [&](int max_w, int max_h) {
    if (max_w <= 0 || max_h <= 0 || (w <= max_w && h <= max_h))
    {
      return;
    }
    double scale = std::min(static_cast<double>(max_w) / w,
                            static_cast<double>(max_h) / h);
    w = static_cast<int>(w * scale);
    h = static_cast<int>(h * scale);
  };
  if (opts_.max_width > 0)
  {
    fit(opts_.max_width, kAnyHeight);
  }
  // The device's decoder limit, e.g. 2560x1440 on MediaTek.
  if (last_hello_)
  {
    fit(last_hello_->max_w, last_hello_->max_h);
  }
  // Unless the user asked for every pixel (Retina, or Full: e.g. a computer
  // viewing this one on a fast network).
  if (OnWifi() && settings_.QualityFor(id_) != Quality::kRetina)
  {
    fit(kWifiSide, kWifiSide);
  }
  return {w - w % kMacroblock, h - h % kMacroblock};
}

void DeviceSession::StartPipeline()
{
  if (paused_)
  {
    return;
  }
  // A sleeping display can't be captured; waking restarts us.
  if (!host_.DisplayOn())
  {
    return;
  }
  auto found = FindDisplay();
  if (!found)
  {
    if (opts_.display_name)
    {
      Log("display \"{}\" not found; retrying", *opts_.display_name);
      ScheduleRestart(3);
    }
    return;
  }
  auto [id, pw, ph] = *found;
  pixels_ = {pw, ph};
  auto [w, h] = StreamSize();
  double mbps = BitrateMbps();
  // Only the first device plays the computer's sound: two would echo.
  sound_ = CapturesSound() && host_.Primary().get() == this;
  waiting_for_key_ = true;  // a stream running already: from its next keyframe
  StreamSettings settings{.display = id,
                          .width = w,
                          .height = h,
                          .fps = CurrentFps(),
                          .codec = WantedCodec()};
  auto joined = streams_.Join(settings, shared_from_this(), BitsPerSecond(mbps),
                              sound_, std::exchange(restart_mark_, 0));
  if (!joined)
  {
    return;
  }
  active_bitrate_ = current_bitrate_ = mbps;
  send_size_ = size_ != std::pair{w, h};
  {
    std::scoped_lock lock(m_);
    stream_ = joined;
  }
  display_id_ = id;
  size_ = {w, h};
}

void DeviceSession::ScheduleRestart(double delay)
{
  Reschedule(delay, true);
}

void DeviceSession::Reschedule(double delay, bool fresh)
{
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunOnMain([weak, delay, fresh] {
    auto s = weak.lock();
    if (!s)
    {
      return;
    }
    uint64_t gen = ++s->restart_generation_;
    if (fresh)
    {
      s->restart_mark_ = s->streams_.Mark();
    }
    platform::RunAfter(delay, [weak, gen] {
      auto due = weak.lock();
      // Replaced by a later restart.
      if (!due || gen != due->restart_generation_)
      {
        return;
      }
      due->LeaveStream([weak] {
        platform::RunOnMain([weak] {
          if (auto left = weak.lock())
          {
            left->StartPipeline();
          }
        });
      });
    });
  });
}

void DeviceSession::LeaveStream(std::function<void()> done)
{
  std::unique_lock lock(m_);
  std::shared_ptr<Stream> s = std::move(stream_);
  stream_ = nullptr;
  lock.unlock();
  if (s)
  {
    s->Leave(this, std::move(done));
  }
  else if (done)
  {
    done();
  }
}

void DeviceSession::RestartCapture()
{
  if (!stream())
  {
    return;
  }
  size_ = {0, 0};  // re-send SIZE and a keyframe once capture restarts
  ScheduleRestart(kSettleSeconds);
}

/// "Automatic" takes each app's sound instead (FollowApps), except when
/// mirroring: the picture is on both screens, and so is the sound.
bool DeviceSession::CapturesSound() const
{
  switch (settings_.sound())
  {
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
void DeviceSession::SendAudio(ByteView pcm)
{
  auto l = link();
  if (!l->Connected())
  {
    return;
  }
  if (opts_.stats)
  {
    stats_.Audio(pcm);
  }
  std::scoped_lock lock(audio_m_);
  audio_encoder_.Push(pcm,
                      [&l](ByteView packet) { l->Send(Msg::kAudio, packet); });
}

void DeviceSession::FollowApps(
    const std::optional<std::vector<platform::App>>& apps)
{
  if (!apps)
  {
    if (app_sound_)
    {
      Log("{} no longer plays apps' sound", Name());
    }
    app_sound_.reset();
    app_names_.clear();
    return;
  }
  if (!app_sound_)
  {
    app_sound_ = backend_.app_sound();
    if (!app_sound_)
    {
      return;
    }
    app_sound_->on_audio = [this](ByteView pcm) { SendAudio(pcm); };
  }
  std::vector<int> pids;
  std::vector<std::string> names;
  for (const auto& app : *apps)
  {
    pids.push_back(app.pid);
    names.push_back(app.name);
  }
  std::ranges::sort(names);
  if (names != app_names_)
  {
    std::string list;
    for (const auto& n : names)
    {
      list += (list.empty() ? "" : ", ") + n;
    }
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
void DeviceSession::FollowLink()
{
  auto [w, h] = StreamSize();
  auto s = stream();
  int bps = BitsPerSecond(BitrateMbps());
  if (s && size_ != std::pair{w, h} && pixels_.first > 0)
  {
    if (!streams_.Resize(s, this, w, h))
    {
      flow_.Reset(MaxInFlight());
      size_ = {0, 0};  // SIZE and a keyframe once it is in the other
      Reschedule(kSettleSeconds, false);
      return;
    }
    size_ = {w, h};
    active_bitrate_ = current_bitrate_ = BitrateMbps();
    s->SetBitrate(this, bps);
    Log("{}: streaming at {}x{}, {} Mbit/s over {}", Name(), w, h,
        BitrateMbps(), Link::KindName(link()->kind()));
  }
  else if (s && active_bitrate_ != BitrateMbps())
  {
    active_bitrate_ = current_bitrate_ = BitrateMbps();
    s->SetBitrate(this, bps);
  }
  StartStream();
}

void DeviceSession::Stop(std::function<void()> done)
{
  ++restart_generation_;
  ++teardown_generation_;
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  LeaveStream([weak, done = std::move(done)] {
    platform::RunOnMain([weak, done] {
      if (auto s = weak.lock())
      {
        s->virtual_.reset();
        s->size_ = {0, 0};
      }
      if (done)
      {
        done();
      }
    });
  });
}

void DeviceSession::SetViewing(bool on)
{
  if (on == viewing_.exchange(on))
  {
    return;
  }
  if (on && stream())
  {
    StartStream();
  }
}

void DeviceSession::RequestKeyframe()
{
  if (auto s = stream())
  {
    s->RequestKeyframe();
  }
}

void DeviceSession::Acked(uint32_t frame_id)
{
  if (auto ms = flow_.Acked(frame_id))
  {
    stats_.Latency(*ms);
  }
}

void DeviceSession::StartStream()
{
  host_.UpdateSpeakers();
  host_.UpdateMicrophone();
  flow_.Reset(MaxInFlight());
  SendSize();
  SendDisplay(host_.DisplayOn());
  waiting_for_key_ = true;
  if (auto s = stream())
  {
    s->RequestKeyframe();
    s->ResendLast();
  }
}

void DeviceSession::SendSize() const
{
  FixedBytes<kSizeLength> p;
  p.U32(static_cast<uint32_t>(size_.first))
      .U32(static_cast<uint32_t>(size_.second))
      .U32(static_cast<uint32_t>(codec()));
  link()->Send(Msg::kSize, p);
}

void DeviceSession::SendDisplay(bool on) const
{
  link()->Send(Msg::kDisplay, FixedBytes<1>().U8(on ? 1 : 0));
}

uint32_t DeviceSession::MaxInFlight() const
{
  return OnWifi() ? kWifiInFlight : kUsbInFlight;
}

/// Show the cursor on the device only when the computer's own mouse put it
/// there, never because a touch borrowed it (that would leave a stray pointer
/// in the picture).
void DeviceSession::UpdateCursorVisibility(platform::Point cursor,
                                           bool touch_active)
{
  auto s = stream();
  if (!s)
  {
    return;
  }
  s->SetShowsCursor(displays_.Bounds(display_id_).Contains(cursor) &&
                    !touch_active);
}

void DeviceSession::PlaceDisplay(platform::Placement position,
                                 const std::vector<platform::DisplayId>& others)
{
  if (virtual_)
  {
    virtual_->Place(position, others);
  }
}

void DeviceSession::SetDisplayAwake(bool on)
{
  if (paused_)
  {
    return;  // the device already knows it may sleep
  }
  SendDisplay(on);
  if (on && stream())
  {
    ScheduleRestart(0.5);
  }
}

}  // namespace spanly
