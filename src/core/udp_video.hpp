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

/// Splits a message into encrypted datagrams for one tablet, one at a time in
/// the same memory. One thread at a time.
class UdpPacketizer {
 public:
  /// seq + type, id, index and count + chunk + tag.
  static constexpr size_t kMaxDatagram = 8 + 9 + kUdpChunk + crypto::kTagSize;

  explicit UdpPacketizer(const crypto::Key& key) : aead_(key) {}
  /// Starts on a message whose payload is `head` followed by `body` (both kept
  /// until Next() comes back empty).
  void Start(uint8_t type, uint32_t id, ByteView head, ByteView body = {});
  /// Its next datagram, valid until the next call; empty after the last.
  ByteView Next();

 private:
  crypto::Aead aead_;
  uint64_t seq_ = 1;
  uint8_t type_ = 0;
  uint32_t id_ = 0;
  ByteView head_, body_;
  size_t index_ = 0, count_ = 0;
  std::array<uint8_t, kMaxDatagram> datagram_{};
};

}  // namespace spanly

#endif  // SRC_CORE_UDP_VIDEO_HPP_
