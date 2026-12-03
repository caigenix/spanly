// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_BEACON_HPP_
#define SRC_CORE_BEACON_HPP_
// Announces this computer with a small UDP message every second on each network
// it is on, so a tablet finds it where Bonjour doesn't reach, notably when the
// computer has joined the tablet's own hotspot. Two packets: "SPB1" + the name
// the tablet knows from pairing (what older tablet apps look for), and "SPB2" +
// this computer's 16-byte ID + the name, which tells computers with the same
// name apart. Each goes as an IPv4 broadcast per network and an IPv6 all-nodes
// multicast (ff02::1) per interface.

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "core/protocol.hpp"

namespace spanly {

class Beacon {
 public:
  Beacon(const std::string& name, ByteView id, uint16_t port)
      : packets_(Packets(name, id)), port_(port) {}
  ~Beacon() { Stop(); }
  void Start();
  void Stop();

  /// The packets sent each second (the second only with a 16-byte ID).
  static std::vector<Bytes> Packets(const std::string& name, ByteView id);

 private:
  std::vector<Bytes> packets_;
  uint16_t port_;
  std::atomic<bool> running_{false};
  std::thread thread_;
};

}  // namespace spanly

#endif  // SRC_CORE_BEACON_HPP_
