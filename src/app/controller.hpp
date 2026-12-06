// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_APP_CONTROLLER_HPP_
#define SRC_APP_CONTROLLER_HPP_
// Owns the listeners (raw USB, Wi-Fi) and one TabletSession per connected
// tablet. Connections are matched to tablets by the ID in their HELLO, so a
// tablet moving from USB to Wi-Fi keeps its display, and two tablets (e.g. one
// on USB, one on Wi-Fi) get one each. Main thread only, except where noted.

#include <memory>
#include <string>
#include <vector>

#include "app/options.hpp"
#include "app/session.hpp"
#include "app/settings.hpp"
#include "core/beacon.hpp"
#include "core/listeners.hpp"
#include "core/usb.hpp"

namespace spanly {

class Controller {
 public:
  /// Tablets whose app sends no ID (older versions) share this one.
  static constexpr const char* kAnonymousTablet = "anonymous";

  explicit Controller(Options opts);
  ~Controller();
  void Start();

  const Options& Opts() const { return opts_; }
  Settings& settings() { return settings_; }
  const Settings& settings() const { return settings_; }
  platform::Pointer& pointer() { return *pointer_; }
  const std::vector<std::shared_ptr<TabletSession>>& Sessions() const {
    return sessions_;
  }

  /// The tablet sound, microphone and "Show Tablet Screen" go to: the first one
  /// connected.
  std::shared_ptr<TabletSession> Primary() const;
  std::string Position() const {
    return opts_.position.value_or(settings_.position());
  }
  bool OnBattery() const { return on_battery_; }
  bool DisplayOn() const { return display_on_; }
  std::vector<platform::DisplayId> VirtualDisplays() const;

  void Remove(const std::shared_ptr<TabletSession>& s);
  void UpdateSpeakers();
  /// "Automatic" sound: each app's sound where its frontmost window is.
  void RouteAppSound();
  void UpdateMicrophone();
  void SetDisplayAwake(bool on);

  std::shared_ptr<UsbLink> Usb() const { return usb_; }
  void SetWifi(bool enabled);
  void ForgetPairedTablets();
  void ChooseTablet(const UsbTablet& t);
  /// The USB serial of the tablet chosen in the menu ("" until one is chosen).
  std::string ChosenSerial() const;
  /// This computer's name as tablets know it: in PAIR, as the USB accessory's
  /// description, and in the beacon.
  static std::string PairingName();
  std::vector<UsbTablet> Tablets() const;
  /// Each streaming tablet's name and a short description of its stream.
  std::vector<std::pair<std::string, std::string>> StreamStatus() const;
  /// Re-apply menu settings to running streams.
  void ApplySettings(bool recreate_display);
  /// Extend or mirror for one tablet (from the menu or the tablet itself).
  void SetMode(const std::shared_ptr<TabletSession>& s, Mode m);
  void RestartCapture();

  // The tablet's own screen in a window (controller_share.cpp).
  bool Sharing() const { return window_ != nullptr; }
  void ShowTabletScreen();
  void HideTabletScreen();
  void OpenUrl(const std::string& url);

 private:
  void Wire(const std::shared_ptr<Link>& l);
  void OnHello(const Hello& h, const std::shared_ptr<Link>& l);
  void Closed(const std::shared_ptr<Link>& l);
  void RememberTablet();
  void Every(double seconds, std::function<void()> fn);
  void CheckPower();
  void WireShare(const std::shared_ptr<Link>& l);

  Options opts_;
  Settings settings_;
  std::unique_ptr<platform::Pointer> pointer_;
  std::shared_ptr<UsbLink> usb_;
  std::unique_ptr<TcpListener> wifi_;
  std::unique_ptr<Beacon> beacon_;
  std::shared_ptr<platform::PcmPlayer> mic_player_;  // read on link threads
  std::weak_ptr<TabletSession> mic_session_;
  std::mutex mic_lock_;
  std::unique_ptr<platform::VideoWindow> window_;
  std::weak_ptr<TabletSession> share_session_;
  // The tablet's own sound, while shown.
  std::shared_ptr<platform::PcmPlayer> share_sound_;
  // Guards share_session_ and share_sound_ for link threads.
  std::mutex share_lock_;
  std::vector<std::shared_ptr<TabletSession>> sessions_;
  bool on_battery_ = false;
  bool display_on_ = true;
};

}  // namespace spanly

#endif  // SRC_APP_CONTROLLER_HPP_
