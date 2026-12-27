// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/net.hpp"

#include <array>
#include <cstring>
#include <limits>
#include <set>
#include <utility>

#ifdef _WIN32
#include <winsock2.h>
// (in this order: each needs the one before)
#include <iphlpapi.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <string>
#include <vector>
#endif

namespace spanly::net
{

// What the system's calls take an address's length as, and a buffer's.
#ifdef _WIN32
using Socklen = int;
using IoSize = int;
static int CloseHandle(Handle h)
{
  return closesocket(static_cast<SOCKET>(h));
}
static int PollOne(Handle h, int timeout_ms)
{
  WSAPOLLFD p{static_cast<SOCKET>(h), POLLRDNORM, 0};
  return WSAPoll(&p, 1, timeout_ms);
}
#else
using Socklen = socklen_t;
using IoSize = size_t;
static int CloseHandle(Handle h)
{
  return ::close(h);
}
static int PollOne(Handle h, int timeout_ms)
{
  pollfd p{h, POLLIN, 0};
  return ::poll(&p, 1, timeout_ms);
}
#endif

Socket& Socket::operator=(Socket&& o) noexcept
{
  if (this != &o)
  {
    Close();
    h_ = o.h_;
    o.h_ = kInvalid;
  }
  return *this;
}

void Socket::Close()
{
  if (h_ != kInvalid)
  {
    CloseHandle(h_);
  }
  h_ = kInvalid;
}

void Socket::Shutdown() const
{
#ifdef _WIN32
  if (h_ != kInvalid)
  {
    ::shutdown(static_cast<SOCKET>(h_), SD_BOTH);
  }
#else
  if (h_ != kInvalid)
  {
    ::shutdown(h_, SHUT_RDWR);
  }
#endif
}

void Init()
{
#ifdef _WIN32
  static const bool kStarted = [] {
    WSADATA d;
    return WSAStartup(MAKEWORD(2, 2), &d) == 0;
  }();
  (void)kStarted;
#endif
}

Socket OpenSocket(int family, int type, int protocol)
{
  Init();
#ifdef _WIN32
  // Spanly starts its programs without handing them its handles.
  return Socket(static_cast<Handle>(::socket(family, type, protocol)));
#else
#ifdef SOCK_CLOEXEC
  return Socket(::socket(family, type | SOCK_CLOEXEC, protocol));
#else
  // macOS has no SOCK_CLOEXEC: close-on-exec is set right after.
  Socket s(::socket(family, type, protocol));  // NOLINT(android-cloexec-socket)
  if (s.Valid())
  {
    fcntl(s.handle(), F_SETFD, FD_CLOEXEC);
  }
  return s;
#endif
#endif
}

/// ::accept, for a socket the programs Spanly starts don't inherit either.
static Socket AcceptFrom(Handle listener, sockaddr* a, Socklen* len)
{
#ifdef _WIN32
  return Socket(static_cast<Handle>(::accept(listener, a, len)));
#else
#ifdef SOCK_CLOEXEC
  return Socket(::accept4(listener, a, len, SOCK_CLOEXEC));
#else
  Socket s(::accept(listener, a, len));  // NOLINT(android-cloexec-accept)
  if (s.Valid())
  {
    fcntl(s.handle(), F_SETFD, FD_CLOEXEC);
  }
  return s;
#endif
#endif
}

Socket ListenTcp(uint16_t port, bool loopback_only)
{
  constexpr int kBacklog = 8;  // connections waiting to be accepted
  Init();
  int one = 1;
  int zero = 0;
  if (loopback_only)
  {
    Socket s = OpenSocket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (!s.Valid())
    {
      return {};
    }
    setsockopt(s.handle(), SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&one), sizeof one);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::bind(s.handle(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 ||
        ::listen(s.handle(), kBacklog) != 0)
    {
      return {};
    }
    return s;
  }
  Socket s = OpenSocket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
  if (!s.Valid())
  {
    return {};
  }
  setsockopt(s.handle(), SOL_SOCKET, SO_REUSEADDR,
             reinterpret_cast<const char*>(&one), sizeof one);
  setsockopt(s.handle(), IPPROTO_IPV6, IPV6_V6ONLY,
             reinterpret_cast<const char*>(&zero), sizeof zero);
  sockaddr_in6 a{};
  a.sin6_family = AF_INET6;
  a.sin6_port = htons(port);
  a.sin6_addr = in6addr_any;
  if (::bind(s.handle(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 ||
      ::listen(s.handle(), kBacklog) != 0)
  {
    return {};
  }
  return s;
}

Socket Accept(const Socket& listener, int timeout_ms, std::string* peer)
{
  if (PollOne(listener.handle(), timeout_ms) <= 0)
  {
    return {};
  }
  sockaddr_storage a{};
  Socklen len = sizeof a;
  Socket s =
      AcceptFrom(listener.handle(), reinterpret_cast<sockaddr*>(&a), &len);
  if (s.Valid() && peer)
  {
    std::array<char, INET6_ADDRSTRLEN> text{};
    const void* ip = a.ss_family == AF_INET6
                         ? static_cast<const void*>(&(
                               reinterpret_cast<sockaddr_in6*>(&a)->sin6_addr))
                         : static_cast<const void*>(
                               &(reinterpret_cast<sockaddr_in*>(&a)->sin_addr));
    inet_ntop(a.ss_family, ip, text.data(), text.size());
    *peer = text.data();
  }
  return s;
}

uint16_t LocalPort(const Socket& s)
{
  sockaddr_storage a{};
  Socklen len = sizeof a;
  if (getsockname(s.handle(), reinterpret_cast<sockaddr*>(&a), &len) != 0)
  {
    return 0;
  }
  return ntohs(a.ss_family == AF_INET6
                   ? reinterpret_cast<sockaddr_in6*>(&a)->sin6_port
                   : reinterpret_cast<sockaddr_in*>(&a)->sin_port);
}

Socket ConnectLoopback(uint16_t port)
{
  Init();
  Socket s = OpenSocket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (!s.Valid())
  {
    return {};
  }
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (::connect(s.handle(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0)
  {
    return {};
  }
  return s;
}

Socket ConnectUnix(const std::string& path)
{
#ifdef _WIN32
  (void)path;
  return {};
#else
  sockaddr_un a{};
  if (path.size() >= sizeof a.sun_path)
  {
    return {};
  }
  Socket s = OpenSocket(AF_UNIX, SOCK_STREAM, 0);
  if (!s.Valid())
  {
    return {};
  }
  a.sun_family = AF_UNIX;
  std::memcpy(a.sun_path, path.c_str(), path.size() + 1);
  if (::connect(s.handle(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0)
  {
    return {};
  }
#ifdef SO_NOSIGPIPE
  int one = 1;
  setsockopt(s.handle(), SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
  return s;
#endif
}

void SetNoDelay(const Socket& s)
{
  int one = 1;
  setsockopt(s.handle(), IPPROTO_TCP, TCP_NODELAY,
             reinterpret_cast<const char*>(&one), sizeof one);
#ifdef SO_NOSIGPIPE
  setsockopt(s.handle(), SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
}

void SetReceiveTimeout(const Socket& s, int ms)
{
#ifdef _WIN32
  DWORD t = static_cast<DWORD>(ms);
  setsockopt(s.handle(), SOL_SOCKET, SO_RCVTIMEO,
             reinterpret_cast<const char*>(&t), sizeof t);
#else
  constexpr int kMsPerSecond = 1000;
  constexpr suseconds_t kUsPerMs = 1000;
  timeval t{ms / kMsPerSecond, (ms % kMsPerSecond) * kUsPerMs};
  setsockopt(s.handle(), SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
#endif
}

bool SendAll(const Socket& s, ByteView data)
{
#ifdef MSG_NOSIGNAL
  constexpr int kFlags = MSG_NOSIGNAL;
#else
  constexpr int kFlags = 0;
#endif
  size_t off = 0;
  while (off < data.size())
  {
    auto n =
        ::send(s.handle(), reinterpret_cast<const char*>(data.data() + off),
               static_cast<IoSize>(data.size() - off), kFlags);
    if (n <= 0)
    {
      return false;
    }
    off += static_cast<size_t>(n);
  }
  return true;
}

int64_t Receive(const Socket& s, uint8_t* buf, size_t size)
{
  return static_cast<int64_t>(::recv(s.handle(), reinterpret_cast<char*>(buf),
                                     static_cast<IoSize>(size), 0));
}

bool ReceiveAll(const Socket& s, std::span<uint8_t> out)
{
  while (!out.empty())
  {
    int64_t n = Receive(s, out.data(), out.size());
    if (n <= 0)
    {
      return false;
    }
    out = out.subspan(static_cast<size_t>(n));
  }
  return true;
}

std::vector<Interface> Interfaces()
{
  std::vector<Interface> out;
#ifdef _WIN32
  ULONG size = 16 * 1024;  // what Windows recommends to start with
  std::vector<uint8_t> buf(size);
  auto* list = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data());
  if (GetAdaptersAddresses(AF_UNSPEC,
                           GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_MULTICAST,
                           nullptr, list, &size) == ERROR_BUFFER_OVERFLOW)
  {
    buf.resize(size);
    list = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data());
    if (GetAdaptersAddresses(AF_UNSPEC,
                             GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_MULTICAST,
                             nullptr, list, &size) != NO_ERROR)
    {
      return out;
    }
  }
  for (auto* a = list; a; a = a->Next)
  {
    if (a->OperStatus != IfOperStatusUp ||
        a->IfType == IF_TYPE_SOFTWARE_LOOPBACK)
    {
      continue;
    }
    std::set<int> families;
    for (auto* u = a->FirstUnicastAddress; u; u = u->Next)
    {
      int family = u->Address.lpSockaddr->sa_family;
      if (!families.insert(family).second)
      {
        continue;
      }
      Interface i{a->AdapterName,
                  family == AF_INET6 ? static_cast<unsigned>(a->Ipv6IfIndex)
                                     : static_cast<unsigned>(a->IfIndex),
                  family == AF_INET6};
      if (family == AF_INET)
      {
        auto* sin = reinterpret_cast<sockaddr_in*>(u->Address.lpSockaddr);
        uint32_t ip = ntohl(sin->sin_addr.s_addr);
        uint32_t mask = u->OnLinkPrefixLength
                            ? ~0u << (std::numeric_limits<uint32_t>::digits -
                                      u->OnLinkPrefixLength)
                            : 0;
        i.has_broadcast = true;
        i.broadcast = BigBytes(ip | ~mask);
      }
      out.push_back(i);
    }
  }
#else
  ifaddrs* list = nullptr;
  if (getifaddrs(&list) != 0)
  {
    return out;
  }
  std::set<std::pair<std::string, bool>> seen;
  for (ifaddrs* a = list; a; a = a->ifa_next)
  {
    if (!a->ifa_addr || (a->ifa_flags & IFF_UP) == 0 ||
        (a->ifa_flags & IFF_LOOPBACK) != 0)
    {
      continue;
    }
    int family = a->ifa_addr->sa_family;
    if (family != AF_INET && family != AF_INET6)
    {
      continue;
    }
    bool v6 = family == AF_INET6;
    if (v6 && (a->ifa_flags & IFF_MULTICAST) == 0)
    {
      continue;
    }
    if (!seen.insert({a->ifa_name, v6}).second)
    {
      continue;
    }
    Interface i{a->ifa_name, if_nametoindex(a->ifa_name), v6};
    if (!v6 && (a->ifa_flags & IFF_BROADCAST) != 0 && a->ifa_broadaddr)
    {
      const auto* b = reinterpret_cast<const sockaddr_in*>(a->ifa_broadaddr);
      i.has_broadcast = true;
      std::memcpy(i.broadcast.data(), &b->sin_addr, 4);
    }
    out.push_back(i);
  }
  freeifaddrs(list);
#endif
  return out;
}

Socket Udp(bool ipv6)
{
  Init();
  Socket s = OpenSocket(ipv6 ? AF_INET6 : AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (s.Valid() && !ipv6)
  {
    int one = 1;
    setsockopt(s.handle(), SOL_SOCKET, SO_BROADCAST,
               reinterpret_cast<const char*>(&one), sizeof one);
  }
  return s;
}

Socket BindUdp(uint16_t port)
{
  Init();
  Socket s = OpenSocket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
  if (!s.Valid())
  {
    return {};
  }
  constexpr int kSendBuffer = 1024 * 1024;  // a keyframe's datagrams
  int zero = 0;
  int size = kSendBuffer;
  setsockopt(s.handle(), IPPROTO_IPV6, IPV6_V6ONLY,
             reinterpret_cast<const char*>(&zero), sizeof zero);
  setsockopt(s.handle(), SOL_SOCKET, SO_SNDBUF,
             reinterpret_cast<const char*>(&size), sizeof size);
  sockaddr_in6 a{};
  a.sin6_family = AF_INET6;
  a.sin6_port = htons(port);
  a.sin6_addr = in6addr_any;
  if (::bind(s.handle(), reinterpret_cast<sockaddr*>(&a), sizeof a) != 0)
  {
    return {};
  }
  // Never waits to send: with the system's queue full, the datagram is
  // dropped (and the caller counts it) rather than holding up the encoder.
#ifdef _WIN32
  u_long nonblocking = 1;
  ioctlsocket(static_cast<SOCKET>(s.handle()), FIONBIO, &nonblocking);
#else
  fcntl(s.handle(), F_SETFL, fcntl(s.handle(), F_GETFL) | O_NONBLOCK);
#endif
  return s;
}

Address LoopbackAddress(uint16_t port)
{
  sockaddr_in6 a{};
  a.sin6_family = AF_INET6;
  a.sin6_port = htons(port);
  a.sin6_addr = in6addr_loopback;
  Address out;
  std::memcpy(out.raw.data(), &a, sizeof a);
  out.length = sizeof a;
  return out;
}

int64_t ReceiveFrom(const Socket& s, uint8_t* buf, size_t size, Address& from,
                    int timeout_ms)
{
  if (PollOne(s.handle(), timeout_ms) <= 0)
  {
    return 0;
  }
  Socklen len = sizeof from.raw;
  auto n = ::recvfrom(s.handle(), reinterpret_cast<char*>(buf),
                      static_cast<IoSize>(size), 0,
                      reinterpret_cast<sockaddr*>(from.raw.data()), &len);
  from.length = static_cast<uint32_t>(len);
  return static_cast<int64_t>(n);
}

bool SendTo(const Socket& s, const Address& to, ByteView data)
{
  return std::cmp_equal(
      ::sendto(s.handle(), reinterpret_cast<const char*>(data.data()),
               static_cast<IoSize>(data.size()), 0,
               reinterpret_cast<const sockaddr*>(to.raw.data()),
               static_cast<Socklen>(to.length)),
      data.size());
}

void SendBroadcast(const Socket& s, const std::array<uint8_t, 4>& address,
                   uint16_t port, ByteView data)
{
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(port);
  std::memcpy(&a.sin_addr, address.data(), 4);
  ::sendto(s.handle(), reinterpret_cast<const char*>(data.data()),
           static_cast<IoSize>(data.size()), 0, reinterpret_cast<sockaddr*>(&a),
           sizeof a);
}

void SendAllNodes(const Socket& s, unsigned index, uint16_t port, ByteView data)
{
  sockaddr_in6 a{};
  a.sin6_family = AF_INET6;
  a.sin6_port = htons(port);
  inet_pton(AF_INET6, "ff02::1", &a.sin6_addr);
  a.sin6_scope_id = index;
  ::sendto(s.handle(), reinterpret_cast<const char*>(data.data()),
           static_cast<IoSize>(data.size()), 0, reinterpret_cast<sockaddr*>(&a),
           sizeof a);
}

}  // namespace spanly::net
