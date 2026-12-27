// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/crypto.hpp"

#include <gtest/gtest.h>

#include <string>

#include "core/link/udp_video.hpp"

namespace spanly
{
namespace
{

// The same vectors are checked by the Android app (SecureChannelTest).
void Vectors(Bytes& secret, crypto::SessionNonce& cn, crypto::SessionNonce& sn)
{
  for (uint8_t i = 1; i <= 32; ++i)
  {
    secret.push_back(i);
  }
  for (uint8_t i = 0; i < 16; ++i)
  {
    cn[i] = 0xA0 + i;
    sn[i] = 0xB0 + i;
  }
}

TEST(CryptoTest, DerivesTheSameKeysAsTheDevice)
{
  Bytes secret;
  crypto::SessionNonce cn{};
  crypto::SessionNonce sn{};
  Vectors(secret, cn, sn);
  auto keys = crypto::ServerKeys(secret, cn, sn);
  EXPECT_EQ(ToHex(keys.receive),
            "7b00117bc521fd6b60ab168938a85eb36ed13daf2412cf3e81de7430c27ebf00");
  EXPECT_EQ(ToHex(keys.send),
            "870ed19deb24707f0404ce34e8bb337eaeca4c7422884fe35faa23d1b05cbb57");
}

TEST(CryptoTest, SealsLikeTheDevice)
{
  Bytes secret;
  crypto::SessionNonce cn{};
  crypto::SessionNonce sn{};
  Vectors(secret, cn, sn);
  auto keys = crypto::ServerKeys(secret, cn, sn);
  std::string text = "hello tablet";
  Bytes sealed = crypto::Seal(Bytes(text.begin(), text.end()), keys.send, 5);
  EXPECT_EQ(ToHex(sealed),
            "0abf9ce6e9fcb34d91cbf7019062ffe0b45bd93794ff6d3b1b1b9eb8");
}

TEST(CryptoTest, RoundTripsAndRejectsTampering)
{
  crypto::Key key{};
  crypto::RandomBytes(key.data(), key.size());
  Bytes plain{1, 2, 3, 4, 5};
  Bytes sealed = crypto::Seal(plain, key, 7);
  EXPECT_EQ(crypto::Open(sealed, key, 7), plain);
  EXPECT_FALSE(crypto::Open(sealed, key, 8).has_value());  // wrong counter
  sealed[0] ^= 1;
  EXPECT_FALSE(crypto::Open(sealed, key, 7).has_value());
}

TEST(CryptoTest, AeadSealsAsSealDoesAlsoInPlace)
{
  crypto::Key key{};
  crypto::RandomBytes(key.data(), key.size());
  Bytes plain(100);
  for (size_t i = 0; i < plain.size(); ++i)
  {
    plain[i] = static_cast<uint8_t>(i);
  }
  crypto::Aead aead(key);
  for (uint64_t counter : {0U, 1U, 7U})
  {
    Bytes expected = crypto::Seal(plain, key, counter);
    Bytes out(plain.size() + crypto::kTagSize);
    aead.Seal(plain.data(), plain.size(), out.data(), counter);
    EXPECT_EQ(out, expected);
    Bytes in_place = plain;
    in_place.resize(plain.size() + crypto::kTagSize);
    aead.Seal(in_place.data(), plain.size(), in_place.data(), counter);
    EXPECT_EQ(in_place, expected);
  }
}

TEST(UdpPacketizerTest, PacketizesVideoIntoSealedDatagrams)
{
  crypto::Key key{};
  crypto::RandomBytes(key.data(), key.size());
  UdpPacketizer p(key);
  Bytes payload(3000);
  for (size_t i = 0; i < payload.size(); ++i)
  {
    payload[i] = static_cast<uint8_t>(i);
  }
  // The payload comes in two pieces (a frame's header, then its picture),
  // split anywhere: at a datagram's edge, inside one, or not at all.
  uint64_t expected_seq = 1;
  for (size_t split : {0U, 5U, 1150U, 1500U, 3000U})
  {
    p.Start(Msg::kFrame, 42, ByteView(payload).first(split),
            ByteView(payload).subspan(split));
    Bytes joined;
    size_t i = 0;
    // As pointers: gtest would print a uint8_t* as a string.
    const void* memory = nullptr;
    for (ByteView d = p.Next(); !d.empty(); d = p.Next(), ++i)
    {
      if (!memory)
      {
        memory = d.data();
      }
      // Every datagram in the same memory.
      EXPECT_EQ(static_cast<const void*>(d.data()), memory);
      EXPECT_LE(d.size(), 1200U);
      uint64_t seq = 0;
      for (int b = 0; b < 8; ++b)
      {
        seq = (seq << 8U) | d[static_cast<size_t>(b)];
      }
      EXPECT_EQ(seq, expected_seq++);
      auto plain = crypto::Open(d.subspan(8), key, seq);
      ASSERT_TRUE(plain.has_value());
      EXPECT_EQ((*plain)[0], static_cast<uint8_t>(Msg::kFrame));
      EXPECT_EQ(U32At(*plain, 1), 42U);
      EXPECT_EQ(U32At(*plain, 5), payload.size());
      EXPECT_EQ((*plain)[9], 0U);  // one block
      EXPECT_EQ((*plain)[10], 0U);
      EXPECT_EQ((*plain)[11], i);
      EXPECT_EQ((*plain)[12], 1U);  // parity count
      // Three data shards, then one parity shard.
      if (i < 3)
      {
        joined.insert(joined.end(), plain->begin() + UdpPacketizer::kHeader,
                      plain->end());
      }
    }
    EXPECT_EQ(i, 4U) << "split at " << split;
    EXPECT_EQ(joined, payload) << "split at " << split;
  }
}

}  // namespace
}  // namespace spanly
