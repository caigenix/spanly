// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/fec.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <memory>
#include <random>
#include <vector>

namespace spanly::fec
{
namespace
{

/// The same noise on every run, so a failure can be reproduced.
std::mt19937 Repeatable(uint32_t seed)
{
  return std::mt19937(seed);
}

using Shards = std::vector<std::vector<uint8_t>>;

std::vector<uint8_t*> Pointers(Shards& shards)
{
  std::vector<uint8_t*> ptrs(shards.size());
  std::ranges::transform(shards, ptrs.begin(),
                         [](auto& s) { return s.data(); });
  return ptrs;
}

/// A block's k data shards then m parity shards, `length` bytes each.
Shards Encode(const Shards& data, size_t m, size_t length)
{
  size_t k = data.size();
  Shards all = data;
  for (auto& d : all)
  {
    d.resize(length);
  }
  for (size_t j = 0; j < m; ++j)
  {
    std::vector<uint8_t> p(length);
    for (size_t i = 0; i < k; ++i)
    {
      MulAdd(p.data(), all[i].data(), length, Coefficient(k, j, i));
    }
    all.push_back(p);
  }
  return all;
}

TEST(FecTest, FieldInverts)
{
  for (unsigned a = 1; a < 256; ++a)
  {
    EXPECT_EQ(Mul(static_cast<uint8_t>(a), Inv(static_cast<uint8_t>(a))), 1);
  }
  EXPECT_EQ(Mul(2, 0x80), 0x1D);  // the polynomial 0x11D
}

// The vector code must give exactly the plain code's bytes: for every
// constant, for lengths around the vector widths, adding and setting.
TEST(FecTest, VectorsMatchThePlainCode)
{
  std::mt19937 rng = Repeatable(5);
  std::vector<uint8_t> src(1200);
  std::vector<uint8_t> start(1200);
  std::ranges::generate(src, [&] { return static_cast<uint8_t>(rng()); });
  std::ranges::generate(start, [&] { return static_cast<uint8_t>(rng()); });
  for (Simd simd : {Simd::kSsse3, Simd::kAvx2, Simd::kNeon})
  {
    if (!Supported(simd))
    {
      continue;
    }
    for (size_t n : {0U, 1U, 15U, 16U, 17U, 31U, 32U, 33U, 63U, 1150U})
    {
      for (unsigned c = 0; c < 256; ++c)
      {
        for (bool add : {false, true})
        {
          std::vector<uint8_t> want = start;
          std::vector<uint8_t> got = start;
          MulRegion(Simd::kNone, want.data(), src.data(), n,
                    static_cast<uint8_t>(c), add);
          MulRegion(simd, got.data(), src.data(), n, static_cast<uint8_t>(c),
                    add);
          ASSERT_EQ(got, want) << "simd " << static_cast<int>(simd) << " n "
                               << n << " c " << c << " add " << add;
        }
      }
    }
  }
}

TEST(FecTest, PlainCodeMultiplies)
{
  std::vector<uint8_t> src(256);
  std::vector<uint8_t> dst(256, 7);
  std::ranges::generate(
      src, [n = 0U]() mutable { return static_cast<uint8_t>(n++); });
  for (unsigned c = 0; c < 256; ++c)
  {
    MulRegion(Simd::kNone, dst.data(), src.data(), src.size(),
              static_cast<uint8_t>(c), false);
    for (unsigned v = 0; v < 256; ++v)
    {
      ASSERT_EQ(dst[v], Mul(static_cast<uint8_t>(c), static_cast<uint8_t>(v)));
    }
  }
}

TEST(FecTest, MulToSetsWhatMulAddAdds)
{
  std::vector<uint8_t> src(300);
  std::vector<uint8_t> set(300, 0xAA);
  std::vector<uint8_t> added(300, 0);
  std::ranges::generate(
      src, [n = 0U]() mutable { return static_cast<uint8_t>(37U * n++); });
  MulTo(set.data(), src.data(), src.size(), 0x53);
  MulAdd(added.data(), src.data(), src.size(), 0x53);
  EXPECT_EQ(set, added);
}

// The same bytes are checked by FecTest.kt and FecTests.swift: all three must
// make the same parity, or the device rebuilds garbage.
TEST(FecTest, MatchesTheAppsParity)
{
  Shards data(3, std::vector<uint8_t>(4));
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t x = 0; x < 4; ++x)
    {
      data[i][x] = static_cast<uint8_t>((i * 31) + (x * 7) + 1);
    }
  }
  Shards all = Encode(data, 2, 4);
  EXPECT_EQ(all[3], (std::vector<uint8_t>{0xdb, 0x28, 0x5f, 0x39}));
  EXPECT_EQ(all[4], (std::vector<uint8_t>{0x9a, 0xe3, 0xa4, 0x9c}));
}

