// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/udp_video.hpp"

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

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

std::vector<Bytes> UdpPacketizer::Packetize(uint8_t type, uint32_t id,
                                            ByteView payload) {
  size_t count =
      std::max<size_t>(1, (payload.size() + kUdpChunk - 1) / kUdpChunk);
  std::vector<Bytes> out;
  out.reserve(count);
  for (size_t i = 0; i < count; ++i) {
    size_t off = i * kUdpChunk, len = std::min(kUdpChunk, payload.size() - off);
    Bytes plain;
    plain.reserve(9 + len);
    plain.push_back(type);
    PutU32(plain, id);
    plain.push_back(static_cast<uint8_t>(i >> 8U));
    plain.push_back(static_cast<uint8_t>(i));
    plain.push_back(static_cast<uint8_t>(count >> 8U));
    plain.push_back(static_cast<uint8_t>(count));
    plain.insert(plain.end(), payload.begin() + static_cast<ptrdiff_t>(off),
                 payload.begin() + static_cast<ptrdiff_t>(off + len));
    uint64_t seq = seq_++;
    Bytes datagram;
    datagram.reserve(8 + plain.size() + crypto::kTagSize);
    for (int b = 7; b >= 0; --b) {
      datagram.push_back(
          static_cast<uint8_t>(seq >> (8U * static_cast<unsigned>(b))));
    }
    Bytes sealed = crypto::Seal(plain, key_, seq);
    datagram.insert(datagram.end(), sealed.begin(), sealed.end());
    out.push_back(std::move(datagram));
  }
  return out;
}

}  // namespace spanly
