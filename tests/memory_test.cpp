// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The types that keep what they hold in the object itself, instead of on the
// heap.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

#include "core/inplace_vector.hpp"
#include "core/media/pcm_queue.hpp"
#include "core/protocol/hid.hpp"
#include "core/protocol/remote_key.hpp"
#include "core/ring.hpp"
#include "core/utf8.hpp"
#include "tests/bytes.hpp"

namespace spanly
{

namespace
{

ByteView AsBytes(const std::vector<int16_t>& samples)
{
  return {reinterpret_cast<const uint8_t*>(samples.data()),
          samples.size() * sizeof(int16_t)};
}

}  // namespace

TEST(InplaceVectorTest, HoldsUpToItsCapacity)
{
  InplaceVector<int, 3> v;
  EXPECT_TRUE(v.empty());
  v.push_back(1);
  v.Append(std::array{2, 3});
  EXPECT_EQ(v.size(), 3U);
  EXPECT_EQ(v[2], 3);
  v.clear();
  EXPECT_TRUE(v.empty());
}

TEST(RingTest, TheOldestMakesRoom)
{
  Ring<int, 3> r;
  for (int i = 1; i <= 5; ++i)
  {
    r.Push(i);
  }
  EXPECT_EQ(r.size(), 3U);
  EXPECT_EQ(r.Front(), 3);
  r.Pop();
  EXPECT_EQ(r.Front(), 4);
  r.Push(6);
  r.Pop();
  r.Pop();
  EXPECT_EQ(r.Front(), 6);
  r.Clear();
  EXPECT_TRUE(r.empty());
}

TEST(KeySetTest, EachKeyIsDownOnce)
{
  hid::KeySet keys;
  EXPECT_TRUE(keys.Add(hid::kRightGui));
  EXPECT_FALSE(keys.Add(hid::kRightGui));  // repeated while held
  EXPECT_TRUE(keys.Add(4));
  EXPECT_TRUE(keys.Contains(4));
  EXPECT_FALSE(keys.Remove(5));
  EXPECT_FALSE(keys.Add(0xFFFF));  // no such key
  EXPECT_FALSE(keys.Contains(0xFFFF));
  std::vector<uint16_t> held;
  keys.ForEach([&](uint16_t usage) {
    held.push_back(usage);
    keys.Remove(usage);
  });
  EXPECT_EQ(held, (std::vector<uint16_t>{4, hid::kRightGui}));
  EXPECT_FALSE(keys.Contains(4));
}

/// The samples from [next] on, one more each: what comes out as it went in.
static std::vector<int16_t> Rising(size_t n, int16_t& next)
{
  std::vector<int16_t> samples(n);
  std::ranges::generate(samples, [&next] { return next++; });
  return samples;
}

TEST(PcmQueueTest, KeepsTheOrderAroundTheRing)
{
  auto queue = std::make_unique<PcmQueue>(2);  // too large for a stack
  int16_t next = 0;
  int16_t expected = 0;
  std::array<int16_t, 960> out{};
  // Many times round, now and then with some left for later.
  for (int i = 0; i < 400; ++i)
  {
    std::vector<int16_t> in = Rising(960, next);
    queue->Push(AsBytes(in));
    std::span got(out.data(),
                  queue->Pop(out.data(), i % 10 == 0 ? 480 : out.size()));
    ASSERT_TRUE(std::ranges::equal(got, Rising(got.size(), expected)));
    if (i % 10 == 9)  // catches up
    {
      got = got.first(queue->Pop(out.data(), 480));
      ASSERT_TRUE(std::ranges::equal(got, Rising(got.size(), expected)));
    }
  }
}

TEST(PcmQueueTest, DropsRatherThanDrifts)
{
  auto queue = std::make_unique<PcmQueue>(1);  // too large for a stack
  std::vector<int16_t> ten_ms(480, 1);
  for (int i = 0; i < 100; ++i)
  {
    queue->Push(AsBytes(ten_ms));
  }
  // 150 ms, and the message that went past it.
  EXPECT_EQ(queue->Frames(), 480U * 16);
  std::array<int16_t, 480> out{};
  EXPECT_EQ(queue->Pop(out.data(), out.size()), out.size());
  EXPECT_EQ(queue->Frames(), 480U * 15);
}

TEST(Utf8Test, TakesACharacterAtATime)
{
  std::string_view text = "a\u00e9\u20ac\U0001F600";
  EXPECT_EQ(NextCodePoint(text), 'a');
  EXPECT_EQ(NextCodePoint(text), 0xE9U);
  EXPECT_EQ(NextCodePoint(text), 0x20ACU);
  EXPECT_EQ(NextCodePoint(text), 0x1F600U);
  EXPECT_TRUE(text.empty());
  text = std::string_view("\u20ac").substr(0, 2);  // cut short
  NextCodePoint(text);
  EXPECT_TRUE(text.empty());
}

TEST(RemoteKeyTest, EncodesEachKind)
{
  EXPECT_EQ(ToBytes(remote_key::AndroidKey(remote_key::kForwardDelete)),
            (Bytes{1, 0, 112}));
  EXPECT_EQ(ToBytes(remote_key::Global(remote_key::Action::kRecents)),
            (Bytes{2, 3}));
  EXPECT_EQ(ToBytes(remote_key::Text("hi")), (Bytes{0, 'h', 'i'}));
  EXPECT_TRUE(remote_key::IsControl('\r'));
  EXPECT_FALSE(remote_key::IsControl(' '));
}

}  // namespace spanly
