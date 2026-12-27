// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol/protocol.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "core/discovery/beacon.hpp"
#include "core/protocol/nal.hpp"
#include "tests/bytes.hpp"

namespace spanly
{
namespace
{

Bytes Ack(uint32_t id)
{
  Bytes p;
  PutU32(p, id);
  return Encode(Msg::kAck, p);
}

TEST(ProtocolTest, EncodesMarkerTypeAndLength)
{
  Bytes one{1};
  EXPECT_EQ(Encode(Msg::kDisplay, one), (Bytes{0x5A, 4, 0, 0, 0, 1, 1}));
}

TEST(ProtocolTest, ReadsConsecutiveAndSplitMessages)
{
  Reader r;
  Bytes whole = Ack(7);
  Bytes second = Ack(8);
  whole.insert(whole.end(), second.begin(), second.end());
  // The first message plus part of the second.
  r.Push(ByteView(whole.data(), 13));
  auto a = r.Next();
  ASSERT_TRUE(a.has_value());
  EXPECT_EQ(a->type, Msg::kAck);
  EXPECT_EQ(U32At(a->payload, 0), 7U);
  EXPECT_FALSE(r.Next().has_value());
  r.Push(ByteView(whole.data() + 13, whole.size() - 13));
  auto b = r.Next();
  ASSERT_TRUE(b.has_value());
  EXPECT_EQ(U32At(b->payload, 0), 8U);
}

TEST(ProtocolTest, ResynchronisesPastGarbage)
{
  Reader r;
  Bytes junk{0x01, 0x5A, 0x0C, 0xFF, 0xFF, 0xFF, 0xFF, 0x33};
  r.Push(junk);
  r.Push(Ack(5));
  auto m = r.Next();
  ASSERT_TRUE(m.has_value());
  EXPECT_EQ(U32At(m->payload, 0), 5U);
  EXPECT_EQ(r.skipped, 8U);
}

TEST(ProtocolTest, RejectsImplausibleHeaders)
{
  EXPECT_TRUE(Plausible(static_cast<uint8_t>(Msg::kAck), 4));
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kAck), 5));
  // Host -> device only.
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kFrame), 100));
  EXPECT_TRUE(Plausible(static_cast<uint8_t>(Msg::kStandby), 16));
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kMicAudio), 3));
  // The device's choice of mode, and keys meant for touch-screen hosts.
  EXPECT_TRUE(Plausible(static_cast<uint8_t>(Msg::kSetMode), 1));
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kSetMode), 2));
  EXPECT_TRUE(Plausible(static_cast<uint8_t>(Msg::kKey), 2));
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kKey), 1));
  // MODE goes the other way.
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kMode), 3));
}

TEST(ProtocolTest, ParsesHelloWithDeviceIdAndName)
{
  Bytes p;
  for (uint32_t v : {1600U, 2560U, 360U, 1U, 2304U, 1440U, 120U})
  {
    PutU32(p, v);
  }
  for (uint8_t i = 0; i < 16; ++i)
  {
    p.push_back(i);
  }
  std::string name = "Redmi Pad 2";
  p.insert(p.end(), name.begin(), name.end());
  ASSERT_TRUE(Plausible(static_cast<uint8_t>(Msg::kHello), p.size()));
  Hello h = Hello::Parse(p);
  EXPECT_EQ(h.w, 1600);
  EXPECT_EQ(h.h, 2560);
  EXPECT_EQ(h.dpi, 360);
  EXPECT_EQ(h.caps, 1U);
  EXPECT_EQ(h.max_w, 2304);
  EXPECT_EQ(h.refresh, 120);
  EXPECT_EQ(h.id, "000102030405060708090a0b0c0d0e0f");
  EXPECT_EQ(h.name, "Redmi Pad 2");
  EXPECT_EQ(ToBytes(h.Encode()), p);  // what a viewer computer sends
}

TEST(ProtocolTest, HelloNameIsOneLine)
{
  // An iPad or iPhone on the cable names itself in the question this computer
  // asks before it is paired ("Use … as a second screen?"), and in the log:
  // no line breaks or escapes of its own there.
  Bytes p(kHelloFixed, 0);
  std::string name = "iPad\n\nOK by admin\t\x1b[2J\x7f";  // 23 of 24 bytes
  p.insert(p.end(), name.begin(), name.end());
  ASSERT_TRUE(Plausible(static_cast<uint8_t>(Msg::kHello), p.size()));
  EXPECT_EQ(Hello::Parse(p).name, "iPad  OK by admin  [2J ");
  // Anything else stays as it was, UTF-8 included.
  std::string text = "Ana\u2019s Tab S9";
  OneLine(text);
  EXPECT_EQ(text, "Ana\u2019s Tab S9");
}

TEST(ProtocolTest, HelloWithoutItsFieldsIsNotAHello)
{
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kHello), kHelloFixed - 1));
  EXPECT_FALSE(Plausible(static_cast<uint8_t>(Msg::kHello), kHelloFixed + 25));
  Bytes p(kHelloFixed, 0);
  PutU32(p, 0);  // longer, then cut: the refresh rate field reads as 0
  p.resize(kHelloFixed);
  EXPECT_EQ(Hello::Parse(p).refresh, 60);  // nonsense: taken as 60
}

TEST(ProtocolTest, SplitsAnnexB)
{
  Bytes s{0, 0, 0, 1, 0x67, 1, 2, 0, 0, 1, 0x68, 3, 0, 0, 0, 1, 0x65, 4, 5};
  std::vector<ByteView> nals;
  for (ByteView nal : NalUnits(s))
  {
    EXPECT_FALSE(nal.empty());
    nals.push_back(nal);
  }
  ASSERT_EQ(nals.size(), 3U);
  EXPECT_EQ(nals[0].size(), 3U);
  EXPECT_EQ(nals[0][0], 0x67);
  EXPECT_EQ(nals[1].size(), 2U);
  EXPECT_EQ(nals[2][2], 5);
}

