// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_USBMUX_HPP_
#define CORE_LINK_USBMUX_HPP_
// iPads and iPhones on the USB cable (PROTOCOL.md, "USB to an iPad or
// iPhone"), through Apple's USB multiplexer, usbmuxd: built into macOS, the
// Apple Devices app or iTunes on Windows (on 127.0.0.1:27015), the usbmuxd
// package on Linux. It tells which devices are plugged in and opens TCP
// connections to a port on one. While a device is plugged in this tries its
// Spanly port every two seconds; the app listens there while it is open.

#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>

#include "core/link/net.hpp"
#include "core/link/plain_link.hpp"

namespace spanly
{

namespace usbmux
{

/// The port the Spanly app listens on, on the device.
constexpr uint16_t kAppPort = 27186;

/// One usbmuxd message: a little-endian header and an XML property list.
Bytes Packet(const std::string& plist, uint32_t tag);
/// A plist dictionary of strings and integers, as usbmuxd takes them.
std::string Plist(const std::map<std::string, std::string>& strings,
                  const std::map<std::string, int64_t>& integers);
/// The value of `key` in a plist (the first one, at any depth): what follows
/// its `<key>`, as `<string>` or `<integer>`.
std::optional<std::string> String(const std::string& plist,
                                  const std::string& key);
std::optional<int64_t> Integer(const std::string& plist,
                               const std::string& key);
/// A connection to this computer's usbmuxd, or invalid: it isn't running.
net::Socket Open();

}  // namespace usbmux

class UsbMux
{
 public:
  /// `open` connects to usbmuxd (the tests give their own). Called on both of
  /// this class's threads.
  explicit UsbMux(std::function<net::Socket()> open = usbmux::Open);
  ~UsbMux();
  UsbMux(const UsbMux&) = delete;
  UsbMux& operator=(const UsbMux&) = delete;

  /// The Spanly app on a device answered: wire the link up, then Start() it.
  /// On the watcher's thread.
  std::function<void(const std::shared_ptr<PlainLink>&)> on_link;

  void Start();
  /// Leave the device with this serial alone until it is unplugged (its user,
  /// or ours, said no).
  void Leave(const std::string& serial);

 private:
  struct Device
  {
    std::string serial;
    std::weak_ptr<PlainLink> link;
    // Links that ended before the app said HELLO (its user said "Not now",
    // or is still deciding): wait before trying again, longer each time.
    int silent = 0;
    std::chrono::steady_clock::time_point next_try;
  };
  /// Sleeps for `time`, or until this is being destroyed.
  void Wait(std::chrono::milliseconds time) const;
  void Watch();
  static bool Listen(const net::Socket& s);
  void Event(const std::string& plist);
  void TryDevices();
  /// A connection to `port` on device `id`, or invalid: nothing listens there.
  net::Socket Connect(int64_t id, uint16_t port) const;

  const std::function<net::Socket()> open_;
  std::atomic<bool> running_{false};
  std::thread watcher_;
  std::thread connector_;
  std::mutex m_;
  net::Socket listening_;              // to usbmuxd, for its device events
  std::map<int64_t, Device> devices_;  // plugged in, by usbmuxd's ID
  std::set<std::string> left_;         // serials left alone until unplugged
};

}  // namespace spanly

#endif  // CORE_LINK_USBMUX_HPP_
