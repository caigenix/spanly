// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_LISTENERS_HPP_
#define SRC_CORE_LISTENERS_HPP_
// Where tablets connect over Wi-Fi: port 27184, paired tablets, several at
// once, encrypted. Each connection is handed out as its own TcpLink; one that
// asks to pair by code ("SPP1") goes to on_pairing instead.

#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "core/tcp_link.hpp"

namespace spanly {

class TcpListener {
 public:
  static constexpr uint16_t kWifiPort = 27184;

  /// `secret` gives each paired device's secret by its ID; `host_id` is this
  /// computer's ID, which the handshake tells each device.
  TcpListener(uint16_t port, TcpLink::SecretLookup secret, Bytes host_id);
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
  void Route(net::Socket s, const std::string& peer);

  const uint16_t port_;
  const TcpLink::SecretLookup secret_;
  const Bytes host_id_;
  std::mutex m_;
  net::Socket socket_;
  std::thread thread_;
  std::atomic<bool> running_{false};
  std::vector<std::weak_ptr<TcpLink>> links_;
};

}  // namespace spanly

#endif  // SRC_CORE_LISTENERS_HPP_
