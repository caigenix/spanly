// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/controller.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/code_pairing.hpp"
#include "core/env.hpp"
#include "core/log.hpp"
#include "spanly/version.hpp"

namespace spanly {

using std::chrono_literals::operator""s;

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
      [this](const std::string& id) { return paired_.SecretFor(id); });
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
    // Only now: a tablet that is already waiting answers at once.
    usb_->Start();
  }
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
  Log("waiting for devices (USB{}); a virtual display appears when one "
      "connects",
      settings_.wifi() ? ", Wi-Fi" : "");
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
  // SPANLY_COMPUTER_NAME pretends to be another computer, e.g. to try a tablet
  // paired with two.
  return Env("SPANLY_COMPUTER_NAME")
      .value_or(platform::ComputerName())
      .substr(0, 200);
}

std::string Controller::ChosenSerial() const {
  return settings_.device_serial().value_or("");
}

std::vector<UsbTablet> Controller::Tablets() const {
  return usb_ ? usb_->Tablets() : std::vector<UsbTablet>{};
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

void Controller::SetMode(const std::shared_ptr<TabletSession>& s, Mode m) {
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

void Controller::SetDisplayOptions(const std::shared_ptr<TabletSession>& s,
                                   Quality q, int text_size) {
  bool resolution = settings_.QualityFor(s->Id()) != q;
  bool text = settings_.TextSizeFor(s->Id()) != text_size;
  settings_.SetQualityFor(s->Id(), q);
  settings_.SetTextSizeFor(s->Id(), text_size);
  if (resolution) {
    Log("{}: resolution {}", s->Name(), QualityValue(q));
    s->RecreateDisplay();  // its text size comes with the new display
  } else if (text) {
    s->ApplyTextSize();
  }
  s->SendDisplayOptions();
}

void Controller::RestartCapture() {
  for (auto& s : sessions_) s->RestartCapture();
}

void Controller::CheckPower() {
  bool now = platform::OnBattery();
  if (now == on_battery_) return;
  on_battery_ = now;
  if (opts_.battery_fps <= 0 || opts_.battery_fps >= opts_.fps) return;
  Log("{}", now ? std::format("on battery -> {} fps", opts_.battery_fps)
                : std::format("on power -> {} fps", opts_.fps));
  for (auto& s : sessions_) {
    if (s->Streaming()) s->ScheduleRestart(0.2);
  }
}

void Controller::ChooseTablet(const UsbTablet& t) {
  settings_.SetDevice(t.serial, t.name);
  Log("using {} ({}) as the second screen", t.name, t.serial);
}

// MARK: Links

/// Route a connection's messages to the tablet it belongs to. Callbacks arrive
/// on the link's thread.
void Controller::Wire(const std::shared_ptr<Link>& l) {
  std::weak_ptr<Link> weak = l;
  l->on_hello = [this, weak](const Hello& h) {
    platform::RunOnMain([this, weak, h] {
      if (auto l = weak.lock()) OnHello(h, l);
    });
  };
  l->on_disconnect = [this, weak] {
    platform::RunOnMain([this, weak] {
      if (auto l = weak.lock()) Closed(l);
    });
  };
  l->on_keyframe_request = [weak] {
    auto l = weak.lock();
    if (auto s = l ? l->Session() : nullptr) s->RequestKeyframe();
  };
  l->on_ack = [weak](uint32_t frame_id) {
    auto l = weak.lock();
    if (auto s = l ? l->Session() : nullptr) s->Acked(frame_id);
  };
  // Input goes to the display of the tablet it came from.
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
  l->on_pen = [input](uint8_t a, uint8_t b, float x, float y, float pressure) {
    input([=](platform::Pointer& p) { p.Pen(a, b, x, y, pressure); });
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
  l->on_set_display_options = [this, weak](uint8_t resolution, int text) {
    platform::RunOnMain([this, weak, resolution, text] {
      auto l = weak.lock();
      auto s = l ? l->Session() : nullptr;
      if (!s) return;
      int size = std::ranges::find(kTextSizes, text) == std::end(kTextSizes)
                     ? 0
                     : text;
      Quality q = resolution == 1   ? Quality::kRetina
                  : resolution == 2 ? Quality::kStandard
                                    : Quality::kAuto;
      settings_.set_quality(q);  // and for the next new tablet
      SetDisplayOptions(s, q, size);
    });
  };
  l->on_viewing = [weak](bool viewing) {
    platform::RunOnMain([weak, viewing] {
      auto l = weak.lock();
      if (auto s = l ? l->Session() : nullptr) s->SetViewing(viewing);
    });
  };
}

void Controller::OnHello(const Hello& h, const std::shared_ptr<Link>& l) {
  // Over Wi-Fi the tablet proved who it is: that is its ID, whatever its HELLO
  // says.
  std::string tablet_id = l->DeviceId();
  if (tablet_id.empty()) tablet_id = h.id;
  if (tablet_id.empty()) tablet_id = kAnonymousTablet;
  if (l->kind() == Link::Kind::kWifi) paired_.Used(tablet_id, h.name);
  auto it = std::ranges::find_if(sessions_,
                                 [&](auto& s) { return s->Id() == tablet_id; });
  std::shared_ptr<TabletSession> s;
  if (it != sessions_.end()) {
    s = *it;
  } else {
    s = std::make_shared<TabletSession>(tablet_id, *this);
    sessions_.push_back(s);
  }
  l->SetSession(s);
  s->Activate(l);
  // Who this computer is, for tablets that tell computers apart by ID (before
  // PAIR, which it names).
  if ((h.caps & 4U) != 0) {
    Bytes identity = computer_id_;
    identity.insert(identity.end(), name_.begin(), name_.end());
    l->Send(Msg::kIdentity, identity);
  }
  if (l == usb_) RememberTablet(h);
  s->OnHello(h);
  s->SendMode();
  s->SendDisplayOptions();
}

void Controller::Closed(const std::shared_ptr<Link>& l) {
  auto s = l->Session();
  if (!s) return;
  l->SetSession(nullptr);              // a reconnect binds again with its HELLO
  if (s->link()->Connected()) return;  // already moved to another link
  s->SetViewing(true);
  {
    std::unique_lock lock(share_lock_);
    bool shown = s == share_session_.lock();
    lock.unlock();
    if (shown) HideTabletScreen();
  }
  UpdateSpeakers();
  UpdateMicrophone();
  s->ScheduleTeardown();
}

void Controller::Remove(const std::shared_ptr<TabletSession>& s) {
  std::erase(sessions_, s);
  // The next tablet now plays the sound.
  if (settings_.sound() != Sound::kMac) {
    if (auto p = Primary()) p->RestartCapture();
  }
  UpdateSpeakers();
  UpdateMicrophone();
}

std::shared_ptr<TabletSession> Controller::Primary() const {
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

/// The tablet on the cable is the one the user chose ("Use … as a second
/// screen?" or the Device menu; Spanly touches no other), and the tablet asked
/// its own user before saying HELLO: that pairs it. It gets its own Wi-Fi
/// secret, so it can connect wirelessly later, and neither side asks again.
void Controller::RememberTablet(const Hello& h) {
  auto t = usb_ ? usb_->Tablet() : std::nullopt;
  if (!t || t->serial.empty() || t->serial != ChosenSerial()) return;
  if (h.id.empty()) {
    Log("{} didn't say its ID: update Spanly on it to pair it", t->name);
    return;
  }
  bool known = paired_.Find(h.id).has_value();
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
    // For tablets Bonjour doesn't reach (e.g. on the tablet's hotspot)
    beacon_->Start();
    Log("accepting paired devices over Wi-Fi on port {}",
        TcpListener::kWifiPort);
  } else {
    beacon_->Stop();
  }
}

// MARK: Paired devices

void Controller::ForgetDevice(const std::string& id) {
  if (auto d = paired_.Forget(id)) Unpair(*d);
}

void Controller::ForgetAllDevices() {
  for (const auto& d : paired_.ForgetAll()) Unpair(d);
}

/// Its Wi-Fi connections end; if it is the device chosen for the cable, Spanly
/// lets go of it there too, until it is chosen again (which pairs it again).
void Controller::Unpair(const PairedDevice& d) {
  Log("forgot {}", d.name);
  wifi_->CloseDevice(d.id);
  if (!d.usb_serial.empty() && d.usb_serial == ChosenSerial()) {
    settings_.ClearDevice();
    if (usb_) usb_->Disconnect();
  }
}

namespace {

/// The answer, or false if none came in time.
bool Answer(std::future<bool>& f, std::chrono::seconds wait) {
  try {
    return f.wait_for(wait) == std::future_status::ready && f.get();
  } catch (const std::future_error&) {
    return false;  // the question went away unanswered
  }
}

}  // namespace

void Controller::OpenPairing() {
  if (pairable_) return;
  if (!settings_.wifi()) SetWifi(true);
  pairable_ = true;
  beacon_->SetPairable(true);
  Log("open to pairing by code");
  auto close = std::make_shared<std::function<void()>>();
  close_open_message_ = close;
  platform::Confirm(
      "Pair a Device over Wi-Fi",
      std::format("On the Android device, open Spanly and tap “{}” under "
                  "“Pair with a device nearby”. Both screens then show a "
                  "code to compare.\n\nDevices nearby can find this computer "
                  "while this message is open.",
                  name_),
      "Stop Pairing", "", close);
  if (close_open_message_ == close) close_open_message_.reset();
  if (code_question_) return ShowCode();  // a device asked: its code now
  // The user stopped: a device still on its way gets no.
  ClosePairing();
}

void Controller::ClosePairing() {
  if (close_open_message_ && *close_open_message_) (*close_open_message_)();
  if (!pairable_.exchange(false)) return;
  beacon_->SetPairable(false);
  Log("closed to pairing by code");
}

/// The device's code, to compare with the one on its screen.
void Controller::ShowCode() {
  auto q = std::exchange(code_question_, std::nullopt);
  if (!q) return;
  auto close = std::make_shared<std::function<void()>>();
  close_code_ = close;
  bool yes = platform::Confirm(
      std::format("Pair with “{}”?", q->name),
      std::format("Code: {} {}\n\nCheck that “{}” shows the same code, then "
                  "choose Pair here and on the device.",
                  q->code.substr(0, 3), q->code.substr(3), q->name),
      "Pair", "Cancel", close);
  if (close_code_ == close) close_code_.reset();
  q->answer->set_value(yes);
}

/// The device's user said no (or nobody answered): the question goes away.
void Controller::TakeBackCode() {
  if (auto q = std::exchange(code_question_, std::nullopt))
    q->answer->set_value(false);
  if (close_code_ && *close_code_) (*close_code_)();
}

void Controller::PairByCode(net::Socket s, const std::string& peer) {
  // Open only while the user has "Pair a Device" open, and for one at a time.
  if (!pairable_ || pairing_busy_.exchange(true)) return;
  struct Done {
    Controller* c;
    ~Done() {
      c->pairing_busy_ = false;
      // Over unless the "Pair a Device" message is still up (the device left
      // before its code showed: another may try).
      platform::RunOnMain([c = c] {
        if (!c->close_open_message_) c->ClosePairing();
      });
    }
  } done{this};

  pairing::Host side(s, {computer_id_, name_});
  auto agreement = side.Start();
  if (!agreement) {
    Log("pairing with {}: it left before both had a code", peer);
    return;
  }
  std::string id = ToHex(agreement->peer.id);
  std::string name = agreement->peer.name;
  Log("{} ({}) asks to pair", name, peer);
  auto asked = std::make_shared<std::promise<bool>>();
  std::future<bool> user = asked->get_future();
  platform::RunOnMain(
      [this, q = CodeQuestion{name, agreement->code, std::move(asked)}] {
        code_question_ = q;
        if (close_open_message_) {
          // OpenPairing shows the code once its message is gone.
          if (*close_open_message_) (*close_open_message_)();
        } else {
          TakeBackCode();  // the user stopped pairing meanwhile
        }
      });

  // The device's user may answer first: if they said no, the question here
  // goes away.
  net::SetReceiveTimeout(s, 130000);
  std::promise<bool> viewer;
  std::future<bool> viewer_said = viewer.get_future();
  std::thread reader([this, &side, &viewer] {
    bool yes = side.ViewerAnswer();
    if (!yes) platform::RunOnMain([this] { TakeBackCode(); });
    viewer.set_value(yes);
  });
  bool here = Answer(user, 120s);
  if (!here) platform::RunOnMain([this] { TakeBackCode(); });
  bool both = here && Answer(viewer_said, 120s);
  std::optional<Bytes> secret;
  if (both) secret = paired_.Pair(id, name, "", true);
  side.Finish(secret);
  s.Shutdown();  // the reader has its answer, or gives up now
  reader.join();
  if (both) {
    Log("paired with {} by code", name);
  } else {
    Log("{} wasn't paired", name);
  }
}

void Controller::SetDisplayAwake(bool on) {
  if (on == display_on_) return;
  display_on_ = on;
  Log("{}", on ? "display awake -> waking devices"
               : "display asleep -> sleeping devices");
  for (auto& s : sessions_) s->SetDisplayAwake(on);
}

/// "Tablet Only" sound mutes the computer while it streams to a tablet.
void Controller::UpdateSpeakers() {
  bool streaming =
      std::ranges::any_of(sessions_, [](auto& s) { return s->Streaming(); });
  if (settings_.sound() == Sound::kTablet && streaming) {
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

/// The first tablet's microphone as "Spanly Microphone", to match the setting
/// and the connections.
void Controller::UpdateMicrophone() {
  std::shared_ptr<TabletSession> target;
  if (settings_.tablet_microphone() && platform::MicrophoneInstalled()) {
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
