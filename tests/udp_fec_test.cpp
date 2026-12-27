// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <memory>
#include <random>
#include <vector>

#include "core/link/fec.hpp"
#include "core/link/udp_video.hpp"
#include "core/security/crypto.hpp"

namespace spanly
{
namespace
{

/// The same noise on every run, so a failure can be reproduced.
std::mt19937 Repeatable(uint32_t seed)
{
  return std::mt19937(seed);
}

struct Shard
{
  size_t index;
  size_t m;
  Bytes bytes;
};

/// What a device does: opens every datagram that arrived, rebuilds each
/// block's lost data from its parity, and joins the data back up.
std::optional<Bytes> Reassemble(const std::vector<Bytes>& datagrams,
                                const crypto::Key& key, size_t& length)
{
  std::map<size_t, std::vector<Shard>> blocks;
  for (const Bytes& d : datagrams)
  {
    uint64_t seq = 0;
    for (size_t b = 0; b < 8; ++b)
    {
      seq = (seq << 8U) | d[b];
    }
    auto plain = crypto::Open(ByteView(d).subspan(8), key, seq);
    if (!plain)
    {
      return std::nullopt;
    }
    length = U32At(*plain, 5);
    size_t block = (static_cast<size_t>((*plain)[9]) << 8U) | (*plain)[10];
    blocks[block].push_back(
        {(*plain)[11], (*plain)[12],
         Bytes(plain->begin() + UdpPacketizer::kHeader, plain->end())});
  }
  fec::Layout layout(length, kUdpChunk);
  Bytes out(length);
  for (size_t b = 0; b < layout.blocks; ++b)
  {
    auto& got = blocks[b];
    if (got.empty())
    {
      return std::nullopt;
    }
    size_t k = layout.BlockData(b);
    size_t m = got[0].m;
    size_t plen = layout.ParityLength(b);
    std::vector<Bytes> shards(k + m, Bytes(plen));
    // NOLINTNEXTLINE(modernize-avoid-c-arrays): vector<bool> has no bools
    std::unique_ptr<bool[]> present(new bool[k + m]());
    for (auto& s : got)
    {
      std::ranges::copy(s.bytes, shards[s.index].begin());
      present[s.index] = true;
    }
    std::vector<uint8_t*> ptrs(shards.size());
    std::ranges::transform(shards, ptrs.begin(),
                           [](auto& s) { return s.data(); });
    if (!fec::Recover(ptrs, std::span<const bool>(present.get(), k + m), k,
                      plen))
    {
      return std::nullopt;
    }
    for (size_t i = 0; i < k; ++i)
    {
      size_t g = layout.BlockStart(b) + i;
      std::copy_n(shards[i].begin(), layout.ShardLength(g),
                  out.begin() + static_cast<ptrdiff_t>(g * kUdpChunk));
    }
  }
  return out;
}

TEST(UdpFecTest, DeviceRebuildsLostDatagramsFromParity)
{
  crypto::Key key{};
  crypto::RandomBytes(key.data(), key.size());
  UdpPacketizer p(key);
  // 151 data shards: three blocks (51, 50, 50) of 8 parity shards each.
  Bytes payload((150 * kUdpChunk) + 300);
  std::mt19937 rng = Repeatable(3);
  std::ranges::generate(payload, [&] { return static_cast<uint8_t>(rng()); });
  const size_t split = 5;
  p.Start(Msg::kFrame, 9, ByteView(payload).first(split),
          ByteView(payload).subspan(split));
  std::vector<Bytes> sent;
  for (ByteView d = p.Next(); !d.empty(); d = p.Next())
  {
    EXPECT_LE(d.size(), 1200U);
    sent.emplace_back(d.begin(), d.end());
  }
  ASSERT_EQ(sent.size(), 151U + (3 * 8));

  size_t length = 0;
  auto all = Reassemble(sent, key, length);
  ASSERT_TRUE(all.has_value());
  EXPECT_EQ(*all, payload);

  // Lose 8 of each block's 58-59 datagrams: still whole.
  std::vector<Bytes> lossy;
  size_t at = 0;
  for (size_t k : {51U, 50U, 50U})
  {
    std::vector<size_t> order(k + 8);
    for (size_t x = 0; x < order.size(); ++x)
    {
      order[x] = x;
    }
    std::shuffle(order.begin(), order.end(), rng);
    std::vector<bool> lost(order.size());
    for (size_t x = 0; x < 8; ++x)
    {
      lost[order[x]] = true;
    }
    for (size_t x = 0; x < order.size(); ++x)
    {
      if (!lost[x])
      {
        lossy.push_back(sent[at + x]);
      }
    }
    at += order.size();
  }
  all = Reassemble(lossy, key, length);
  ASSERT_TRUE(all.has_value());
  EXPECT_EQ(*all, payload);

  // One more lost from the first block is too many: a keyframe is needed.
  lossy.erase(lossy.begin());
  EXPECT_FALSE(Reassemble(lossy, key, length).has_value());
}

TEST(UdpFecTest, SmallFramesGetOneParityDatagram)
{
  crypto::Key key{};
  UdpPacketizer p(key);
  p.SetOverhead(0.5);
  Bytes payload(700, 1);
  p.Start(Msg::kFrame, 1, payload);
  std::vector<Bytes> sent;
  for (ByteView d = p.Next(); !d.empty(); d = p.Next())
  {
    sent.emplace_back(d.begin(), d.end());
  }
  ASSERT_EQ(sent.size(), 2U);
  size_t length = 0;
  sent.erase(sent.begin());  // the data itself lost: the parity is a copy
  auto all = Reassemble(sent, key, length);
  ASSERT_TRUE(all.has_value());
  EXPECT_EQ(*all, payload);
}

}  // namespace
}  // namespace spanly
