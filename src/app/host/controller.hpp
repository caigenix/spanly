// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_HOST_CONTROLLER_HPP_
#define APP_HOST_CONTROLLER_HPP_
// Owns the listeners it is given (raw USB, Wi-Fi) and one DeviceSession per
// connected device. Connections are matched to devices by the ID in their HELLO
// (over Wi-Fi, the ID the device proved), so a device moving from USB to Wi-Fi
// keeps its display, and two devices (e.g. one on USB, one on Wi-Fi) get one
// each. Also keeps the paired devices: a device is paired once the user has
// agreed on both sides (chosen in the menu and plugged in, or matching codes),
// and is not asked about again until it is forgotten. Main thread only, except
// where noted.

#include <atomic>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "app/host/input_queue.hpp"
#include "app/host/session.hpp"
#include "app/host/stream.hpp"
#include "app/i18n.hpp"
#include "app/options.hpp"
#include "app/settings.hpp"
#include "core/discovery/beacon.hpp"
#include "core/link/listeners.hpp"
#include "core/link/plain_link.hpp"
#include "core/link/usb.hpp"
#include "core/link/usbmux.hpp"
#include "core/security/paired.hpp"

namespace spanly
{

class Controller : public SessionHost
{
 public:
  /// What the controller and its sessions make while they run: the system's
  /// (App), or a test's.
  struct Backend
  {
    DeviceSession::Backend session;
    /// platform::PcmPlayer::Create
    std::function<std::unique_ptr<platform::PcmPlayer>(
        int channels, const std::string& device_uid)>
        player;
    /// platform::VideoWindow::Create
    std::function<std::unique_ptr<platform::VideoWindow>(
        const std::string& title, platform::VideoWindow::Input input)>
        video_window;
    /// platform::Desktop::SetCpuEncoding
    std::function<void(bool on)> cpu_encoding;
    /// The computer's own sound: off for "Device Only"
    /// (platform::MuteSpeakers), and on again (platform::RestoreSpeakers).
    std::function<void(bool on)> speakers;
  };

  /// What it works with, made by App. What is only referred to outlives it;
  /// the rest is its own, so that the threads of the links end before what
  /// they call.
  struct Parts
  {
    const Options& opts;
    Settings& settings;
    PairedDevices& paired;
    platform::Displays& displays;
    Language text;
    /// This computer as devices know it: its 16-byte ID and its name.
    Bytes id;
    std::string name;
    std::unique_ptr<platform::Pointer> pointer;
    /// Neither with --no-usb.
    std::shared_ptr<UsbLink> usb;
    std::unique_ptr<UsbMux> mux;
    std::unique_ptr<TcpListener> wifi;
    std::unique_ptr<Beacon> beacon;
    Streams streams;
    Backend backend;
  };

  explicit Controller(Parts parts);
  ~Controller() override;
  void Start();

  const std::vector<std::shared_ptr<DeviceSession>>& Sessions() const
  {
    return sessions_;
  }

  // SessionHost
  std::shared_ptr<DeviceSession> Primary() const override;
  platform::Placement Position() const override
  {
    return opts_.position.value_or(settings_.position());
  }
  bool OnBattery() const override { return on_battery_; }
  bool DisplayOn() const override { return display_on_; }
  std::vector<platform::DisplayId> VirtualDisplays() const override;
  std::optional<std::string> AccessoryName(
      const std::shared_ptr<Link>& link) const override;
  void Remove(const std::shared_ptr<DeviceSession>& s) override;
  void UpdateSpeakers() override;
  void UpdateMicrophone() override;

  /// "Automatic" sound: each app's sound where its frontmost window is.
  void RouteAppSound();
  void SetDisplayAwake(bool on);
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
  /// Encoder: the processor (on) or the graphics card when it can.
  void SetCpuEncoding(bool on);
  void RestartCapture();

  // The device's own screen in a window (controller_share.cpp).
  bool Sharing() const { return window_ != nullptr; }
  void ShowDeviceScreen();
  void HideDeviceScreen();
  void OpenUrl(const std::string& url);

 private:
  void Wire(const std::shared_ptr<Link>& link);
  // The devices' input (controller_input.cpp).
  void WireInput(const std::shared_ptr<Link>& link);
  void PlayInput();
  void SendNamed(Link& l, Msg type, ByteView head) const;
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
  void Every(double seconds, std::function<void()> fn);
  void CheckPower();
  void WireShare(const std::shared_ptr<Link>& link);
  // iPads and iPhones on the cable (controller_mux.cpp).
  void StartMux();
  bool TrustCable(const Hello& h, const std::shared_ptr<PlainLink>& l);
  void CloseCable(const std::string& id);

  const Options& opts_;
  Settings& settings_;
  const Language text_;
  const Bytes computer_id_;
  const std::string name_;
  PairedDevices& paired_;
  platform::Displays& displays_;
  std::unique_ptr<platform::Pointer> pointer_;
  InputQueue input_;
  InputQueue::Batch played_;  // main thread: the last batch's memory, empty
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
  const Backend backend_;
  // The capture -> encode pipelines: devices showing the same display alike
  // share one. Outlives the sessions in them.
  Streams streams_;
  std::vector<std::shared_ptr<DeviceSession>> sessions_;

  // Pairing by code. A device's code waits in code_question_ while the "Pair a
  // Device" message is being closed.
  struct CodeQuestion
  {
    std::string name;
    std::string code;
    std::shared_ptr<std::promise<bool>> answer;
  };
  std::atomic<bool> pairable_{false};
  std::atomic<bool> pairing_busy_{false};
  std::optional<CodeQuestion> code_question_;
  std::shared_ptr<std::function<void()>> close_open_message_;
  std::shared_ptr<std::function<void()>> close_code_;

  // What Every runs, for as long as this lives.
  std::vector<std::shared_ptr<std::function<void()>>> timers_;
  bool on_battery_ = false;
  bool display_on_ = true;
};

}  // namespace spanly

#endif  // APP_HOST_CONTROLLER_HPP_
