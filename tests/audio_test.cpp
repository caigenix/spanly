// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>
#include <numeric>
#include <vector>

#include "core/link/udp_video.hpp"
#include "core/media/audio_codec.hpp"
#include "core/protocol/protocol.hpp"
#include "core/security/crypto.hpp"

namespace spanly
{
namespace
{

/// `ms` of a 1 kHz tone at half scale, left and right alike, as AUDIO's PCM.
Bytes Tone(int ms)
{
  const size_t samples =
      static_cast<size_t>(kAudioRate) / 1000 * static_cast<size_t>(ms);
  std::vector<int16_t> pcm(samples * 2);
  for (size_t i = 0; i < samples; ++i)
  {
    double t = static_cast<double>(i) / kAudioRate;
    auto s =
        static_cast<int16_t>(16384 * std::sin(2 * std::numbers::pi * 1000 * t));
    pcm[2 * i] = pcm[2 * i + 1] = s;
  }
  Bytes bytes(pcm.size() * 2);
  std::memcpy(bytes.data(), pcm.data(), bytes.size());
  return bytes;
}

/// Pushes `pcm` in uneven chunks, as capture hands it over.
std::vector<Bytes> Encode(AudioEncoder& encoder, const Bytes& pcm)
{
  std::vector<Bytes> packets;
  size_t at = 0;
  for (size_t chunk = 700; at < pcm.size(); chunk = chunk == 700 ? 2048 : 700)
  {
    size_t n = std::min(chunk, pcm.size() - at);
    encoder.Push(ByteView(pcm).subspan(at, n),
                 [&](ByteView p) { packets.emplace_back(p.begin(), p.end()); });
    at += n;
  }
  return packets;
}

double Rms(ByteView pcm)
{
  double sum = 0;
  size_t n = pcm.size() / 2;
  for (size_t i = 0; i < n; ++i)
  {
    int16_t s = 0;
    std::memcpy(&s, pcm.data() + (2 * i), 2);
    sum += static_cast<double>(s) * s;
  }
  return n > 0 ? std::sqrt(sum / static_cast<double>(n)) : 0;
}

TEST(AudioCodecTest, OnePacketPerTenMilliseconds)
{
  AudioEncoder encoder;
  auto packets = Encode(encoder, Tone(1000));
  ASSERT_EQ(packets.size(), 100U);
  size_t bytes = 0;
  for (const Bytes& p : packets)
  {
    EXPECT_TRUE(PlausibleToViewer(static_cast<uint8_t>(Msg::kAudio), p.size()))
        << p.size();
    bytes += p.size();
  }
  // About 128 kbit/s, against 1536 for the PCM.
  EXPECT_LE(bytes * 8, 150'000U);
  EXPECT_GE(bytes * 8, 60'000U);
}

TEST(AudioCodecTest, AudioIsOnePacketLong)
{
  auto audio = static_cast<uint8_t>(Msg::kAudio);
  EXPECT_FALSE(PlausibleToViewer(audio, 0));
  EXPECT_TRUE(PlausibleToViewer(audio, 1));
  EXPECT_TRUE(PlausibleToViewer(audio, kMaxAudioPacket));
  EXPECT_FALSE(PlausibleToViewer(audio, kMaxAudioPacket + 1));
}

TEST(AudioCodecTest, SilenceCostsLittle)
{
  AudioEncoder encoder;
  auto packets = Encode(encoder, Bytes(kAudioFrameBytes * 100, 0));
  ASSERT_EQ(packets.size(), 100U);
  size_t bytes = std::accumulate(
      packets.begin(), packets.end(), size_t{0},
      [](size_t sum, const Bytes& p) { return sum + p.size(); });
  EXPECT_LT(bytes, 1000U);
}

TEST(AudioCodecTest, DecodesWhatWasEncoded)
{
  AudioEncoder encoder;
  AudioDecoder decoder;
  const Bytes tone = Tone(500);
  auto packets = Encode(encoder, tone);
  Bytes out;
  for (const Bytes& p : packets)
  {
    ByteView pcm = decoder.Decode(p);
    ASSERT_EQ(pcm.size(), kAudioFrameBytes);
    out.insert(out.end(), pcm.begin(), pcm.end());
  }
  // Past the first frames (the encoder's look-ahead), as loud as the tone.
  ByteView steady = ByteView(out).subspan(kAudioFrameBytes * 5);
  EXPECT_NEAR(Rms(steady), Rms(tone), Rms(tone) * 0.1);
  EXPECT_TRUE(decoder.Decode(Bytes{}).empty());
}

TEST(AudioCodecTest, ConcealsALostPacket)
{
  AudioEncoder encoder;
  AudioDecoder decoder;
  auto packets = Encode(encoder, Tone(200));
  for (size_t i = 0; i < 10; ++i)
  {
    decoder.Decode(packets[i]);
  }
  ByteView made_up = decoder.Conceal();
  ASSERT_EQ(made_up.size(), kAudioFrameBytes);
  EXPECT_GT(Rms(made_up), 1000);  // carries the tone on, not silence
  EXPECT_EQ(decoder.Decode(packets[11]).size(), kAudioFrameBytes);
}

/// Over UDP each packet is a message of its own: one data datagram and its
/// parity, a copy, with sequence numbers apart from the video's.
TEST(AudioCodecTest, AUdpPacketIsADatagramAndItsCopy)
{
  crypto::Key key{};
  key[0] = 9;
  UdpPacketizer packetizer(key, uint64_t{1} << 63U);
  const Bytes packet(160, 0x42);
  packetizer.Start(Msg::kAudio, 7, packet);
  std::vector<Bytes> plain;
  for (ByteView d = packetizer.Next(); !d.empty(); d = packetizer.Next())
  {
    uint64_t seq = 0;
    for (size_t b = 0; b < 8; ++b)
    {
      seq = (seq << 8U) | d[b];
    }
    EXPECT_EQ(seq >> 63U, 1U);
    auto opened = crypto::Open(d.subspan(8), key, seq);
    ASSERT_TRUE(opened);
    plain.push_back(*opened);
  }
  ASSERT_EQ(plain.size(), 2U);
  for (size_t i = 0; i < 2; ++i)
  {
    const Bytes& p = plain[i];
    EXPECT_EQ(p[0], static_cast<uint8_t>(Msg::kAudio));
    EXPECT_EQ(U32At(p, 1), 7U);
    EXPECT_EQ(U32At(p, 5), packet.size());
    EXPECT_EQ(p[11], i);  // index: the data, then the parity
    EXPECT_EQ(p[12], 1);  // one parity datagram
    EXPECT_EQ(Bytes(p.begin() + UdpPacketizer::kHeader, p.end()), packet);
  }
}

}  // namespace
}  // namespace spanly
