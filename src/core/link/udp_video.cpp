// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/udp_video.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <string_view>
#include <utility>

#include "core/log.hpp"

namespace spanly
{

UdpEndpoint& UdpEndpoint::Open(bool enabled)
{
  return *new UdpEndpoint(enabled);
}

UdpEndpoint::UdpEndpoint(bool enabled)
    : socket_(net::BindUdp(kUdpVideoPort)), enabled_(enabled)
{
  if (!socket_.Valid())
  {
    Log("could not listen on UDP port {}: Wi-Fi video stays on TCP",
        kUdpVideoPort);
    return;
  }
  thread_ = std::thread([this] { ReceiveLoop(); });
  thread_.detach();  // lives as long as the app
}

void UdpEndpoint::Expect(const UdpToken& token, std::weak_ptr<UdpPeer> peer)
{
  std::scoped_lock l(m_);
  expected_[token] = {std::move(peer), std::nullopt};
}

void UdpEndpoint::Forget(const UdpToken& token)
{
  std::scoped_lock l(m_);
  expected_.erase(token);
}

/// Registrations: "SPU1" + token (+ 1: the device hears our pings), which
/// devices keep sending, as keepalives too. Anything else is a device's own
/// datagram (its input), known by where it comes from.
void UdpEndpoint::ReceiveLoop()
{
  constexpr std::string_view kMagic = "SPU1";
  constexpr size_t kPlain = kMagic.size() + kUdpTokenSize;
  constexpr int kWaitMs = 1000;
  std::array<uint8_t, kMaxUdpReceive> buf{};
  while (true)
  {
    net::Address from;
    int64_t n =
        net::ReceiveFrom(socket_, buf.data(), buf.size(), from, kWaitMs);
    if (n <= 0)
    {
      continue;
    }
    ByteView datagram(buf.data(), static_cast<size_t>(n));
    bool registration =
        (datagram.size() == kPlain || datagram.size() == kPlain + 1) &&
        std::memcmp(buf.data(), kMagic.data(), kMagic.size()) == 0;
    if (!registration)
    {
      if (auto peer = PeerAt(from))
      {
        peer->OnDatagram(datagram);
      }
      continue;
    }
    bool heard = datagram.size() > kPlain && datagram[kPlain] == 1;
    UdpToken token{};
    std::copy_n(datagram.begin() + kMagic.size(), token.size(), token.begin());
    std::shared_ptr<UdpPeer> peer;
    {
      std::scoped_lock l(m_);
      auto it = expected_.find(token);
      if (it == expected_.end())
      {
        continue;
      }
      if (heard)
      {
        it->second.from = from;
      }
      peer = it->second.peer.lock();
    }
    if (peer)
    {
      peer->OnRegistered(from, heard);
    }
  }
}

std::shared_ptr<UdpPeer> UdpEndpoint::PeerAt(const net::Address& from)
{
  std::scoped_lock l(m_);
  auto it = std::ranges::find_if(expected_, [&](const auto& e) {
    return e.second.from && *e.second.from == from;
  });
  return it == expected_.end() ? nullptr : it->second.peer.lock();
}

void UdpPacketizer::Start(Msg type, uint32_t id, ByteView head, ByteView body)
{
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
ByteView UdpPacketizer::Next()
{
  if (block_ >= layout_.blocks)
  {
    return {};
  }
  if (index_ == 0)
  {
    k_ = layout_.BlockData(block_);
    m_ = fec::ParityCount(k_, overhead_);
    parity_length_ = layout_.ParityLength(block_);
  }
  FixedBytes<kHeader> header;
  header.U8(type_)
      .U32(id_)
      .U32(static_cast<uint32_t>(layout_.length))
      .U16(static_cast<uint16_t>(block_))
      .U8(static_cast<uint8_t>(index_))
      .U8(static_cast<uint8_t>(m_));
  uint8_t* plain = datagram_.data() + kUdpSeqSize;
  uint8_t* shard = std::ranges::copy(header, plain).out;
  size_t len = 0;
  if (index_ < k_)
  {
    size_t g = layout_.BlockStart(block_) + index_;
    len = layout_.ShardLength(g);
    CopyJoined(head_, body_, g * kUdpChunk, len, shard);
    // The block's first shard is its longest: it sets the whole parity.
    auto fold = index_ == 0 ? fec::MulTo : fec::MulAdd;
    for (size_t j = 0; j < m_; ++j)
    {
      fold(parity_[j].data(), shard, len, fec::Coefficient(k_, j, index_));
    }
  }
  else
  {
    len = parity_length_;
    std::copy_n(parity_[index_ - k_].data(), len, shard);
  }
  if (++index_ == k_ + m_)
  {
    index_ = 0;
    ++block_;
  }
  uint64_t seq = WriteSeq();
  aead_.Seal(plain, kHeader + len, plain, seq);
  return {datagram_.data(), kUdpSeqSize + kHeader + len + crypto::kTagSize};
}

ByteView UdpPacketizer::Ping()
{
  uint64_t seq = WriteSeq();
  uint8_t* sealed = datagram_.data() + kUdpSeqSize;
  aead_.Seal(sealed, 0, sealed, seq);
  return {datagram_.data(), kUdpSeqSize + crypto::kTagSize};
}

uint64_t UdpPacketizer::WriteSeq()
{
  uint64_t seq = seq_++;
  StoreBig(datagram_.data(), seq);
  return seq;
}

}  // namespace spanly
