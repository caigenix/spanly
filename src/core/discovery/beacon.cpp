// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/discovery/beacon.hpp"

#include <chrono>
#include <string>
#include <string_view>
#include <vector>

#include "core/link/net.hpp"

namespace spanly
{

namespace
{

/// "SPB1", "SPB2" or "SPB3", then the ID if it says one, then the name.
Bytes Packet(std::string_view magic, ByteView id, std::string_view name)
{
  constexpr size_t kMaxName = 200;
  name = name.substr(0, kMaxName);
  Bytes packet(magic.begin(), magic.end());
  packet.insert(packet.end(), id.begin(), id.end());
  packet.insert(packet.end(), name.begin(), name.end());
  return packet;
}

}  // namespace

std::vector<Bytes> Beacon::Packets(const std::string& name, ByteView id)
{
  std::vector<Bytes> out{Packet("SPB1", {}, name)};
  if (id.size() == kIdSize)
  {
    out.push_back(Packet(kBeaconMagic, id, name));
  }
  return out;
}

Bytes Beacon::PairingPacket(const std::string& name, ByteView id)
{
  return Packet(kPairingBeaconMagic, id, name);
}

void Beacon::Start()
{
  if (running_.exchange(true))
  {
    return;
  }
  thread_ = std::thread([this] {
    // Once a second, looking in between whether to stop.
    constexpr int kSteps = 10;
    constexpr std::chrono::milliseconds kStep{100};
    net::Socket v4 = net::Udp(false);
    net::Socket v6 = net::Udp(true);
    auto send = [&](const net::Interface& i, ByteView packet) {
      if (!i.ipv6 && i.has_broadcast && v4.Valid())
      {
        net::SendBroadcast(v4, i.broadcast, port_, packet);
      }
      if (i.ipv6 && v6.Valid())
      {
        net::SendAllNodes(v6, i.index, port_, packet);
      }
    };
    while (running_)
    {
      // Pairing by code needs an ID and a name.
      bool pairing = pairable_ && pairing_packet_.size() > kBeaconHead;
      for (const auto& i : net::Interfaces())
      {
        for (const Bytes& packet : packets_)
        {
          send(i, packet);
        }
        if (pairing)
        {
          send(i, pairing_packet_);
        }
      }
      for (int i = 0; i < kSteps && running_; ++i)
      {
        std::this_thread::sleep_for(kStep);
      }
    }
  });
}

void Beacon::Stop()
{
  if (!running_.exchange(false))
  {
    return;
  }
  if (thread_.joinable())
  {
    thread_.join();
  }
}

}  // namespace spanly
