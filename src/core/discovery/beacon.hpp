// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_DISCOVERY_BEACON_HPP_
#define CORE_DISCOVERY_BEACON_HPP_
// Announces this computer with a small UDP message every second on each network
// it is on, so a device finds it where Bonjour doesn't reach, notably when the
// computer has joined the device's own hotspot. Two packets: "SPB1" + the name
// the device knows from pairing (what older device apps look for), and "SPB2" +
// this computer's 16-byte ID + the name, which tells computers with the same
// name apart. While the user has pairing open, also "SPB3" + ID + name: devices
// nearby list this computer to pair with by code. Each goes as an IPv4
// broadcast per network and an IPv6 all-nodes multicast (ff02::1) per
// interface.

#include <atomic>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly
{

/// What starts the beacons that carry an ID: every second, and while open to
/// pairing.
constexpr std::string_view kBeaconMagic = "SPB2";
constexpr std::string_view kPairingBeaconMagic = "SPB3";
/// Either one before the computer's name.
constexpr size_t kBeaconHead = kBeaconMagic.size() + kIdSize;

class Beacon
{
 public:
  Beacon(const std::string& name, ByteView id, uint16_t port)
      : packets_(Packets(name, id)),
        pairing_packet_(PairingPacket(name, id)),
        port_(port)
  {}
  Beacon(const Beacon&) = delete;
  Beacon& operator=(const Beacon&) = delete;
  ~Beacon() { Stop(); }
  void Start();
  void Stop();
  /// Also say that this computer is open to pairing by code (any thread).
  void SetPairable(bool on) { pairable_ = on; }

  /// The packets sent each second (the second only with a 16-byte ID).
  static std::vector<Bytes> Packets(const std::string& name, ByteView id);
  /// "SPB3" + ID + name.
  static Bytes PairingPacket(const std::string& name, ByteView id);

 private:
  std::vector<Bytes> packets_;
  Bytes pairing_packet_;
  uint16_t port_;
  std::atomic<bool> pairable_{false};
  std::atomic<bool> running_{false};
  std::thread thread_;
};

}  // namespace spanly

#endif  // CORE_DISCOVERY_BEACON_HPP_
