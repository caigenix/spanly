// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_NET_HPP_
#define CORE_LINK_NET_HPP_
// Just enough portable sockets (BSD sockets / Winsock) for the links: blocking
// TCP with threads, and the UDP beacon.

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly::net
{

#ifdef _WIN32
using Handle = uintptr_t;
constexpr Handle kInvalid = ~static_cast<Handle>(0);
#else
using Handle = int;
constexpr Handle kInvalid = -1;
#endif

/// An owned socket (closed when destroyed).
class Socket
{
 public:
  Socket() = default;
  explicit Socket(Handle h) : h_(h) {}
  Socket(Socket&& o) noexcept : h_(o.h_) { o.h_ = kInvalid; }
  Socket& operator=(Socket&& o) noexcept;
  Socket(const Socket&) = delete;
  Socket& operator=(const Socket&) = delete;
  ~Socket() { Close(); }

  bool Valid() const { return h_ != kInvalid; }
  Handle handle() const { return h_; }
  void Close();
  /// Wake up a thread blocked reading it (the reader then sees the connection
  /// end).
  void Shutdown() const;

 private:
  Handle h_ = kInvalid;
};

void Init();  // Winsock start-up; harmless elsewhere

/// A socket (::socket's arguments) that the programs Spanly starts don't
/// inherit: one that outlived Spanly would keep its ports.
Socket OpenSocket(int family, int type, int protocol);

/// TCP listener: loopback only (127.0.0.1), or all interfaces, IPv4 and IPv6.
Socket ListenTcp(uint16_t port, bool loopback_only);
/// Wait up to `timeout_ms` for a connection; invalid socket on timeout.
Socket Accept(const Socket& listener, int timeout_ms,
              std::string* peer = nullptr);

/// The port a socket is bound to (after listening on port 0, say).
uint16_t LocalPort(const Socket& s);
/// A TCP connection to `port` on 127.0.0.1 (the tests use it to play the
/// device).
Socket ConnectLoopback(uint16_t port);
/// A Unix domain socket connection (macOS and Linux; invalid on Windows).
Socket ConnectUnix(const std::string& path);

void SetNoDelay(const Socket& s);
void SetReceiveTimeout(const Socket& s, int ms);
bool SendAll(const Socket& s, ByteView data);
/// > 0: bytes read; 0: connection closed; < 0: error or timeout.
int64_t Receive(const Socket& s, uint8_t* buf, size_t size);
/// Fills `out`. False if the connection ended, or timed out, first.
bool ReceiveAll(const Socket& s, std::span<uint8_t> out);
/// Where a link's reader thread receives into, on its stack: well within the
/// 512 KB a thread has on a Mac.
constexpr size_t kReadChunkSize = size_t{32} << 10;
using ReadChunk = std::array<uint8_t, kReadChunkSize>;

struct Interface
{
  std::string name;
  unsigned index = 0;
  bool ipv6 = false;
  bool has_broadcast = false;
  std::array<uint8_t, 4> broadcast{};  // IPv4 only
};

/// Up, non-loopback interfaces with an IPv4 or IPv6 address (one entry per
/// address family).
std::vector<Interface> Interfaces();

Socket Udp(bool ipv6);

/// A peer's address (IPv4 or IPv6), as a received datagram came from.
struct Address
{
  static constexpr size_t kMaxSize = 128;  // of a sockaddr_storage
  std::array<uint8_t, kMaxSize> raw{};
  uint32_t length = 0;
  bool operator==(const Address& o) const
  {
    return length == o.length &&
           std::equal(raw.begin(), raw.begin() + length, o.raw.begin());
  }
};

/// A UDP socket on all interfaces, IPv4 and IPv6. Non-blocking: a send the
/// system can't queue now fails (SendTo is false), and the datagram is lost.
Socket BindUdp(uint16_t port);
/// [::1]:port, for a socket from BindUdp.
Address LoopbackAddress(uint16_t port);
/// Wait up to `timeout_ms` for a datagram; its size (0 on timeout) and sender.
int64_t ReceiveFrom(const Socket& s, uint8_t* buf, size_t size, Address& from,
                    int timeout_ms);
bool SendTo(const Socket& s, const Address& to, ByteView data);
void SendBroadcast(const Socket& s, const std::array<uint8_t, 4>& address,
                   uint16_t port, ByteView data);
/// To ff02::1 (all nodes on the link) through interface `index`.
void SendAllNodes(const Socket& s, unsigned index, uint16_t port,
                  ByteView data);

}  // namespace spanly::net

#endif  // CORE_LINK_NET_HPP_
