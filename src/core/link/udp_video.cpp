// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/udp_video.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <utility>

#include "core/log.hpp"

namespace spanly {

UdpEndpoint& UdpEndpoint::Shared() {
  // Never destroyed: its receiving thread runs until the process ends, also
  // while exit() runs the static destructors.
  static auto& endpoint = *new UdpEndpoint;
  return endpoint;
}

UdpEndpoint::UdpEndpoint() : socket_(net::BindUdp(kUdpVideoPort)) {
  if (!socket_.Valid()) {
    Log("could not listen on UDP port {}: Wi-Fi video stays on TCP",
        kUdpVideoPort);
    return;
  }
  thread_ = std::thread([this] { ReceiveLoop(); });
  thread_.detach();  // lives as long as the app
}

std::optional<UdpEndpoint::Token> UdpEndpoint::ParseToken(ByteView bytes) {
  if (bytes.size() != kUdpTokenSize) return std::nullopt;
  Token t{};
  std::ranges::copy(bytes, t.begin());
  return t;
}

void UdpEndpoint::Expect(const Bytes& token, Attached attached,
                         Datagram datagram) {
  auto t = UdpEndpoint::ParseToken(token);
  if (!t) return;
  std::scoped_lock l(m_);
  expected_[*t] = {std::move(attached), std::move(datagram), std::nullopt};
}

void UdpEndpoint::Forget(const Bytes& token) {
  auto t = UdpEndpoint::ParseToken(token);
  if (!t) return;
  std::scoped_lock l(m_);
  expected_.erase(*t);
}

/// Registrations: "SPU1" + token (+ 1: the tablet hears our pings), which
/// tablets keep sending, as keepalives too. Anything else is a tablet's own
/// datagram (its input), known by where it comes from.
void UdpEndpoint::ReceiveLoop() {
  constexpr int64_t kSize = 4 + static_cast<int64_t>(kUdpTokenSize);
  std::array<uint8_t, 2048> buf{};
  while (true) {
    net::Address from;
    int64_t n = net::ReceiveFrom(socket_, buf.data(), buf.size(), from, 1000);
    if (n <= 0) continue;
    bool registration = (n == kSize || n == kSize + 1) &&
                        std::memcmp(buf.data(), "SPU1", 4) == 0;
    if (!registration) {
      Datagram datagram;
      {
        std::scoped_lock l(m_);
        auto it = std::ranges::find_if(expected_, [&](const auto& e) {
          return e.second.from && *e.second.from == from;
        });
        if (it != expected_.end()) datagram = it->second.datagram;
      }
      if (datagram) {
        datagram(ByteView(buf.data(), static_cast<size_t>(n)));
      }
      continue;
    }
    bool heard = n == kSize + 1 && buf[kSize] == 1;
    auto t = ParseToken(ByteView(buf.data() + 4, kUdpTokenSize));
    if (!t) continue;
    Attached attached;
    {
      std::scoped_lock l(m_);
      auto it = expected_.find(*t);
      if (it == expected_.end()) continue;
      if (heard) it->second.from = from;
      attached = it->second.attached;
    }
    attached(from, heard);
  }
}

void UdpPacketizer::Start(uint8_t type, uint32_t id, ByteView head,
                          ByteView body) {
  type_ = type;
  id_ = id;
  head_ = head;
  body_ = body;
  layout_ = fec::Layout(head.size() + body.size(), kUdpChunk);
  block_ = 0;
  index_ = 0;
}

/// A block's data shards, each also folded into the block's parity, then the
/// parity: the first datagram goes out before any parity is made.
ByteView UdpPacketizer::Next() {
  if (block_ >= layout_.blocks) return {};
  if (index_ == 0) {
    k_ = layout_.BlockData(block_);
    m_ = fec::ParityCount(k_, overhead_);
    parity_length_ = layout_.ParityLength(block_);
  }
  uint8_t* plain = datagram_.data() + 8;
  plain[0] = type_;
  PutU32(plain + 1, id_);
  PutU32(plain + 5, static_cast<uint32_t>(layout_.length));
  plain[9] = static_cast<uint8_t>(block_ >> 8U);
  plain[10] = static_cast<uint8_t>(block_);
  plain[11] = static_cast<uint8_t>(index_);
  plain[12] = static_cast<uint8_t>(m_);
  uint8_t* shard = plain + kHeader;
  size_t len = 0;
  if (index_ < k_) {
    size_t g = layout_.BlockStart(block_) + index_;
    len = layout_.ShardLength(g);
    CopyJoined(head_, body_, g * kUdpChunk, len, shard);
    // The block's first shard is its longest: it sets the whole parity.
    auto fold = index_ == 0 ? fec::MulTo : fec::MulAdd;
    for (size_t j = 0; j < m_; ++j) {
      fold((*parity_)[j].data(), shard, len, fec::Coefficient(k_, j, index_));
    }
  } else {
    len = parity_length_;
    std::copy_n((*parity_)[index_ - k_].data(), len, shard);
  }
  if (++index_ == k_ + m_) {
    index_ = 0;
    ++block_;
  }
  uint64_t seq = WriteSeq();
  aead_.Seal(plain, kHeader + len, plain, seq);
  return {datagram_.data(), 8 + kHeader + len + crypto::kTagSize};
}

ByteView UdpPacketizer::Ping() {
  uint64_t seq = WriteSeq();
  uint8_t* sealed = datagram_.data() + 8;
  aead_.Seal(sealed, 0, sealed, seq);
  return {datagram_.data(), 8 + crypto::kTagSize};
}

uint64_t UdpPacketizer::WriteSeq() {
  uint64_t seq = seq_++;
  for (unsigned b = 0; b < 8; ++b) {
    datagram_[b] = static_cast<uint8_t>(seq >> (56U - 8U * b));
  }
  return seq;
}

}  // namespace spanly
