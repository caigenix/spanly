// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_HOST_CONTROLLER_HPP_
#define APP_HOST_CONTROLLER_HPP_
// Owns the listeners (raw USB, Wi-Fi) and one DeviceSession per connected
// device. Connections are matched to devices by the ID in their HELLO (over
// Wi-Fi, the ID the device proved), so a device moving from USB to Wi-Fi keeps
// its display, and two devices (e.g. one on USB, one on Wi-Fi) get one each.
// Also keeps the paired devices: a device is paired once the user has agreed
// on both sides (chosen in the menu and plugged in, or matching codes), and is
// not asked about again until it is forgotten. Main thread only, except where
// noted.

#include <atomic>
#include <future>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "app/host/session.hpp"
#include "app/host/stream.hpp"
#include "app/options.hpp"
#include "app/settings.hpp"
#include "core/discovery/beacon.hpp"
#include "core/link/listeners.hpp"
#include "core/link/plain_link.hpp"
#include "core/link/usb.hpp"
#include "core/link/usbmux.hpp"
#include "core/security/paired.hpp"

namespace spanly {

class Controller {
 public:
  /// Devices whose app sends no ID (older versions) share this one.
  static constexpr const char* kAnonymousDevice = "anonymous";

  explicit Controller(Options opts);
  ~Controller();
  void Start();

  const Options& Opts() const { return opts_; }
  Settings& settings() { return settings_; }
  const Settings& settings() const { return settings_; }
  const std::vector<std::shared_ptr<DeviceSession>>& Sessions() const {
    return sessions_;
  }
  /// The capture -> encode pipelines: devices showing the same display alike
  /// share one.
  Streams& streams() { return streams_; }

  /// The device sound, microphone and "Show {}’s Screen" go to: the first one
  /// connected.
  std::shared_ptr<DeviceSession> Primary() const;
  std::string Position() const {
    return opts_.position.value_or(settings_.position());
  }
  bool OnBattery() const { return on_battery_; }
  bool DisplayOn() const { return display_on_; }
  std::vector<platform::DisplayId> VirtualDisplays() const;

  void Remove(const std::shared_ptr<DeviceSession>& s);
  void UpdateSpeakers();
  /// "Automatic" sound: each app's sound where its frontmost window is.
  void RouteAppSound();
  void UpdateMicrophone();
  void SetDisplayAwake(bool on);

  std::shared_ptr<UsbLink> Usb() const { return usb_; }
  void SetWifi(bool enabled);

  // Paired devices.
  std::vector<PairedDevice> PairedList() const { return paired_.List(); }
  /// Its connections end, and it must pair again (or be chosen again for the
  /// cable) before it is used.
  void ForgetDevice(const std::string& id);
  void ForgetAllDevices();
  /// "Pair a Device over Wi-Fi…": devices nearby can find this computer and
  /// pair with it by code while the message this shows is open.
  void OpenPairing();
  bool PairingOpen() const { return pairable_; }

  void ChooseDevice(const UsbDevice& t);
  /// The USB serial of the device chosen in the menu ("" until one is chosen).
  std::string ChosenSerial() const;
  /// This computer's name as devices know it: in PAIR, as the USB accessory's
  /// description, and in the beacon.
  static std::string PairingName();
  std::vector<UsbDevice> UsbDevices() const;
  /// Each streaming device's name and a short description of its stream.
  std::vector<std::pair<std::string, std::string>> StreamStatus() const;
  /// Re-apply menu settings to running streams.
  void ApplySettings(bool recreate_display);
  /// Extend or mirror for one device (from the menu or the device itself).
  void SetMode(const std::shared_ptr<DeviceSession>& s, Mode m);
  /// One device's resolution, text size (percent, 0 = the system's) and frame
  /// rate (0 = Automatic), from the menu or the device itself.
  void SetDisplayOptions(const std::shared_ptr<DeviceSession>& s, Quality q,
                         int text_size, int fps);
  /// Touch Input: Windows Touch (on) or mouse gestures.
  void SetNativeTouch(bool on);
  void RestartCapture();

  // The device's own screen in a window (controller_share.cpp).
  bool Sharing() const { return window_ != nullptr; }
  void ShowDeviceScreen();
  void HideDeviceScreen();
  void OpenUrl(const std::string& url);

 private:
  void Wire(const std::shared_ptr<Link>& l);
  void OnHello(const Hello& h, const std::shared_ptr<Link>& l);
  void Closed(const std::shared_ptr<Link>& l);
  void RememberDevice(const Hello& h);
  void Unpair(const PairedDevice& d);
  /// A device asking to pair by code (on the listener's thread, for as long as
  /// it takes).
  void PairByCode(net::Socket s, const std::string& peer);
  void ShowCode();
  void TakeBackCode();
  void ClosePairing();
  static void Every(double seconds, std::function<void()> fn);
  void CheckPower();
  void WireShare(const std::shared_ptr<Link>& l);
  // iPads and iPhones on the cable (controller_mux.cpp).
  void StartMux();
  bool TrustCable(const Hello& h, const std::shared_ptr<PlainLink>& l);
  void CloseCable(const std::string& id);

  Options opts_;
  Settings settings_;
  const Bytes computer_id_;
  const std::string name_;  // PairingName(), for other threads
  PairedDevices paired_;
  std::unique_ptr<platform::Pointer> pointer_;
  std::shared_ptr<UsbLink> usb_;
  std::unique_ptr<UsbMux> mux_;
  std::set<std::string> asking_;  // cable devices being asked about
  std::unique_ptr<TcpListener> wifi_;
  std::unique_ptr<Beacon> beacon_;
  std::shared_ptr<platform::PcmPlayer> mic_player_;  // read on link threads
  std::weak_ptr<DeviceSession> mic_session_;
  std::mutex mic_lock_;
  std::unique_ptr<platform::VideoWindow> window_;
  std::weak_ptr<DeviceSession> share_session_;
  // The device's own sound, while shown.
  std::shared_ptr<platform::PcmPlayer> share_sound_;
  // Guards share_session_ and share_sound_ for link threads.
  std::mutex share_lock_;
  // The system's captures and encoders; outlives the sessions in them.
  Streams streams_{{.capture = [] { return platform::Capture::Create(); },
                    .encoder = platform::Encoder::Create,
                    .on_main = platform::RunOnMain}};
  std::vector<std::shared_ptr<DeviceSession>> sessions_;

  // Pairing by code. A device's code waits in code_question_ while the "Pair a
  // Device" message is being closed.
  struct CodeQuestion {
    std::string name, code;
    std::shared_ptr<std::promise<bool>> answer;
  };
  std::atomic<bool> pairable_{false};
  std::atomic<bool> pairing_busy_{false};
  std::optional<CodeQuestion> code_question_;
  std::shared_ptr<std::function<void()>> close_open_message_;
  std::shared_ptr<std::function<void()>> close_code_;

  bool on_battery_ = false;
  bool display_on_ = true;
};

}  // namespace spanly

#endif  // APP_HOST_CONTROLLER_HPP_