TEST(FecTest, RebuildsAnyLostShardsUpToTheParity)
{
  std::mt19937 rng = Repeatable(7);
  for (size_t k : {1U, 2U, 5U, 17U, 64U})
  {
    for (size_t m : {1U, 3U, 10U})
    {
      Shards data(k, std::vector<uint8_t>(33));
      for (auto& d : data)
      {
        std::ranges::generate(d, [&] { return static_cast<uint8_t>(rng()); });
      }
      data.back().resize(20);  // a short last shard, padded with zeros
      for (int round = 0; round < 20; ++round)
      {
        Shards got = Encode(data, m, 33);
        std::vector<char> present(k + m, 1);
        std::vector<size_t> order(k + m);
        for (size_t x = 0; x < order.size(); ++x)
        {
          order[x] = x;
        }
        std::ranges::shuffle(order, rng);
        size_t lose = rng() % (m + 1);
        for (size_t x = 0; x < lose; ++x)
        {
          present[order[x]] = 0;
          std::ranges::fill(got[order[x]], uint8_t{0xEE});
        }
        std::vector<uint8_t*> ptrs = Pointers(got);
        // NOLINTNEXTLINE(modernize-avoid-c-arrays): vector<bool> has no bools
        std::unique_ptr<bool[]> flags(new bool[k + m]);
        std::ranges::transform(present, flags.get(),
                               [](char c) { return c != 0; });
        bool ok =
            Recover(ptrs, std::span<const bool>(flags.get(), k + m), k, 33);
        ASSERT_TRUE(ok) << "k=" << k << " m=" << m << " lost " << lose;
        for (size_t i = 0; i < k; ++i)
        {
          std::vector<uint8_t> want = data[i];
          want.resize(33);
          ASSERT_EQ(got[i], want) << "k=" << k << " m=" << m << " i=" << i;
        }
      }
    }
  }
}

TEST(FecTest, GivesUpWhenTooMuchIsLost)
{
  Shards data(4, std::vector<uint8_t>(8, 1));
  Shards got = Encode(data, 2, 8);
  std::vector<uint8_t*> ptrs = Pointers(got);
  std::array present = {false, false, false, true, true, true};
  EXPECT_FALSE(Recover(ptrs, present, 4, 8));
}

TEST(FecTest, LaysMessagesOutInEvenBlocks)
{
  Layout one(3000, 1150);
  EXPECT_EQ(one.shards, 3U);
  EXPECT_EQ(one.blocks, 1U);
  EXPECT_EQ(one.ShardLength(2), 700U);

  Layout big(size_t{150} * 1150, 1150);  // 150 shards: blocks of 50
  EXPECT_EQ(big.blocks, 3U);
  EXPECT_EQ(big.BlockData(0), 50U);
  EXPECT_EQ(big.BlockStart(2), 100U);

  Layout odd(size_t{65} * 1150, 1150);  // 65 shards: 33 and 32
  EXPECT_EQ(odd.blocks, 2U);
  EXPECT_EQ(odd.BlockData(0), 33U);
  EXPECT_EQ(odd.BlockData(1), 32U);
  EXPECT_EQ(odd.BlockStart(1), 33U);
  EXPECT_EQ(odd.ParityLength(1), 1150U);

  EXPECT_EQ(Layout(0, 1150).shards, 1U);
}

TEST(FecTest, CountsParityFromTheOverhead)
{
  EXPECT_EQ(ParityCount(1, kBaseOverhead), 1U);
  EXPECT_EQ(ParityCount(20, kBaseOverhead), 3U);
  EXPECT_EQ(ParityCount(64, kBaseOverhead), 10U);
  EXPECT_EQ(ParityCount(64, kMaxOverhead), kMaxParity);
}

TEST(FecTest, RaisesTheOverheadOnLossAndEasesBack)
{
  using std::chrono::seconds;
  FecOverhead o;
  FecOverhead::Clock::time_point t{seconds(100)};
  EXPECT_DOUBLE_EQ(o.Current(t), kBaseOverhead);
  o.OnLoss(t);
  o.OnLoss(t);
  EXPECT_NEAR(o.Current(t), 0.35, 1e-9);
  for (int x = 0; x < 5; ++x)
  {
    o.OnLoss(t);
  }
  EXPECT_DOUBLE_EQ(o.Current(t), kMaxOverhead);
  EXPECT_NEAR(o.Current(t + seconds(3)), 0.475, 1e-9);
  EXPECT_NEAR(o.Current(t + seconds(4)), 0.45, 1e-9);
  EXPECT_DOUBLE_EQ(o.Current(t + seconds(100)), kBaseOverhead);
}

}  // namespace
}  // namespace spanly::fec
