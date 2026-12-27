// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TESTS_STREAM_FAKES_HPP_
#define TESTS_STREAM_FAKES_HPP_
// What stream_test.cpp gives its streams: a capture, an encoder and the devices
// that watch, each keeping what was asked of it.

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "app/host/stream.hpp"

namespace spanly
{

class FakeCapture : public platform::Capture
{
 public:
  void Start(platform::DisplayId /*id*/, int width, int height, int /*fps*/,
             bool audio, std::function<void(const std::string&)> done) override
  {
    ++starts;
    width_ = width;
    height_ = height;
    with_sound = audio;
    if (!fail.empty())
    {
      done(fail);
    }
    else if (hold)
    {
      pending = std::move(done);
    }
    else
    {
      done("");
    }
  }
  void Resize(int width, int height) override
  {
    ++resizes;
    width_ = width;
    height_ = height;
  }
  void SetShowsCursor(bool show) override { cursor = show; }
  void Stop(std::function<void()> done) override
  {
    ++stops;
    done();
  }
  void ResendLast() override { ++resends; }

  /// The screen changed.
  void ScreenChanged() const
  {
    on_frame(platform::Frame{.image = nullptr,
                             .width = width_,
                             .height = height_,
                             .captured = Clock::now()});
  }

  int starts = 0;
  int stops = 0;
  int resizes = 0;
  int resends = 0;
  bool with_sound = false;
  bool cursor = true;
  std::string fail;   // Start fails with this, if any
  bool hold = false;  // Start waits for `pending`
  std::function<void(const std::string&)> pending;

 private:
  int width_ = 0;
  int height_ = 0;
};

class FakeEncoder;
/// What an encoder was made with and did, kept after it is gone.
struct EncoderLog
{
  int width = 0;
  int height = 0;
  int bitrate = 0;
  platform::Codec codec = platform::Codec::kH264;
  int encoded = 0;
  int keyframes = 0;
  FakeEncoder* encoder = nullptr;  // while it exists
};

class FakeEncoder : public platform::Encoder
{
 public:
  explicit FakeEncoder(std::shared_ptr<EncoderLog> log) : log_(std::move(log))
  {
    log_->encoder = this;
  }
  FakeEncoder(const FakeEncoder&) = delete;
  FakeEncoder& operator=(const FakeEncoder&) = delete;
  ~FakeEncoder() override { log_->encoder = nullptr; }

  platform::Codec codec() const override { return log_->codec; }
  int Width() const override { return log_->width; }
  int Height() const override { return log_->height; }
  void Encode(const platform::Frame& frame) override
  {
    ++log_->encoded;
    bool key = std::exchange(key_, false);
    on_frame(Bytes{static_cast<uint8_t>(log_->encoded)}, key, {},
             frame.captured);
  }
  void RequestKeyframe() override
  {
    ++log_->keyframes;
    key_ = true;
  }
  void SetBitrate(int bits_per_second) override
  {
    log_->bitrate = bits_per_second;
  }

 private:
  std::shared_ptr<EncoderLog> log_;
  bool key_ = true;  // an encoder starts with a keyframe
};

/// The system, as far as streams see it: what they made of it.
struct FakeSystem
{
  Streams::Backend Backend()
  {
    return {
        .capture = [this]() -> std::unique_ptr<platform::Capture> {
          auto c = std::make_unique<FakeCapture>();
          c->fail = fail;
          c->hold = hold;
          captures.push_back(c.get());
          return c;
        },
        .encoder = [this](int width, int height, int /*fps*/, int bitrate,
                          platform::Codec codec,
                          platform::DisplayId /*display*/)
            -> std::unique_ptr<platform::Encoder> {
          if (!encodes || (codec == platform::Codec::kHevc && !hevc))
          {
            return nullptr;
          }
          auto log = std::make_shared<EncoderLog>();
          log->width = width;
          log->height = height;
          log->bitrate = bitrate;
          log->codec = codec;
          encoders.push_back(log);
          return std::make_unique<FakeEncoder>(log);
        },
        .on_main = [](const std::function<void()>& fn) { fn(); },
    };
  }

  std::vector<FakeCapture*> captures;  // kept for the next stream: never freed
  std::vector<std::shared_ptr<EncoderLog>> encoders;
  bool encodes = true;
  bool hevc = true;
  std::string fail;   // new captures fail to start with this
  bool hold = false;  // new captures wait to be told they started
};

class FakeMember : public StreamMember
{
 public:
  bool Watching() override { return watching; }
  bool Behind() override
  {
    ++asked;
    return behind;
  }
  void Skipped() override { ++skipped; }
  void Picture(ByteView /*au*/, bool key, ByteView /*config*/,
               Clock::time_point /*captured*/, uint8_t /*part*/,
               bool /*last*/) override
  {
    ++pictures;
    if (key)
    {
      ++keyframes;
    }
  }
  void Sound(ByteView /*pcm*/) override { ++sounds; }
  void Started(const std::shared_ptr<Stream>& /*stream*/,
               const std::string& error) override
  {
    started.push_back(error);
  }
  void Stopped(const std::shared_ptr<Stream>& /*stream*/, bool by_user) override
  {
    stopped.push_back(by_user);
  }
  void EncoderFailed(const std::shared_ptr<Stream>& /*stream*/) override
  {
    ++failures;
  }

  bool watching = true;
  bool behind = false;
  int asked = 0;
  int skipped = 0;
  int pictures = 0;
  int keyframes = 0;
  int sounds = 0;
  int failures = 0;
  std::vector<std::string> started;
  std::vector<bool> stopped;
};

}  // namespace spanly

#endif  // TESTS_STREAM_FAKES_HPP_
