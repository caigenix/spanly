// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_UDP_VIDEO_HPP_
#define SRC_CORE_UDP_VIDEO_HPP_
// Video over UDP for Wi-Fi links (PROTOCOL.md, "Video over UDP"). The encrypted
// TCP connection keeps everything else; frames go as datagrams, so a lost
// packet costs one frame (the tablet asks for a keyframe) instead of stalling
// everything behind it, as TCP would.
//
// Registration (tablet -> host, port 27185): "SPU1" + the 16-byte token from
// UDP_OFFER. Video (host -> tablet): seq u64 BE + AES-256-GCM(type u8, id u32,
// index u16, count u16, chunk), nonce = seq, key = HKDF(secret, nonces, "spanly
// udp s2c").

#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

#include "core/crypto.hpp"
#include "core/net.hpp"

namespace spanly {

constexpr uint16_t kUdpVideoPort = 27185;
// Keeps datagrams under ~1200 bytes: no IP fragmentation.
constexpr size_t kUdpChunk = 1150;
constexpr size_t kUdpTokenSize = 16;

/// The host end: one socket for every tablet.
class UdpEndpoint {
 public:
  static UdpEndpoint& Shared();
  bool Available() const { return enabled_ && socket_.Valid(); }
  /// Off: Wi-Fi video stays on TCP (--no-udp).
  void SetEnabled(bool on) { enabled_ = on; }
  /// Wait for a tablet presenting `token`; `attached` runs (on the receive
  /// thread) when it does.
  void Expect(const Bytes& token,
              std::function<void(const net::Address&)> attached);
  void Forget(const Bytes& token);
  bool Send(const net::Address& to, ByteView datagram) const {
    return net::SendTo(socket_, to, datagram);
  }

 private:
  UdpEndpoint();
  void ReceiveLoop();

  net::Socket socket_;
  std::atomic<bool> enabled_{true};
  std::mutex m_;
  using Token = std::array<uint8_t, kUdpTokenSize>;
  static std::optional<Token> ParseToken(ByteView bytes);
  std::map<Token, std::function<void(const net::Address&)>> expected_;
  std::thread thread_;
};

/// Splits a message into encrypted datagrams for one tablet.
class UdpPacketizer {
 public:
  explicit UdpPacketizer(const crypto::Key& key) : key_(key) {}
  std::vector<Bytes> Packetize(uint8_t type, uint32_t id, ByteView payload);

 private:
  crypto::Key key_;
  std::atomic<uint64_t> seq_{1};
};

}  // namespace spanly

#endif  // SRC_CORE_UDP_VIDEO_HPP_
