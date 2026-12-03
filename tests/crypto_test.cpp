// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/crypto.hpp"

#include <gtest/gtest.h>

#include <string>

#include "core/udp_video.hpp"

namespace spanly {
namespace {

// The same vectors are checked by the Android app (SecureChannelTest).
void Vectors(Bytes& secret, Bytes& cn, Bytes& sn) {
  for (uint8_t i = 1; i <= 32; ++i) secret.push_back(i);
  for (uint8_t i = 0; i < 16; ++i) {
    cn.push_back(0xA0 + i);
    sn.push_back(0xB0 + i);
  }
}

TEST(CryptoTest, DerivesTheSameKeysAsTheTablet) {
  Bytes secret, cn, sn;
  Vectors(secret, cn, sn);
  auto keys = crypto::ServerKeys(secret, cn, sn);
  EXPECT_EQ(ToHex(keys.receive),
            "7b00117bc521fd6b60ab168938a85eb36ed13daf2412cf3e81de7430c27ebf00");
  EXPECT_EQ(ToHex(keys.send),
            "870ed19deb24707f0404ce34e8bb337eaeca4c7422884fe35faa23d1b05cbb57");
}

TEST(CryptoTest, SealsLikeTheTablet) {
  Bytes secret, cn, sn;
  Vectors(secret, cn, sn);
  auto keys = crypto::ServerKeys(secret, cn, sn);
  std::string text = "hello tablet";
  Bytes sealed = crypto::Seal(Bytes(text.begin(), text.end()), keys.send, 5);
  EXPECT_EQ(ToHex(sealed),
            "0abf9ce6e9fcb34d91cbf7019062ffe0b45bd93794ff6d3b1b1b9eb8");
}

TEST(CryptoTest, RoundTripsAndRejectsTampering) {
  crypto::Key key{};
  crypto::RandomBytes(key.data(), key.size());
  Bytes plain{1, 2, 3, 4, 5};
  Bytes sealed = crypto::Seal(plain, key, 7);
  EXPECT_EQ(crypto::Open(sealed, key, 7), plain);
  EXPECT_FALSE(crypto::Open(sealed, key, 8).has_value());  // wrong counter
  sealed[0] ^= 1;
  EXPECT_FALSE(crypto::Open(sealed, key, 7).has_value());
}

TEST(UdpPacketizerTest, PacketizesVideoIntoSealedDatagrams) {
  crypto::Key key{};
  crypto::RandomBytes(key.data(), key.size());
  UdpPacketizer p(key);
  Bytes payload(3000);
  for (size_t i = 0; i < payload.size(); ++i) {
    payload[i] = static_cast<uint8_t>(i);
  }
  auto datagrams = p.Packetize(static_cast<uint8_t>(Msg::kFrame), 42, payload);
  ASSERT_EQ(datagrams.size(), 3U);
  Bytes joined;
  for (size_t i = 0; i < datagrams.size(); ++i) {
    const Bytes& d = datagrams[i];
    EXPECT_LE(d.size(), 1200U);
    uint64_t seq = 0;
    for (int b = 0; b < 8; ++b) seq = (seq << 8U) | d[static_cast<size_t>(b)];
    auto plain = crypto::Open(ByteView(d.data() + 8, d.size() - 8), key, seq);
    ASSERT_TRUE(plain.has_value());
    EXPECT_EQ((*plain)[0], static_cast<uint8_t>(Msg::kFrame));
    EXPECT_EQ(U32At(*plain, 1), 42U);
    EXPECT_EQ(static_cast<size_t>((*plain)[5]) << 8U | (*plain)[6], i);
    EXPECT_EQ(static_cast<size_t>((*plain)[7]) << 8U | (*plain)[8], 3U);
    joined.insert(joined.end(), plain->begin() + 9, plain->end());
  }
  EXPECT_EQ(joined, payload);
}

}  // namespace
}  // namespace spanly
