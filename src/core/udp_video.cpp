// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/udp_video.hpp"

#include <algorithm>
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

void UdpEndpoint::Expect(const Bytes& token,
                         std::function<void(const net::Address&)> attached) {
  auto t = UdpEndpoint::ParseToken(token);
  if (!t) return;
  std::scoped_lock l(m_);
  expected_[*t] = std::move(attached);
}

void UdpEndpoint::Forget(const Bytes& token) {
  auto t = UdpEndpoint::ParseToken(token);
  if (!t) return;
  std::scoped_lock l(m_);
  expected_.erase(*t);
}

/// Registrations only: "SPU1" + token. Tablets repeat them until UDP_READY,
/// then as keepalives.
void UdpEndpoint::ReceiveLoop() {
  uint8_t buf[64];
  while (true) {
    net::Address from;
    int64_t n = net::ReceiveFrom(socket_, buf, sizeof buf, from, 1000);
    if (n != 4 + static_cast<int64_t>(kUdpTokenSize) ||
        std::memcmp(buf, "SPU1", 4) != 0) {
      continue;
    }
    auto t = ParseToken(ByteView(buf + 4, kUdpTokenSize));
    if (!t) continue;
    std::function<void(const net::Address&)> attached;
    {
      std::scoped_lock l(m_);
      auto it = expected_.find(*t);
      if (it == expected_.end()) continue;
      attached = it->second;
    }
    attached(from);
  }
}

void UdpPacketizer::Start(uint8_t type, uint32_t id, ByteView head,
                          ByteView body) {
  type_ = type;
  id_ = id;
  head_ = head;
  body_ = body;
  index_ = 0;
  count_ = std::max<size_t>(
      1, (head.size() + body.size() + kUdpChunk - 1) / kUdpChunk);
  if (fec_) {
    layout_ = fec::Layout(head.size() + body.size(), kUdpChunk);
    block_ = 0;
  }
}

ByteView UdpPacketizer::Next() { return fec_ ? NextFec() : NextPlain(); }

ByteView UdpPacketizer::Seal(size_t plain_size) {
  uint64_t seq = seq_++;
  uint8_t* d = datagram_.data();
  for (unsigned b = 0; b < 8; ++b) {
    d[b] = static_cast<uint8_t>(seq >> (56U - 8U * b));
  }
  aead_.Seal(d + 8, plain_size, d + 8, seq);
  return {d, 8 + plain_size + crypto::kTagSize};
}

ByteView UdpPacketizer::NextPlain() {
  if (index_ >= count_) return {};
  size_t size = head_.size() + body_.size();
  size_t off = index_ * kUdpChunk, len = std::min(kUdpChunk, size - off);
  uint8_t* plain = datagram_.data() + 8;
  plain[0] = type_;
  PutU32(plain + 1, id_);
  plain[5] = static_cast<uint8_t>(index_ >> 8U);
  plain[6] = static_cast<uint8_t>(index_);
  plain[7] = static_cast<uint8_t>(count_ >> 8U);
  plain[8] = static_cast<uint8_t>(count_);
  CopyJoined(head_, body_, off, len, plain + kHeader);
  ++index_;
  return Seal(kHeader + len);
}

/// A block's data shards, each also folded into the block's parity, then the
/// parity: the first datagram goes as soon as it would without parity.
ByteView UdpPacketizer::NextFec() {
  if (block_ >= layout_.blocks) return {};
  if (index_ == 0) {
    k_ = layout_.BlockData(block_);
    m_ = fec::ParityCount(k_, overhead_);
    parity_length_ = layout_.ParityLength(block_);
    for (size_t j = 0; j < m_; ++j) {
      std::fill_n((*parity_)[j].data(), parity_length_, uint8_t{0});
    }
  }
  uint8_t* plain = datagram_.data() + 8;
  plain[0] = type_;
  PutU32(plain + 1, id_);
  PutU32(plain + 5, static_cast<uint32_t>(layout_.length));
  plain[9] = static_cast<uint8_t>(block_ >> 8U);
  plain[10] = static_cast<uint8_t>(block_);
  plain[11] = static_cast<uint8_t>(index_);
  plain[12] = static_cast<uint8_t>(m_);
  uint8_t* shard = plain + kFecHeader;
  size_t len = 0;
  if (index_ < k_) {
    size_t g = layout_.BlockStart(block_) + index_;
    len = layout_.ShardLength(g);
    CopyJoined(head_, body_, g * kUdpChunk, len, shard);
    for (size_t j = 0; j < m_; ++j) {
      fec::MulAdd((*parity_)[j].data(), shard, len,
                  fec::Coefficient(k_, j, index_));
    }
  } else {
    len = parity_length_;
    std::copy_n((*parity_)[index_ - k_].data(), len, shard);
  }
  if (++index_ == k_ + m_) {
    index_ = 0;
    ++block_;
  }
  return Seal(kFecHeader + len);
}

}  // namespace spanly
