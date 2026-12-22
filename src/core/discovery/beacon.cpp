// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/discovery/beacon.hpp"

#include <algorithm>
#include <chrono>
#include <string>
#include <utility>
#include <vector>

#include "core/link/net.hpp"

namespace spanly {

std::vector<Bytes> Beacon::Packets(const std::string& name, ByteView id) {
  auto cut = name.substr(0, 200);
  Bytes v1{'S', 'P', 'B', '1'};
  v1.insert(v1.end(), cut.begin(), cut.end());
  std::vector<Bytes> out{v1};
  if (id.size() == 16) {
    Bytes v2{'S', 'P', 'B', '2'};
    v2.insert(v2.end(), id.begin(), id.end());
    v2.insert(v2.end(), cut.begin(), cut.end());
    out.push_back(std::move(v2));
  }
  return out;
}

Bytes Beacon::PairingPacket(const std::string& name, ByteView id) {
  auto cut = name.substr(0, 200);
  Bytes v3{'S', 'P', 'B', '3'};
  v3.insert(v3.end(), id.begin(), id.end());
  v3.insert(v3.end(), cut.begin(), cut.end());
  return v3;
}

void Beacon::Start() {
  if (running_.exchange(true)) return;
  thread_ = std::thread([this] {
    net::Socket v4 = net::Udp(false), v6 = net::Udp(true);
    while (running_) {
      std::vector<Bytes> packets = packets_;
      if (pairable_ && pairing_packet_.size() > 4 + 16)
        packets.push_back(pairing_packet_);
      for (const auto& i : net::Interfaces()) {
        for (const Bytes& payload : packets) {
          if (!i.ipv6 && i.has_broadcast && v4.Valid())
            net::SendBroadcast(v4, i.broadcast, port_, payload);
          if (i.ipv6 && v6.Valid())
            net::SendAllNodes(v6, i.index, port_, payload);
        }
      }
      for (int i = 0; i < 10 && running_; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  });
}

void Beacon::Stop() {
  if (!running_.exchange(false)) return;
  if (thread_.joinable()) thread_.join();
}

}  // namespace spanly
