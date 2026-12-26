// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_LISTENERS_HPP_
#define CORE_LINK_LISTENERS_HPP_
// Where devices connect over Wi-Fi: port 27184, paired devices, several at
// once, encrypted. Each connection is handed out as its own TcpLink; one that
// asks to pair by code ("SPP1") goes to on_pairing instead.

#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "core/link/tcp_link.hpp"

namespace spanly {

class TcpListener {
 public:
  static constexpr uint16_t kWifiPort = 27184;
  /// Connections at once whose device hasn't yet shown it is paired; more are
  /// closed. Devices already connected don't count.
  static constexpr int kMaxUnproven = 64;

  /// `secret` gives each paired device's secret by its ID; `host_id` is this
  /// computer's ID, which the handshake tells each device; `udp` takes the
  /// links' video and sound (TcpLink).
  TcpListener(uint16_t port, TcpLink::SecretLookup secret, Bytes host_id,
              UdpEndpoint& udp);
  TcpListener(const TcpListener&) = delete;
  TcpListener& operator=(const TcpListener&) = delete;
  ~TcpListener();

  /// A new encrypted connection, before its handshake: wire up its callbacks
  /// here. Any thread.
  std::function<void(const std::shared_ptr<TcpLink>&)> on_connection;
  /// A device asking to pair by code ("SPP1" already read): the socket and its
  /// address. Runs on a thread of its own, which it may keep as long as it
  /// needs.
  std::function<void(net::Socket, const std::string& peer)> on_pairing;

  /// Start or stop listening; stopping closes every connection. False if the
  /// port is taken.
  bool SetEnabled(bool enabled);
  /// Close the connections of the device `id` (it is no longer paired).
  void CloseDevice(const std::string& id);

 private:
  void AcceptLoop();
  void Route(net::Socket s, const std::string& peer,
             std::shared_ptr<void> place);

  const uint16_t port_;
  const TcpLink::SecretLookup secret_;
  const Bytes host_id_;
  UdpEndpoint& udp_;
  std::mutex m_;
  net::Socket socket_;
  std::thread thread_;
  std::atomic<bool> running_{false};
  std::vector<std::weak_ptr<TcpLink>> links_;
  // Shared: a connection may end after the listener.
  std::shared_ptr<std::atomic<int>> unproven_ =
      std::make_shared<std::atomic<int>>(0);
  // Likewise, for the connections to say it with.
  const std::shared_ptr<UnpairedLog> unpaired_ =
      std::make_shared<UnpairedLog>();
};

}  // namespace spanly

#endif  // CORE_LINK_LISTENERS_HPP_
