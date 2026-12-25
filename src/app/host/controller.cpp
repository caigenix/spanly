// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/host/controller.hpp"

#include <algorithm>
#include <format>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/env.hpp"
#include "core/log.hpp"
#include "spanly/version.hpp"

namespace spanly {

Controller::Controller(Options opts)
    : opts_(std::move(opts)),
      computer_id_(settings_.computer_id()),
      name_(PairingName()),
      paired_(
          settings_.paired_devices(),
          [this](const std::string& s) { settings_.set_paired_devices(s); }),
      pointer_(platform::Pointer::Create()) {
  if (opts_.usb) {
    usb_ = UsbLink::Create([this] { return ChosenSerial(); }, name_,
                           ToHex(computer_id_));
  }
  UdpEndpoint::Shared().SetEnabled(opts_.udp);
  wifi_ = std::make_unique<TcpListener>(
      TcpListener::kWifiPort,
      [this](const std::string& id) { return paired_.SecretFor(id); },
      computer_id_);
  beacon_ =
      std::make_unique<Beacon>(name_, computer_id_, TcpListener::kWifiPort);
}

Controller::~Controller() = default;

void Controller::Start() {
  Log("Spanly {} starting", kVersion);
  if (!platform::AccessibilityAllowed()) {
    Log("touch input disabled until Spanly has Accessibility permission "
        "(System Settings > Privacy & Security > Accessibility)");
  }
  pointer_->restore_cursor =
      opts_.restore_cursor.value_or(settings_.restore_cursor());
  if (usb_) {
    Wire(usb_);
    // Only now: a device that is already waiting answers at once.
    usb_->Start();
  }
  if (opts_.usb) StartMux();
  wifi_->on_connection = [this](const std::shared_ptr<TcpLink>& l) { Wire(l); };
  wifi_->on_pairing = [this](net::Socket s, const std::string& peer) {
    PairByCode(std::move(s), peer);
  };
  SetWifi(settings_.wifi());
  platform::SetCpuEncoding(settings_.cpu_encoding());

  Every(0.1, [this] {
    auto here = platform::CursorLocation();
    for (auto& s : sessions_)
      s->UpdateCursorVisibility(here, pointer_->TouchActive());
  });
  Every(1, [this] {
    for (auto& s : sessions_) s->AdaptBitrate();
    RouteAppSound();
  });
  if (opts_.stats) {
    Every(5, [this] {
      for (auto& s : sessions_) {
        if (auto line = s->stats().Report(5)) Log("{}: {}", s->Name(), *line);
      }
    });
  }
  platform::WatchSystem({
      .display_power = [this](bool awake) { SetDisplayAwake(awake); },
      .screens_changed =
          [this] {
            for (auto& s : sessions_) {
              if (opts_.display_name || s->VirtualDisplayId() ||
                  (s->Mirroring() && s->Streaming())) {
                s->ScheduleRestart();
              }
            }
          },
      .will_quit = [] { platform::RestoreSpeakers(); },
  });
  on_battery_ = platform::OnBattery();
  Every(5, [this] { CheckPower(); });
  bool extend = platform::Supports(platform::Feature::kExtend);
  Log("waiting for devices (USB{}); {} when one connects",
      settings_.wifi() ? ", Wi-Fi" : "",
      extend ? "a virtual display appears" : "it mirrors the main screen");
}

void Controller::Every(double seconds, std::function<void()> fn) {
  auto tick = std::make_shared<std::function<void()>>();
  *tick = [seconds, fn = std::move(fn), weak = std::weak_ptr(tick)] {
    fn();
    if (auto t = weak.lock()) platform::RunAfter(seconds, [t] { (*t)(); });
  };
  // Live as long as the app.
  static std::vector<std::shared_ptr<std::function<void()>>> timers;
  timers.push_back(tick);
  platform::RunAfter(seconds, [tick] { (*tick)(); });
}

std::string Controller::PairingName() {
  // SPANLY_COMPUTER_NAME pretends to be another computer, e.g. to try a device
  // paired with two.
  return Env("SPANLY_COMPUTER_NAME")
      .value_or(platform::ComputerName())
      .substr(0, 200);
}

std::string Controller::ChosenSerial() const {
  return settings_.device_serial().value_or("");
}

std::vector<UsbDevice> Controller::UsbDevices() const {
  return usb_ ? usb_->Devices() : std::vector<UsbDevice>{};
}

std::vector<std::pair<std::string, std::string>> Controller::StreamStatus()
    const {
  std::vector<std::pair<std::string, std::string>> out;
  for (const auto& s : sessions_) {
    auto [w, h] = s->Size();
    if (!s->Streaming() || w == 0) continue;
    const char* via = s->OnUsb() ? "USB" : "Wi-Fi";
    out.emplace_back(
        s->Name(),
        std::format("{}×{} · {} · {}", w, h,
                    s->codec() == platform::Codec::kHevc ? "HEVC" : "H.264",
                    via));
  }
  return out;
}

void Controller::ApplySettings(bool recreate_display) {
  pointer_->restore_cursor =
      opts_.restore_cursor.value_or(settings_.restore_cursor());
  if (recreate_display) {
    for (auto& s : sessions_) s->RecreateDisplay();
    return;
  }
  for (auto& s : sessions_) s->PlaceDisplay(Position(), VirtualDisplays());
}

void Controller::SetMode(const std::shared_ptr<DeviceSession>& s, Mode m) {
  bool changed = settings_.ModeFor(s->Id()) != m;
  settings_.SetModeFor(s->Id(), m);
  if (changed) {
    Log("{} now {}", s->Name(),
        m == Mode::kMirror ? "mirrors the main screen" : "extends the desktop");
    s->RecreateDisplay();
  }
  s->SendMode();
  s->SendDisplayOptions();  // what it can choose depends on the mode
}

void Controller::SetDisplayOptions(const std::shared_ptr<DeviceSession>& s,
                                   Quality q, int text_size, int fps) {
  bool resolution = settings_.QualityFor(s->Id()) != q;
  bool text = settings_.TextSizeFor(s->Id()) != text_size;
  bool rate = settings_.FrameRateFor(s->Id()) != fps;
  settings_.SetQualityFor(s->Id(), q);
  settings_.SetTextSizeFor(s->Id(), text_size);
  settings_.SetFrameRateFor(s->Id(), fps);
  if (resolution) {
    Log("{}: resolution {}", s->Name(), QualityValue(q));
    s->RecreateDisplay();  // its text size and frame rate come with it
  } else {
    if (text) s->ApplyTextSize();
    if (rate) {
      Log("{}: {} fps", s->Name(), s->CurrentFps());
      s->ApplyFrameRate();
    }
  }
  s->SendDisplayOptions();
}

void Controller::SetNativeTouch(bool on) {
  settings_.set_native_touch(on);
  for (const auto& s : sessions_) s->SendMode();
}

void Controller::RestartCapture() {
  for (auto& s : sessions_) s->RestartCapture();
}

/// On battery, Automatic frame rates drop to --battery-fps (30), and come back
/// on power.
void Controller::CheckPower() {
  bool now = platform::OnBattery();
  if (now == on_battery_) return;
  on_battery_ = now;
  if (opts_.battery_fps <= 0 || opts_.fps) return;
  Log("{}", now ? "on battery" : "on power");
  for (auto& s : sessions_) {
    if (s->Streaming() && settings_.FrameRateFor(s->Id()) == 0)
      s->ScheduleRestart(0.2);
  }
}

void Controller::ChooseDevice(const UsbDevice& t) {
  settings_.SetDevice(t.serial, t.name);
  Log("using {} ({}) as the second screen", t.name, t.serial);
}

// MARK: Links

/// Route a connection's messages to the device it belongs to. Callbacks arrive
/// on the link's thread.
void Controller::Wire(const std::shared_ptr<Link>& l) {
  std::weak_ptr<Link> weak = l;
  l->on_hello = [this, weak](const Hello& h) {
    platform::RunOnMain([this, weak, h] {
      if (auto l = weak.lock()) OnHello(h, l);
    });
  };
  // Kept until the main thread has seen it: only the link's own threads hold it
  // otherwise, and they may end first (the device's display then stayed).
  l->on_disconnect = [this, weak] {
    if (auto l = weak.lock()) platform::RunOnMain([this, l] { Closed(l); });
  };
  l->on_keyframe_request = [weak] {
    auto l = weak.lock();
    if (auto s = l ? l->Session() : nullptr) s->RequestKeyframe();
  };
  l->on_ack = [weak](uint32_t frame_id) {
    auto l = weak.lock();
    if (auto s = l ? l->Session() : nullptr) s->Acked(frame_id);
  };
  // Input goes to the display of the device it came from.
  auto input = [this, weak](std::function<void(platform::Pointer&)> event) {
    auto l = weak.lock();
    auto s = l ? l->Session() : nullptr;
    if (!s) return;
    // Std::function owns it (analyzer false positive)
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    platform::RunOnMain([this, s, event = std::move(event)] {
      if (!platform::AccessibilityAllowed()) return;
      pointer_->display = s->display_id();
      event(*pointer_);
    });
  };
  l->on_touch = [input](uint8_t a, float x, float y) {
    input([=](platform::Pointer& p) { p.Touch(a, x, y); });
  };
  l->on_scroll = [input](uint8_t kind, uint8_t phase, bool last, float x,
                         float y, float dx, float dy) {
    input([=](platform::Pointer& p) {
      p.Scroll(kind, phase, last, x, y, dx, dy);
    });
  };
  l->on_pen = [input](const PenEvent& e) {
    input([=](platform::Pointer& p) { p.Pen(e); });
  };
  l->on_mouse = [input](const MouseEvent& e) {
    input([=](platform::Pointer& p) { p.Mouse(e); });
  };
  l->on_wheel = [input](float x, float y, float dx, float dy) {
    input([=](platform::Pointer& p) { p.Wheel(x, y, dx, dy); });
  };
  l->on_key = [input](const KeyEvent& k) {
    if (k.kind == KeyEvent::kHid) {
      input([=](platform::Pointer& p) { p.Key(k.usage, k.pressed); });
    } else if (k.kind == KeyEvent::kText && !k.text.empty()) {
      input([=](platform::Pointer& p) { p.Text(k.text); });
    }
  };
  l->on_touches = [input](const std::vector<Finger>& fingers) {
    input([=](platform::Pointer& p) { p.Touches(fingers); });
  };
  l->on_zoom = [input](int8_t dir, float x, float y) {
    input([=](platform::Pointer& p) { p.Zoom(dir, x, y); });
  };
  l->on_mic_audio = [this, weak](const Bytes& pcm) {
    auto l = weak.lock();
    auto s = l ? l->Session() : nullptr;
    std::scoped_lock lock(mic_lock_);
    if (s && s == mic_session_.lock() && mic_player_) mic_player_->Play(pcm);
  };
  WireShare(l);
  l->on_set_mode = [this, weak](uint8_t mode) {
    platform::RunOnMain([this, weak, mode] {
      auto l = weak.lock();
      if (auto s = l ? l->Session() : nullptr)
        SetMode(s, mode == 1 ? Mode::kMirror : Mode::kExtend);
    });
  };
  l->on_set_display_options = [this, weak](uint8_t resolution, int text,
                                           int fps) {
    platform::RunOnMain([this, weak, resolution, text, fps] {
      auto l = weak.lock();
      auto s = l ? l->Session() : nullptr;
      if (!s) return;
      auto offered = [](const auto& list, int v) {
        return std::ranges::find(list, v) == std::end(list) ? 0 : v;
      };
      Quality q = resolution == 1   ? Quality::kRetina
                  : resolution == 2 ? Quality::kStandard
                                    : Quality::kAuto;
      settings_.set_quality(q);  // and for the next new device
      SetDisplayOptions(s, q, offered(kTextSizes, text),
                        offered(kFrameRates, fps));
    });
  };
  l->on_viewing = [weak](bool viewing) {
    platform::RunOnMain([weak, viewing] {
      auto l = weak.lock();
      if (!l) return;
      auto s = l->Session();
      // Before HELLO (its user is still asked) there is no session yet.
      if (!s) l->viewing_before_hello = viewing;
      if (s) s->SetViewing(viewing);
    });
  };
}

void Controller::OnHello(const Hello& h, const std::shared_ptr<Link>& l) {
  // Over Wi-Fi the device proved who it is: that is its ID, whatever its HELLO
  // says.
  // An iPad or iPhone on the cable streams once trusted (asked the first time).
  if (auto cable = std::dynamic_pointer_cast<PlainLink>(l);
      cable && !TrustCable(h, cable)) {
    return;
  }
  std::string device_id = l->DeviceId();
  if (device_id.empty()) device_id = h.id;
  if (device_id.empty()) device_id = kAnonymousDevice;
  if (l->kind() == Link::Kind::kWifi) paired_.Used(device_id, h.name);
  auto it = std::ranges::find_if(sessions_,
                                 [&](auto& s) { return s->Id() == device_id; });
  std::shared_ptr<DeviceSession> s;
  if (it != sessions_.end()) {
    s = *it;
  } else {
    s = std::make_shared<DeviceSession>(device_id, *this);
    sessions_.push_back(s);
  }
  l->SetSession(s);
  s->Activate(l);
  if (auto v = std::exchange(l->viewing_before_hello, std::nullopt))
    s->SetViewing(*v);
  // Who this computer is, for devices that tell computers apart by ID (before
  // PAIR, which it names).
  if ((h.caps & 4U) != 0) {
    Bytes identity = computer_id_;
    identity.insert(identity.end(), name_.begin(), name_.end());
    l->Send(Msg::kIdentity, identity);
  }
  if (l == usb_) RememberDevice(h);
  s->OnHello(h);
  s->SendMode();
  s->SendDisplayOptions();
}

void Controller::Closed(const std::shared_ptr<Link>& l) {
  auto s = l->Session();
  if (!s) return;
  l->SetSession(nullptr);              // a reconnect binds again with its HELLO
  if (s->link()->Connected()) return;  // already moved to another link
  // Keys or buttons held when it went would otherwise stay down.
  pointer_->ReleaseAll();
  s->SetViewing(true);
  {
    std::unique_lock lock(share_lock_);
    bool shown = s == share_session_.lock();
    lock.unlock();
    if (shown) HideDeviceScreen();
  }
  UpdateSpeakers();
  UpdateMicrophone();
  s->ScheduleTeardown();
}

void Controller::Remove(const std::shared_ptr<DeviceSession>& s) {
  std::erase(sessions_, s);
  // The next device now plays the sound.
  if (settings_.sound() != Sound::kMac) {
    if (auto p = Primary()) p->RestartCapture();
  }
  UpdateSpeakers();
  UpdateMicrophone();
}

std::shared_ptr<DeviceSession> Controller::Primary() const {
  auto it = std::ranges::find_if(
      sessions_, [](const auto& s) { return s->link()->Connected(); });
  if (it != sessions_.end()) return *it;
  return sessions_.empty() ? nullptr : sessions_.front();
}

std::vector<platform::DisplayId> Controller::VirtualDisplays() const {
  std::vector<platform::DisplayId> ids;
  for (const auto& s : sessions_) {
    if (auto id = s->VirtualDisplayId()) ids.push_back(*id);
  }
  return ids;
}

/// The device on the cable is the one the user chose ("Use … as a second
/// screen?" or the Device menu; Spanly touches no other), and it asked its own
/// user before saying HELLO: that pairs it. Its Wi-Fi secret (a new one if it
/// was paired another way) lets it connect wirelessly later, unasked.
void Controller::RememberDevice(const Hello& h) {
  auto t = usb_ ? usb_->Device() : std::nullopt;
  if (!t || t->serial.empty() || t->serial != ChosenSerial()) return;
  if (h.id.empty()) {
    Log("{} didn't say its ID: update Spanly on it to pair it", t->name);
    return;
  }
  bool known = paired_.PairedOnCable(h.id, t->serial);
  std::string name = h.name.empty() ? t->name : h.name;
  Bytes pair = paired_.Pair(h.id, name, t->serial, false);
  if (!known) Log("paired with {} over USB", name);
  pair.insert(pair.end(), name_.begin(), name_.end());
  usb_->Send(Msg::kPair, pair);
  if (settings_.device_name() != t->name)
    settings_.SetDevice(t->serial, t->name);
}

void Controller::SetWifi(bool enabled) {
  settings_.set_wifi(enabled);
  wifi_->SetEnabled(enabled);
  if (enabled) {
    // For devices Bonjour doesn't reach (e.g. on the device's hotspot)
    beacon_->Start();
    Log("accepting paired devices over Wi-Fi on port {}",
        TcpListener::kWifiPort);
  } else {
    beacon_->Stop();
  }
}

void Controller::SetDisplayAwake(bool on) {
  if (on == display_on_) return;
  display_on_ = on;
  Log("{}", on ? "display awake -> waking devices"
               : "display asleep -> sleeping devices");
  for (auto& s : sessions_) s->SetDisplayAwake(on);
}

/// "Device Only" sound mutes the computer while it streams to a device.
void Controller::UpdateSpeakers() {
  bool streaming =
      std::ranges::any_of(sessions_, [](auto& s) { return s->Streaming(); });
  if (settings_.sound() == Sound::kDevice && streaming) {
    platform::MuteSpeakers();
  } else {
    platform::RestoreSpeakers();
  }
}

void Controller::RouteAppSound() {
  bool on = settings_.sound() == Sound::kAuto &&
            platform::Supports(platform::Feature::kAppSound);
  for (auto& s : sessions_) {
    auto display = s->VirtualDisplayId();
    if (on && display && s->Streaming() && !s->Mirroring()) {
      s->FollowApps(platform::AppsOnDisplay(*display));
    } else {
      s->FollowApps(std::nullopt);
    }
  }
}

/// The first device's microphone as "Spanly Microphone", to match the setting
/// and the connections.
void Controller::UpdateMicrophone() {
  std::shared_ptr<DeviceSession> target;
  if (settings_.device_microphone() && platform::MicrophoneInstalled()) {
    auto p = Primary();
    if (p && p->link()->Connected()) target = p;
  }
  std::scoped_lock l(mic_lock_);
  auto current = mic_session_.lock();
  if (target == current && (target != nullptr) == (mic_player_ != nullptr))
    return;
  if (current) current->link()->Send(Msg::kMicStop);
  mic_session_.reset();
  mic_player_.reset();
  if (!target) return;
  mic_player_ = platform::PcmPlayer::Create(1, platform::kMicrophoneUid);
  if (!mic_player_) {
    Log("could not open Spanly Microphone");
    return;
  }
  mic_session_ = target;
  target->link()->Send(Msg::kMicStart);
  Log("using {}'s microphone as Spanly Microphone", target->Name());
}

}  // namespace spanly
