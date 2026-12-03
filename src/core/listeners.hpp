// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_LISTENERS_HPP_
#define SRC_CORE_LISTENERS_HPP_
// Where tablets connect over Wi-Fi: port 27184, paired tablets, several at
// once, encrypted. Each connection is handed out as its own TcpLink.

#include <functional>
#include <memory>
#include <thread>
#include <vector>

#include "core/tcp_link.hpp"

namespace spanly {

class TcpListener {
 public:
  static constexpr uint16_t kWifiPort = 27184;

  /// `secret` gives the pairing secret for each new connection.
  TcpListener(uint16_t port, std::function<Bytes()> secret);
  ~TcpListener();

  /// A new connection, before anything is received on it: wire up its callbacks
  /// here.
  std::function<void(const std::shared_ptr<TcpLink>&)> on_connection;

  /// Start or stop listening; stopping closes every connection. False if the
  /// port is taken.
  bool SetEnabled(bool enabled);

 private:
  void AcceptLoop();

  const uint16_t port_;
  const std::function<Bytes()> secret_;
  std::mutex m_;
  net::Socket socket_;
  std::thread thread_;
  std::atomic<bool> running_{false};
  std::vector<std::weak_ptr<TcpLink>> links_;
};

}  // namespace spanly

#endif  // SRC_CORE_LISTENERS_HPP_
