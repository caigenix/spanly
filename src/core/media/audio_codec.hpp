// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_MEDIA_AUDIO_CODEC_HPP_
#define CORE_MEDIA_AUDIO_CODEC_HPP_
// The computer's sound as Opus (PROTOCOL.md, AUDIO): 48 kHz stereo in 10 ms
// frames, in Opus's restricted low-delay mode (CELT only, 2.5 ms look-ahead),
// at up to 128 kbit/s. One AUDIO message carries one frame's packet, so a lost
// datagram costs 10 ms of sound, which the decoder fills in.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>

#include "core/protocol/protocol.hpp"

struct OpusEncoder;
struct OpusDecoder;

namespace spanly
{

constexpr int kAudioRate = 48000;
constexpr int kAudioChannels = 2;
/// Samples per channel in one frame: 10 ms.
constexpr int kAudioFrameSamples = kAudioRate / 100;
/// One frame of 16-bit interleaved stereo PCM.
constexpr size_t kAudioFrameBytes =
    static_cast<size_t>(kAudioFrameSamples) * kAudioChannels * 2;
/// The largest packet Opus makes for one frame.
constexpr size_t kMaxAudioPacket = kMaxOpusPacket;
constexpr int kAudioBitrate = 128000;

/// Turns 48 kHz 16-bit little-endian interleaved stereo PCM, in chunks of any
/// size, into one Opus packet per 10 ms. One thread at a time.
class AudioEncoder
{
 public:
  AudioEncoder();
  ~AudioEncoder();
  AudioEncoder(const AudioEncoder&) = delete;
  AudioEncoder& operator=(const AudioEncoder&) = delete;

  /// Adds `pcm` (whole samples) and calls `packet` for each frame it
  /// completes; the packet is valid during the call.
  void Push(ByteView pcm, const std::function<void(ByteView)>& packet);

 private:
  struct Free
  {
    void operator()(OpusEncoder* e) const;
  };
  std::unique_ptr<OpusEncoder, Free> encoder_;
  std::array<int16_t, kAudioFrameBytes / 2> frame_{};
  size_t have_ = 0;  // bytes of frame_ filled
  std::array<uint8_t, kMaxAudioPacket> packet_{};
};

/// Turns Opus packets back into 48 kHz 16-bit interleaved stereo PCM.
class AudioDecoder
{
 public:
  AudioDecoder();
  ~AudioDecoder();
  AudioDecoder(const AudioDecoder&) = delete;
  AudioDecoder& operator=(const AudioDecoder&) = delete;

  /// The packet's PCM (empty if it isn't a valid packet), valid until the next
  /// call.
  ByteView Decode(ByteView packet);
  /// 10 ms in place of a lost packet, made up from the sound before it.
  ByteView Conceal();

 private:
  struct Free
  {
    void operator()(OpusDecoder* d) const;
  };
  std::unique_ptr<OpusDecoder, Free> decoder_;
  // Opus may put up to 120 ms in one packet: 12 frames of ours.
  static constexpr size_t kMaxPacketFrames = 12;
  std::array<int16_t, kMaxPacketFrames * kAudioFrameBytes / sizeof(int16_t)>
      pcm_{};
};

}  // namespace spanly

#endif  // CORE_MEDIA_AUDIO_CODEC_HPP_
