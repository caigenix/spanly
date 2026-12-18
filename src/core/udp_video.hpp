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
// udp s2c"). Devices that can rebuild lost datagrams (HELLO caps bit 5) get
// the error-correcting form instead: AES-256-GCM(type u8, id u32, length u32,
// block u16, index u8, parity count u8, shard), with parity shards after each
// block's data (core/fec.hpp).

#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

#include "core/crypto.hpp"
#include "core/fec.hpp"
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
  /// The plaintext header: type, id, index and count; with error correction,
  /// type, id, length, block, index and parity count.
  static constexpr size_t kHeader = 9;
  static constexpr size_t kFecHeader = 13;
  /// seq + header + chunk + tag.
  static constexpr size_t kMaxDatagram =
      8 + kFecHeader + kUdpChunk + crypto::kTagSize;

  explicit UdpPacketizer(const crypto::Key& key) : aead_(key) {}
  /// Sends parity datagrams the tablet rebuilds lost ones from, `overhead`
  /// parity shards per data shard (fec::ParityCount), from the next Start().
  void SetFec(bool on, double overhead = fec::kBaseOverhead) {
    fec_ = on;
    overhead_ = overhead;
    if (on && !parity_) parity_ = std::make_unique<Parity>();
  }
  bool Fec() const { return fec_; }
  /// Starts on a message whose payload is `head` followed by `body` (both kept
  /// until Next() comes back empty).
  void Start(uint8_t type, uint32_t id, ByteView head, ByteView body = {});
  /// Its next datagram, valid until the next call; empty after the last.
  ByteView Next();

 private:
  ByteView NextPlain();
  ByteView NextFec();
  ByteView Seal(size_t plain_size);

  crypto::Aead aead_;
  uint64_t seq_ = 1;
  uint8_t type_ = 0;
  uint32_t id_ = 0;
  ByteView head_, body_;
  size_t index_ = 0, count_ = 0;
  std::array<uint8_t, kMaxDatagram> datagram_{};

  bool fec_ = false;
  double overhead_ = fec::kBaseOverhead;
  fec::Layout layout_{0, kUdpChunk};
  size_t block_ = 0, k_ = 0, m_ = 0, parity_length_ = 0;
  /// The current block's parity, made as its data goes out (on the heap: too
  /// big for a stack).
  using Parity = std::array<std::array<uint8_t, kUdpChunk>, fec::kMaxParity>;
  std::unique_ptr<Parity> parity_;
};

}  // namespace spanly

#endif  // SRC_CORE_UDP_VIDEO_HPP_
