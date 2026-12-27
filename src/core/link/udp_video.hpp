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
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>

#include "core/link/fec.hpp"
#include "core/link/net.hpp"
#include "core/security/crypto.hpp"

namespace spanly
{

constexpr uint16_t kUdpVideoPort = 27185;
// Keeps datagrams under ~1200 bytes: no IP fragmentation.
constexpr size_t kUdpChunk = 1150;
/// What a device registers with: random, from its UDP_OFFER.
using UdpToken = std::array<uint8_t, kUdpTokenSize>;
/// In front of every datagram but a registration: its number, the nonce it is
/// sealed with.
constexpr size_t kUdpSeqSize = sizeof(uint64_t);
/// Room for any datagram a device sends.
constexpr size_t kMaxUdpReceive = 2048;

/// The link of a device that takes its video over UDP (TcpLink). Called on
/// the endpoint's receive thread.
class UdpPeer
{
 public:
  virtual ~UdpPeer() = default;
  /// The device registered, from `from`; `heard`: it hears the host's pings.
  virtual void OnRegistered(const net::Address& from, bool heard) = 0;
  /// Any other datagram from the address the device last registered from
  /// (hearing the host's pings); valid during the call.
  virtual void OnDatagram(ByteView datagram) = 0;
};

/// The host end: one socket for every device, opened once and given to the
/// listener whose links send with it.
class UdpEndpoint
{
 public:
  /// `enabled` false: Wi-Fi video stays on TCP (--no-udp). Never destroyed: its
  /// receiving thread, and the threads of links that send with it, run until
  /// the process ends, also while exit() runs the static destructors.
  static UdpEndpoint& Open(bool enabled);
  bool Available() const { return enabled_ && socket_.Valid(); }
  /// Wait for a device presenting `token`: `peer` hears of it, and of what it
  /// sends.
  void Expect(const UdpToken& token, std::weak_ptr<UdpPeer> peer);
  void Forget(const UdpToken& token);
  bool Send(const net::Address& to, ByteView datagram) const
  {
    return net::SendTo(socket_, to, datagram);
  }

 private:
  explicit UdpEndpoint(bool enabled);
  void ReceiveLoop();
  /// The link of the device that last registered from `from`, if any.
  std::shared_ptr<UdpPeer> PeerAt(const net::Address& from);

  net::Socket socket_;
  const bool enabled_;
  std::mutex m_;
  struct Expected
  {
    std::weak_ptr<UdpPeer> peer;
    std::optional<net::Address> from;  // its last registration's
  };
  std::map<UdpToken, Expected> expected_;
  std::thread thread_;
};

/// Splits a message into encrypted datagrams for one device, one at a time in
/// the same memory, with each block's parity datagrams after its data
/// (core/link/fec.hpp). One thread at a time. All its memory is in the object
/// (some 40 KB, most of it parity): a member of its link, not a local.
class UdpPacketizer
{
 public:
  /// The plaintext header: type, id, length, block, index and parity count.
  static constexpr size_t kHeader = sizeof(uint8_t) + 2 * sizeof(uint32_t) +
                                    sizeof(uint16_t) + 2 * sizeof(uint8_t);
  /// seq + header + chunk + tag.
  static constexpr size_t kMaxDatagram =
      kUdpSeqSize + kHeader + kUdpChunk + crypto::kTagSize;

  /// `first_seq`: where its sequence numbers (the nonces) start; two
  /// packetizers with one key must never reach each other's.
  explicit UdpPacketizer(const crypto::Key& key, uint64_t first_seq = 1)
      : aead_(key), seq_(first_seq)
  {}
  /// Parity shards per data shard (fec::ParityCount), from the next Start().
  void SetOverhead(double overhead) { overhead_ = overhead; }
  /// Starts on a message whose payload is `head` followed by `body` (both kept
  /// until Next() comes back empty).
  void Start(Msg type, uint32_t id, ByteView head, ByteView body = {});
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
  Msg type_ = Msg::kNop;
  uint32_t id_ = 0;
  ByteView head_;
  ByteView body_;
  std::array<uint8_t, kMaxDatagram> datagram_{};

  double overhead_ = fec::kBaseOverhead;
  fec::Layout layout_{0, kUdpChunk};
  size_t block_ = 0;
  size_t index_ = 0;
  size_t k_ = 0;
  size_t m_ = 0;
  size_t parity_length_ = 0;
  /// The current block's parity, made as its data goes out.
  std::array<std::array<uint8_t, kUdpChunk>, fec::kMaxParity> parity_{};
};

}  // namespace spanly

#endif  // CORE_LINK_UDP_VIDEO_HPP_
