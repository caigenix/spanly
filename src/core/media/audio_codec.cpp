// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/media/audio_codec.hpp"

#include <opus/opus.h>

#include <algorithm>
#include <bit>
#include <cstring>
#include <stdexcept>

namespace spanly
{

// PCM on the wire is little-endian, as every computer Spanly runs on is.
static_assert(std::endian::native == std::endian::little);

void AudioEncoder::Free::operator()(OpusEncoder* e) const
{
  opus_encoder_destroy(e);
}

AudioEncoder::AudioEncoder()
{
  int error = OPUS_OK;
  encoder_.reset(opus_encoder_create(kAudioRate, kAudioChannels,
                                     OPUS_APPLICATION_RESTRICTED_LOWDELAY,
                                     &error));
  if (error != OPUS_OK || !encoder_)
  {
    throw std::runtime_error("Opus encoder");
  }
  opus_encoder_ctl(encoder_.get(), OPUS_SET_BITRATE(kAudioBitrate));
  opus_encoder_ctl(encoder_.get(), OPUS_SET_SIGNAL(OPUS_SIGNAL_MUSIC));
  // Variable rate: quiet moments and silence cost a few bytes.
  opus_encoder_ctl(encoder_.get(), OPUS_SET_VBR(1));
}

AudioEncoder::~AudioEncoder() = default;

void AudioEncoder::Push(ByteView pcm,
                        const std::function<void(ByteView)>& packet)
{
  auto* frame = reinterpret_cast<uint8_t*>(frame_.data());
  while (!pcm.empty())
  {
    size_t take = std::min(pcm.size(), kAudioFrameBytes - have_);
    std::memcpy(frame + have_, pcm.data(), take);
    have_ += take;
    pcm = pcm.subspan(take);
    if (have_ < kAudioFrameBytes)
    {
      break;
    }
    have_ = 0;
    opus_int32 n =
        opus_encode(encoder_.get(), frame_.data(), kAudioFrameSamples,
                    packet_.data(), static_cast<opus_int32>(packet_.size()));
    if (n > 0)
    {
      packet(ByteView(packet_.data(), static_cast<size_t>(n)));
    }
  }
}

void AudioDecoder::Free::operator()(OpusDecoder* d) const
{
  opus_decoder_destroy(d);
}

AudioDecoder::AudioDecoder()
{
  int error = OPUS_OK;
  decoder_.reset(opus_decoder_create(kAudioRate, kAudioChannels, &error));
  if (error != OPUS_OK || !decoder_)
  {
    throw std::runtime_error("Opus decoder");
  }
}

AudioDecoder::~AudioDecoder() = default;

ByteView AudioDecoder::Decode(ByteView packet)
{
  if (packet.empty())
  {
    return {};
  }
  int samples = opus_decode(decoder_.get(), packet.data(),
                            static_cast<opus_int32>(packet.size()), pcm_.data(),
                            static_cast<int>(pcm_.size() / kAudioChannels), 0);
  if (samples <= 0)
  {
    return {};
  }
  return {reinterpret_cast<const uint8_t*>(pcm_.data()),
          static_cast<size_t>(samples) * kAudioChannels * 2};
}

ByteView AudioDecoder::Conceal()
{
  int samples = opus_decode(decoder_.get(), nullptr, 0, pcm_.data(),
                            kAudioFrameSamples, 0);
  if (samples <= 0)
  {
    return {};
  }
  return {reinterpret_cast<const uint8_t*>(pcm_.data()),
          static_cast<size_t>(samples) * kAudioChannels * 2};
}

}  // namespace spanly
