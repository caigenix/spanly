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
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app/i18n.hpp"
#include "app/settings.hpp"
#include "app/viewer/viewer_session.hpp"
#include "core/discovery/discovery.hpp"
#include "core/discovery/viewer_hosts.hpp"
#include "platform/platform.hpp"

namespace spanly
{

class Viewer
{
 public:
  /// What it works with, made by App; `settings` outlives it.
  struct Parts
  {
    /// This computer's 16-byte ID (the one it is paired by), and its name as
    /// other computers will see it.
    Bytes id;
    std::string name;
    Settings& settings;
    Language text;
    /// Shared with the connecting threads, which may outlive a menu click.
    std::shared_ptr<ViewerHosts> hosts;
    std::unique_ptr<Discovery> discovery;
    ViewerSession::Backend backend;
  };

  explicit Viewer(Parts parts);
  ~Viewer();
  Viewer(const Viewer&) = delete;
  Viewer& operator=(const Viewer&) = delete;

  /// Start listening for computers nearby.
  void Start();
  /// The "Show Another Computer's Screen" submenu.
  std::vector<platform::MenuItem> MenuItems();

 private:
  /// Where to connect, and which host is expected there ("" when the user
  /// typed an address: any paired host may answer).
  struct Target
  {
    std::string host_id;
    HostAddress address;
    bool typed = false;  // remember the address for the host that answers
  };

  void Connect(const Target& t);
  /// Connected and paired: show it (a new session, or the one reconnecting).
  void Connected(const Target& t, const std::shared_ptr<ViewerLink>& link,
                 const std::string& host_id);
  /// Why connecting didn't work.
  enum class Failure : uint8_t
  {
    kUnreachable,
    kNotPaired,
    kOtherComputer
  };
  static const char* Reason(Failure why);  // for the log
  void Failed(const Target& t, Failure why);
  void Lost(const std::string& reason);
  void Retry();
  void StopShowing();
  void Pair(const NearbyHost& host);
  void ConnectByAddress();
  void Forget(const ViewerHost& host);
  void SetFullScreen(bool on);
  std::string DisplayName(const std::string& host_id) const;
  /// A message with one button.
  void Tell(const std::string& title, const std::string& message) const;
  /// Where a paired host can be reached now: its beacon, else the address the
  /// user gave for it.
  std::optional<HostAddress> AddressOf(const ViewerHost& h) const;

  std::vector<platform::MenuItem> SessionItems();

  const Bytes own_id_;
  const std::string own_hex_;
  const std::string own_name_;
  Settings& settings_;
  const Language text_;
  const std::shared_ptr<ViewerHosts> hosts_;
  const std::unique_ptr<Discovery> discovery_;
  const ViewerSession::Backend backend_;
  std::shared_ptr<ViewerSession> session_;
  std::optional<Target> target_;  // the session's, for reconnecting
  Clock::time_point lost_at_;
  bool connecting_ = false;
  std::atomic<bool> pairing_{false};
  bool full_screen_;
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

}  // namespace spanly

#endif  // APP_VIEWER_VIEWER_HPP_
