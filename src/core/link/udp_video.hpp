// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_UDP_VIDEO_HPP_
#define CORE_LINK_UDP_VIDEO_HPP_
// Video and sound over UDP for Wi-Fi links (PROTOCOL.md, "Video over UDP").
// The encrypted TCP connection keeps everything else; frames and sound go as
// datagrams, so a lost
// packet is rebuilt from parity (or, past that, costs one frame and a
// keyframe) instead of stalling everything behind it, as TCP would.
//
// Registration (device -> host, port 27185): "SPU1" + the 16-byte token from
// UDP_OFFER, + a byte 1 once the device hears the host's pings (each
// registration gets one: seq u64 BE + the tag of an empty AES-256-GCM message).
// Video (host -> device): seq u64 BE + AES-256-GCM(type u8, id u32,
// length u32, block u16, index u8, parity count u8, shard), nonce = seq, key =
// HKDF(secret, nonces, "spanly udp s2c"), with parity shards after each
// block's data so the device rebuilds lost datagrams (core/link/fec.hpp).
// Input (device -> host, from the address it registers from): seq u64 BE +
// AES-256-GCM(first input u32, count u8, then each message: type u8, length
// u16, payload), key "spanly udp c2s": the newest input and the ones before it.

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

#include "core/link/fec.hpp"
#include "core/link/net.hpp"
#include "core/security/crypto.hpp"

namespace spanly {

constexpr uint16_t kUdpVideoPort = 27185;
// Keeps datagrams under ~1200 bytes: no IP fragmentation.
constexpr size_t kUdpChunk = 1150;
constexpr size_t kUdpTokenSize = 16;

/// The host end: one socket for every device, opened once and given to the
/// listener whose links send with it.
class UdpEndpoint {
 public:
  /// `enabled` false: Wi-Fi video stays on TCP (--no-udp). Never destroyed: its
  /// receiving thread, and the threads of links that send with it, run until
  /// the process ends, also while exit() runs the static destructors.
  static UdpEndpoint& Open(bool enabled);
  bool Available() const { return enabled_ && socket_.Valid(); }
  /// Runs on the receive thread for each registration: where it came from,
  /// and whether the device hears the host's pings.
  using Attached = std::function<void(const net::Address&, bool heard)>;
  /// Runs on the receive thread for every other datagram from the address the
  /// device last registered from (hearing the host's pings).
  using Datagram = std::function<void(ByteView)>;
  /// Wait for a device presenting `token`.
  void Expect(const Bytes& token, Attached attached, Datagram datagram);
  void Forget(const Bytes& token);
  bool Send(const net::Address& to, ByteView datagram) const {
    return net::SendTo(socket_, to, datagram);
  }

 private:
  explicit UdpEndpoint(bool enabled);
  void ReceiveLoop();

  net::Socket socket_;
  const bool enabled_;
  std::mutex m_;
  using Token = std::array<uint8_t, kUdpTokenSize>;
  static std::optional<Token> ParseToken(ByteView bytes);
  struct Expected {
    Attached attached;
    Datagram datagram;
    std::optional<net::Address> from;  // its last registration's
  };
  std::map<Token, Expected> expected_;
  std::thread thread_;
};

/// Splits a message into encrypted datagrams for one device, one at a time in
/// the same memory, with each block's parity datagrams after its data
/// (core/link/fec.hpp). One thread at a time.
class UdpPacketizer {
 public:
  /// The plaintext header: type, id, length, block, index and parity count.
  static constexpr size_t kHeader = 13;
  /// seq + header + chunk + tag.
  static constexpr size_t kMaxDatagram =
      8 + kHeader + kUdpChunk + crypto::kTagSize;

  /// `first_seq`: where its sequence numbers (the nonces) start; two
  /// packetizers with one key must never reach each other's.
  explicit UdpPacketizer(const crypto::Key& key, uint64_t first_seq = 1)
      : aead_(key), seq_(first_seq), parity_(std::make_unique<Parity>()) {}
  /// Parity shards per data shard (fec::ParityCount), from the next Start().
  void SetOverhead(double overhead) { overhead_ = overhead; }
  /// Starts on a message whose payload is `head` followed by `body` (both kept
  /// until Next() comes back empty).
  void Start(uint8_t type, uint32_t id, ByteView head, ByteView body = {});
  /// Its next datagram, valid until the next call; empty after the last.
  ByteView Next();
  /// A ping: a datagram with nothing in it, valid until the next call. Not
  /// between Start() and the end of its message.
  ByteView Ping();

 private:
  /// Takes the next sequence number and writes it in front of the datagram.
  uint64_t WriteSeq();

  crypto::Aead aead_;
  uint64_t seq_;
  uint8_t type_ = 0;
  uint32_t id_ = 0;
  ByteView head_, body_;
  std::array<uint8_t, kMaxDatagram> datagram_{};

  double overhead_ = fec::kBaseOverhead;
  fec::Layout layout_{0, kUdpChunk};
  size_t block_ = 0, index_ = 0, k_ = 0, m_ = 0, parity_length_ = 0;
  /// The current block's parity, made as its data goes out (on the heap: too
  /// big for a stack).
  using Parity = std::array<std::array<uint8_t, kUdpChunk>, fec::kMaxParity>;
  std::unique_ptr<Parity> parity_;
};

}  // namespace spanly

#endif  // CORE_LINK_UDP_VIDEO_HPP_
