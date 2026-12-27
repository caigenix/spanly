// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_DISCOVERY_DISCOVERY_HPP_
#define CORE_DISCOVERY_DISCOVERY_HPP_
// The computers nearby, for a computer that shows another one's screen: it
// listens for their beacons (PROTOCOL.md, "Wi-Fi"): "SPB2" + ID + name every
// second from a computer that allows Wi-Fi, and "SPB3" + ID + name while one
// is open to pairing by code. Every Spanly host sends them, so Bonjour isn't
// needed. Beacons come as IPv4 broadcasts and IPv6 all-nodes multicasts: both
// are heard, and IPv4 is preferred to connect to.

#include <atomic>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "core/link/net.hpp"
#include "core/protocol/flow.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly
{

/// One beacon: who sent it, and whether it is open to pairing (SPB3).
struct Heard
{
  std::string id;  // hex of its 16-byte ID
  std::string name;
  bool pairable = false;
};

/// A beacon's content; none for anything else (SPB1 names no ID: older hosts
/// only, which a computer can't pair with by code anyway).
std::optional<Heard> ParseBeacon(ByteView packet);

/// The numeric address a datagram came from ("192.168.1.4", "fe80::1%en0"),
/// as ConnectTcp takes it.
std::string AddressText(const net::Address& a);

struct NearbyHost
{
  std::string id;
  std::string name;
  std::string address;    // where its beacon came from, to connect to
  bool pairable = false;  // open to pairing by code now
};

class Discovery
{
 public:
  /// `own_id`: this computer's ID (hex), whose own beacon is left out.
  Discovery(std::string own_id, uint16_t port);
  ~Discovery();
  Discovery(const Discovery&) = delete;
  Discovery& operator=(const Discovery&) = delete;

  void Start();
  void Stop();
  /// Hosts heard in the last 5 s (open to pairing: in the last 3 s), by name.
  std::vector<NearbyHost> Nearby() const;
  /// A beacon as it arrives (also for the tests).
  void Hear(ByteView packet, const std::string& address, bool ipv6);

 private:
  struct Seen
  {
    std::string name;
    // the last address of each kind
    std::string v4;
    std::string v6;
    Clock::time_point v4_at;
    Clock::time_point v6_at;
    Clock::time_point pairable_at;
  };
  void Loop();

  const std::string own_id_;
  const uint16_t port_;
  mutable std::mutex m_;
  std::map<std::string, Seen> seen_;  // by ID, at most 64; guarded by m_
  size_t logged_ = 0;                 // hosts logged so far; guarded by m_
  std::atomic<bool> running_{false};
  std::thread thread_;
};

}  // namespace spanly

#endif  // CORE_DISCOVERY_DISCOVERY_HPP_
