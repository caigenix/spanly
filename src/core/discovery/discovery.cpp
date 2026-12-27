// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/discovery/discovery.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/discovery/beacon.hpp"
#include "core/log.hpp"

namespace spanly
{

std::optional<Heard> ParseBeacon(ByteView packet)
{
  if (packet.size() <= kBeaconHead)
  {
    return std::nullopt;
  }
  std::string_view magic(reinterpret_cast<const char*>(packet.data()),
                         kBeaconMagic.size());
  if (magic != kBeaconMagic && magic != kPairingBeaconMagic)
  {
    return std::nullopt;
  }
  Heard h;
  h.id = ToHex(packet.subspan(kBeaconMagic.size(), kIdSize));
  h.name.assign(reinterpret_cast<const char*>(packet.data() + kBeaconHead),
                packet.size() - kBeaconHead);
  // It goes in the log and the menu, on one line.
  std::ranges::replace_if(
      h.name,
      [](char c) { return static_cast<uint8_t>(c) < ' ' || c == '\x7F'; }, ' ');
  h.pairable = magic == kPairingBeaconMagic;
  return h;
}

std::string AddressText(const net::Address& a)
{
  std::array<char, NI_MAXHOST> host{};
  if (getnameinfo(reinterpret_cast<const sockaddr*>(a.raw.data()),
                  static_cast<socklen_t>(a.length), host.data(), NI_MAXHOST,
                  nullptr, 0, NI_NUMERICHOST) != 0)
  {
    return {};
  }
  return host.data();
}

namespace
{

/// Hosts remembered at once, and hosts logged in all.
constexpr size_t kMaxHeard = 64;
/// How long a host counts as nearby, and as open to pairing, without another
/// beacon (it sends one a second).
constexpr std::chrono::seconds kNearbyFor{5};
constexpr std::chrono::seconds kPairableFor{3};

/// A UDP socket on `port` for one address family, shared with any other
/// listener there (several apps may want the beacons).
net::Socket Listen(bool ipv6, uint16_t port)
{
  net::Init();
  net::Socket s =
      net::OpenSocket(ipv6 ? AF_INET6 : AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (!s.Valid())
  {
    return {};
  }
  int one = 1;
  setsockopt(s.handle(), SOL_SOCKET, SO_REUSEADDR,
             reinterpret_cast<const char*>(&one), sizeof one);
#ifdef SO_REUSEPORT
  setsockopt(s.handle(), SOL_SOCKET, SO_REUSEPORT,
             reinterpret_cast<const char*>(&one), sizeof one);
#endif
  if (ipv6)
  {
    setsockopt(s.handle(), IPPROTO_IPV6, IPV6_V6ONLY,
               reinterpret_cast<const char*>(&one), sizeof one);
    sockaddr_in6 a{};
    a.sin6_family = AF_INET6;
    a.sin6_port = htons(port);
    a.sin6_addr = in6addr_any;
    if (::bind(s.handle(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0)
    {
      return {};
    }
  }
  else
  {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(s.handle(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0)
    {
      return {};
    }
  }
  return s;
}

}  // namespace

Discovery::Discovery(std::string own_id, uint16_t port)
    : own_id_(std::move(own_id)), port_(port)
{}

Discovery::~Discovery()
{
  try
  {
    Stop();
    // Nothing more to do while going away.
  }
  // NOLINTNEXTLINE(bugprone-empty-catch)
  catch (...)
  {}
}

void Discovery::Start()
{
  if (running_.exchange(true))
  {
    return;
  }
  thread_ = std::thread([this] { Loop(); });
}

void Discovery::Stop()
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

void Discovery::Loop()
{
  net::Socket v4 = Listen(false, port_);
  net::Socket v6 = Listen(true, port_);
  if (!v4.Valid() && !v6.Valid())
  {
    Log("viewer: can't listen for computers nearby on UDP port {}", port_);
    running_ = false;
    return;
  }
  constexpr size_t kMaxBeacon = 512;
  constexpr int kWaitMs = 100;
  std::array<uint8_t, kMaxBeacon> buf{};
  while (running_)
  {
    for (auto* s : {&v4, &v6})
    {
      if (!s->Valid())
      {
        continue;
      }
      net::Address from;
      int64_t n = net::ReceiveFrom(*s, buf.data(), buf.size(), from, kWaitMs);
      if (n > 0)
      {
        Hear(ByteView(buf.data(), static_cast<size_t>(n)), AddressText(from),
             s == &v6);
      }
    }
  }
}

void Discovery::Hear(ByteView packet, const std::string& address, bool ipv6)
{
  auto h = ParseBeacon(packet);
  if (!h || h->id == own_id_ || address.empty())
  {
    return;
  }
  std::scoped_lock l(m_);
  auto now = Clock::now();
  if (!seen_.contains(h->id) && seen_.size() >= kMaxHeard)
  {
    // Full: the hosts Nearby() no longer lists make room, or this one waits.
    std::erase_if(seen_, [now](const auto& entry) {
      return now - std::max(entry.second.v4_at, entry.second.v6_at) >=
             kNearbyFor;
    });
    if (seen_.size() >= kMaxHeard)
    {
      return;
    }
  }
  Seen& s = seen_[h->id];
  if (s.name.empty() && logged_ < kMaxHeard)
  {
    ++logged_;
    Log("viewer: heard {} at {}", h->name, address);
  }
  s.name = h->name;
  (ipv6 ? s.v6 : s.v4) = address;
  (ipv6 ? s.v6_at : s.v4_at) = now;
  if (h->pairable)
  {
    s.pairable_at = now;
  }
}

std::vector<NearbyHost> Discovery::Nearby() const
{
  std::vector<NearbyHost> out;
  auto now = Clock::now();
  std::scoped_lock l(m_);
  for (const auto& [id, s] : seen_)
  {
    bool v4 = !s.v4.empty() && now - s.v4_at < kNearbyFor;
    bool v6 = !s.v6.empty() && now - s.v6_at < kNearbyFor;
    if (!v4 && !v6)
    {
      continue;
    }
    // IPv4 first: an IPv6 beacon may come from a link-local address, which
    // needs its interface named to connect to.
    std::string address = v4 ? s.v4 : s.v6;
    out.push_back({id, s.name, address,
                   s.pairable_at != Clock::time_point{} &&
                       now - s.pairable_at < kPairableFor});
  }
  std::ranges::sort(out, {}, &NearbyHost::name);
  return out;
}

}  // namespace spanly
