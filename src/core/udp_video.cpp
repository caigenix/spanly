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
}

ByteView UdpPacketizer::Next() {
  if (index_ >= count_) return {};
  size_t size = head_.size() + body_.size();
  size_t off = index_ * kUdpChunk, len = std::min(kUdpChunk, size - off);
  uint64_t seq = seq_++;
  uint8_t* d = datagram_.data();
  for (unsigned b = 0; b < 8; ++b) {
    d[b] = static_cast<uint8_t>(seq >> (56U - 8U * b));
  }
  uint8_t* plain = d + 8;
  plain[0] = type_;
  PutU32(plain + 1, id_);
  plain[5] = static_cast<uint8_t>(index_ >> 8U);
  plain[6] = static_cast<uint8_t>(index_);
  plain[7] = static_cast<uint8_t>(count_ >> 8U);
  plain[8] = static_cast<uint8_t>(count_);
  CopyJoined(head_, body_, off, len, plain + 9);
  aead_.Seal(plain, 9 + len, plain, seq);
  ++index_;
  return {d, 8 + 9 + len + crypto::kTagSize};
}

}  // namespace spanly
