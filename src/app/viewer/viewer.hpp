// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_VIEWER_VIEWER_HPP_
#define APP_VIEWER_VIEWER_HPP_
// This computer as the viewer of another one (PROTOCOL.md, "A computer as the
// viewer"): the menu's "Show Another Computer's Screen". It hears the
// computers nearby (their beacons), pairs with one by code (both show a code,
// the users compare and agree on both), and shows a paired one's screen in a
// window, extended or mirrored, controlled with this computer's mouse and
// keyboard. A host can also be reached at an address the user enters (through
// a VPN, or a forwarded port); the host's answer says which pairing it is.
// One at a time. Main thread, except the connecting and pairing threads.

#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app/viewer/viewer_session.hpp"
#include "core/discovery/discovery.hpp"
#include "core/discovery/viewer_hosts.hpp"
#include "platform/platform.hpp"

namespace spanly {

class Viewer {
 public:
  /// `own_id`: this computer's 16-byte ID (the one it is paired by); its name
  /// as other computers will see it.
  Viewer(Bytes own_id, std::string own_name);
  ~Viewer();
  Viewer(const Viewer&) = delete;
  Viewer& operator=(const Viewer&) = delete;

  /// Start listening for computers nearby.
  void Start();
  /// The "Show Another Computer's Screen" submenu.
  std::vector<platform::MenuItem> MenuItems();

  /// The one running, for the menu (null before main() makes it).
  static Viewer* Running();

 private:
  /// Where to connect, and which host is expected there ("" when the user
  /// typed an address: any paired host may answer).
  struct Target {
    std::string host_id;
    HostAddress address;
    bool typed = false;  // remember the address for the host that answers
  };

  void Connect(const Target& t);
  /// Connected and paired: show it (a new session, or the one reconnecting).
  void Connected(const Target& t, const std::shared_ptr<ViewerLink>& link,
                 const std::string& host_id);
  void Failed(const Target& t, const std::string& why);
  void Lost(const std::string& reason);
  void Retry();
  void StopShowing();
  void Pair(const NearbyHost& host);
  void ConnectByAddress();
  void Forget(const ViewerHost& host);
  void SetFullScreen(bool on);
  std::string DisplayName(const std::string& host_id) const;
  /// Where a paired host can be reached now: its beacon, else the address the
  /// user gave for it.
  std::optional<HostAddress> AddressOf(const ViewerHost& h) const;

  std::vector<platform::MenuItem> SessionItems();

  const Bytes own_id_;
  const std::string own_hex_, own_name_;
  // Shared with the connecting threads, which may outlive a menu click.
  std::shared_ptr<ViewerHosts> hosts_;
  std::unique_ptr<Discovery> discovery_;
  std::shared_ptr<ViewerSession> session_;
  std::optional<Target> target_;  // the session's, for reconnecting
  Clock::time_point lost_at_;
  bool connecting_ = false;
  std::atomic<bool> pairing_{false};
  bool full_screen_ = true;
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

/// The submenu, or nothing before the viewer runs (menu.cpp).
std::vector<platform::MenuItem> ViewerMenu();

}  // namespace spanly

#endif  // APP_VIEWER_VIEWER_HPP_