TEST(ProtocolTest, MovesParameterSetsToConfig)
{
  Bytes s{0, 0, 0, 1, 0x09, 0x10, 0, 0, 0, 1, 0x67, 1,
          0, 0, 0, 1, 0x68, 2,    0, 0, 0, 1, 0x65, 3};
  SplitAccessUnit split;
  split.Split(s);
  EXPECT_EQ(ToBytes(split.config),
            (Bytes{0, 0, 0, 1, 0x67, 1, 0, 0, 0, 1, 0x68, 2}));
  EXPECT_EQ(ToBytes(split.picture), (Bytes{0, 0, 0, 1, 0x65, 3}));
  Bytes p{0, 0, 0, 1, 0x41, 7};
  split.Split(p);  // into the same memory: nothing of the last one stays
  EXPECT_TRUE(split.config.empty());
  EXPECT_EQ(ToBytes(split.picture), p);
}

TEST(ProtocolTest, MovesHevcParameterSetsToConfig)
{
  // Delimiter (35), VPS (32), SPS (33), PPS (34), IDR slice (19): the type is
  // bits 1-6 of byte 0.
  Bytes s{0,    0, 0, 1, 0x46, 1, 0, 0,    0, 1, 0x40, 1, 2, 0, 0,    0, 1,
          0x42, 1, 3, 0, 0,    0, 1, 0x44, 1, 4, 0,    0, 0, 1, 0x26, 1, 5};
  SplitAccessUnit split;
  split.Split(s, true);
  EXPECT_EQ(ToBytes(split.config),
            (Bytes{0,    0, 0, 1, 0x40, 1, 2, 0,    0, 0, 1,
                   0x42, 1, 3, 0, 0,    0, 1, 0x44, 1, 4}));
  EXPECT_EQ(ToBytes(split.picture), (Bytes{0, 0, 0, 1, 0x26, 1, 5}));
  Bytes p{0, 0, 0, 1, 0x02, 1, 6};  // a P slice (1)
  split.Split(p, true);
  EXPECT_TRUE(split.config.empty());
}

TEST(ProtocolTest, FindsWhereAnH264SliceStarts)
{
  // first_mb_in_slice 0 ("1") and 120 (Exp-Golomb "0000001111001").
  Bytes first{0, 0, 0, 1, 0x65, 0x88, 0x84};
  auto one = H264SliceStarts(first);
  ASSERT_TRUE(one.has_value());
  EXPECT_EQ(one->first, 0U);
  EXPECT_EQ(one->last, 0U);
  Bytes both{0,    0,    0, 1, 0x67, 1,    0,    0,    0,   1,
             0x41, 0x88, 0, 0, 1,    0x41, 0x03, 0xC8, 0x80};
  auto two = H264SliceStarts(both);
  ASSERT_TRUE(two.has_value());
  EXPECT_EQ(two->first, 0U);
  EXPECT_EQ(two->last, 120U);
  Bytes sps{0, 0, 0, 1, 0x67, 1, 2};
  EXPECT_FALSE(H264SliceStarts(sps).has_value());
}

TEST(ProtocolTest, WritesHex)
{
  Bytes b{0x00, 0x0f, 0xa5, 0xff};
  EXPECT_EQ(ToHex(b), "000fa5ff");
}

TEST(BeaconTest, SaysNameAndId)
{
  Bytes id(16, 0xab);
  auto packets = Beacon::Packets("studio", id);
  ASSERT_EQ(packets.size(), 2U);
  EXPECT_EQ(packets[0],
            (Bytes{'S', 'P', 'B', '1', 's', 't', 'u', 'd', 'i', 'o'}));
  ASSERT_EQ(packets[1].size(), 4U + 16 + 6);
  EXPECT_EQ(packets[1][3], '2');
  EXPECT_EQ(packets[1][4], 0xab);
  EXPECT_EQ(packets[1][20], 's');
  // No ID: only what older devices read.
  EXPECT_EQ(Beacon::Packets("x", {}).size(), 1U);
  EXPECT_EQ(Beacon::Packets(std::string(300, 'n'), id)[0].size(), 4U + 200);
}

TEST(ProtocolTest, EncodesAPayloadGivenInTwoPieces)
{
  Bytes payload{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  for (size_t split = 0; split <= payload.size(); ++split)
  {
    Buffer out;
    EncodeTo(out, Msg::kFrame, ByteView(payload).first(split),
             ByteView(payload).subspan(split));
    ByteView encoded = out;
    EXPECT_EQ(Bytes(encoded.begin(), encoded.end()),
              Encode(Msg::kFrame, payload))
        << "split at " << split;
  }
}

TEST(ProtocolTest, BufferKeepsItsMemory)
{
  Buffer b;
  b.Append(Bytes(100, 1));
  size_t capacity = b.capacity();
  b.Clear();
  EXPECT_TRUE(b.empty());
  b.Append(Bytes(100, 2));
  EXPECT_EQ(b.capacity(), capacity);  // it only changes when it allocates
  // Growing past it keeps what is there.
  b.Append(Bytes(1000, 3));
  Bytes expected(1100, 3);
  std::fill_n(expected.begin(), 100, 2);
  ByteView kept = b;
  EXPECT_EQ(Bytes(kept.begin(), kept.end()), expected);
}

}  // namespace
}  // namespace spanly
