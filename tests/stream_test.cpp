// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Streams (app/host/stream.hpp): one capture and one encoder for the devices
// showing the same display the same way, at the pace of the slowest of them.
#include "app/host/stream.hpp"

#include <gtest/gtest.h>

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace spanly {
namespace {

using platform::Codec;

class FakeCapture : public platform::Capture {
 public:
  void Start(platform::DisplayId /*id*/, int width, int height, int /*fps*/,
             bool audio,
             std::function<void(const std::string&)> done) override {
    ++starts;
    width_ = width;
    height_ = height;
    with_sound = audio;
    if (!fail.empty()) {
      done(fail);
    } else if (hold) {
      pending = std::move(done);
    } else {
      done("");
    }
  }
  void Resize(int width, int height) override {
    ++resizes;
    width_ = width;
    height_ = height;
  }
  void SetShowsCursor(bool show) override { cursor = show; }
  void Stop(std::function<void()> done) override {
    ++stops;
    done();
  }
  void ResendLast() override { ++resends; }

  /// The screen changed.
  void ScreenChanged() const {
    on_frame(platform::Frame{.image = nullptr,
                             .width = width_,
                             .height = height_,
                             .captured = Clock::now()});
  }

  int starts = 0, stops = 0, resizes = 0, resends = 0;
  bool with_sound = false, cursor = true;
  std::string fail;   // Start fails with this, if any
  bool hold = false;  // Start waits for `pending`
  std::function<void(const std::string&)> pending;

 private:
  int width_ = 0, height_ = 0;
};

class FakeEncoder;
/// What an encoder was made with and did, kept after it is gone.
struct EncoderLog {
  int width = 0, height = 0, bitrate = 0;
  Codec codec = Codec::kH264;
  int encoded = 0, keyframes = 0;
  FakeEncoder* encoder = nullptr;  // while it exists
};

class FakeEncoder : public platform::Encoder {
 public:
  explicit FakeEncoder(std::shared_ptr<EncoderLog> log) : log_(std::move(log)) {
    log_->encoder = this;
  }
  FakeEncoder(const FakeEncoder&) = delete;
  FakeEncoder& operator=(const FakeEncoder&) = delete;
  ~FakeEncoder() override { log_->encoder = nullptr; }

  Codec codec() const override { return log_->codec; }
  int Width() const override { return log_->width; }
  int Height() const override { return log_->height; }
  void Encode(const platform::Frame& frame) override {
    ++log_->encoded;
    bool key = std::exchange(key_, false);
    on_frame(Bytes{static_cast<uint8_t>(log_->encoded)}, key, std::nullopt,
             frame.captured);
  }
  void RequestKeyframe() override {
    ++log_->keyframes;
    key_ = true;
  }
  void SetBitrate(int bits_per_second) override {
    log_->bitrate = bits_per_second;
  }

 private:
  std::shared_ptr<EncoderLog> log_;
  bool key_ = true;  // an encoder starts with a keyframe
};

/// The system, as far as streams see it: what they made of it.
struct FakeSystem {
  Streams::Backend Backend() {
    return {
        .capture = [this]() -> std::unique_ptr<platform::Capture> {
          auto c = std::make_unique<FakeCapture>();
          c->fail = fail;
          c->hold = hold;
          captures.push_back(c.get());
          return c;
        },
        .encoder = [this](int width, int height, int /*fps*/, int bitrate,
                          Codec codec, platform::DisplayId /*display*/)
            -> std::unique_ptr<platform::Encoder> {
          if (!encodes || (codec == Codec::kHevc && !hevc)) return nullptr;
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
  bool encodes = true, hevc = true;
  std::string fail;   // new captures fail to start with this
  bool hold = false;  // new captures wait to be told they started
};

class FakeMember : public StreamMember {
 public:
  bool Watching() override { return watching; }
  bool Behind() override {
    ++asked;
    return behind;
  }
  void Skipped() override { ++skipped; }
  void Picture(ByteView /*au*/, bool key,
               const std::optional<Bytes>& /*config*/,
               Clock::time_point /*captured*/, uint8_t /*part*/,
               bool /*last*/) override {
    ++pictures;
    if (key) ++keyframes;
  }
  void Sound(const Bytes& /*pcm*/) override { ++sounds; }
  void Started(const std::shared_ptr<Stream>& /*stream*/,
               const std::string& error) override {
    started.push_back(error);
  }
  void Stopped(const std::shared_ptr<Stream>& /*stream*/,
               bool by_user) override {
    stopped.push_back(by_user);
  }
  void EncoderFailed(const std::shared_ptr<Stream>& /*stream*/) override {
    ++failures;
  }

  bool watching = true, behind = false;
  int asked = 0, skipped = 0, pictures = 0, keyframes = 0, sounds = 0,
      failures = 0;
  std::vector<std::string> started;
  std::vector<bool> stopped;
};

constexpr int kUsb = 40'000'000;
constexpr int kWifi = 12'000'000;

/// The main screen, as two devices on the cable mirror it.
StreamSettings Mirror(int width = 1920, int height = 1080) {
  return {.display = 1,
          .width = width,
          .height = height,
          .fps = 60,
          .codec = Codec::kH264};
}

class StreamTest : public testing::Test {
 protected:
  std::shared_ptr<Stream> Join(const std::shared_ptr<FakeMember>& m,
                               const StreamSettings& settings = Mirror(),
                               int bitrate = kUsb, bool sound = false,
                               uint64_t since = 0) {
    auto stream = streams_.Join(settings, m, bitrate, sound, since);
    held_.push_back(stream);  // as each device keeps the one it is in
    return stream;
  }
  FakeCapture& Capture(size_t i = 0) { return *system_.captures.at(i); }
  EncoderLog& Encoder(size_t i = 0) { return *system_.encoders.at(i); }

  FakeSystem system_;
  Streams streams_{system_.Backend()};
  std::shared_ptr<FakeMember> a_ = std::make_shared<FakeMember>();
  std::shared_ptr<FakeMember> b_ = std::make_shared<FakeMember>();
  std::vector<std::shared_ptr<Stream>> held_;
};

TEST_F(StreamTest, DevicesShowingTheSameAlikeShareOneCaptureAndEncoder) {
  auto first = Join(a_);
  auto second = Join(b_);
  ASSERT_TRUE(first);
  EXPECT_EQ(first, second);
  EXPECT_EQ(first->Members(), 2U);
  ASSERT_EQ(system_.captures.size(), 1U);
  ASSERT_EQ(system_.encoders.size(), 1U);
  EXPECT_EQ(Capture().starts, 1);
  // The second joins a capture that runs already: started at once.
  EXPECT_EQ(a_->started, std::vector<std::string>{""});
  EXPECT_EQ(b_->started, std::vector<std::string>{""});

  Capture().ScreenChanged();
  EXPECT_EQ(Encoder().encoded, 1);  // once, for both
  EXPECT_EQ(a_->pictures, 1);
  EXPECT_EQ(b_->pictures, 1);
}

TEST_F(StreamTest, AnythingDifferentGetsAStreamOfItsOwn) {
  auto stream = Join(a_);
  StreamSettings other_size = Mirror(1280, 720);
  StreamSettings other_rate = Mirror();
  other_rate.fps = 30;
  StreamSettings other_codec = Mirror();
  other_codec.codec = Codec::kHevc;
  StreamSettings own_display = Mirror();
  own_display.display = 2;
  for (const auto& settings :
       {other_size, other_rate, other_codec, own_display}) {
    auto m = std::make_shared<FakeMember>();
    EXPECT_NE(Join(m, settings), stream);
  }
  EXPECT_EQ(system_.captures.size(), 5U);
  EXPECT_EQ(system_.encoders.size(), 5U);
}

TEST_F(StreamTest, TheSlowestDeviceSetsThePaceForAll) {
  Join(a_);
  Join(b_);
  b_->behind = true;
  Capture().ScreenChanged();
  EXPECT_EQ(Encoder().encoded, 0);  // skipped before the encoder, for both
  EXPECT_EQ(a_->asked, 1);
  EXPECT_EQ(b_->asked, 1);
  EXPECT_EQ(a_->skipped, 1);
  EXPECT_EQ(b_->skipped, 1);
  EXPECT_EQ(a_->pictures, 0);

  b_->behind = false;
  Capture().ScreenChanged();
  EXPECT_EQ(Encoder().encoded, 1);
  EXPECT_EQ(a_->pictures, 1);
  EXPECT_EQ(b_->pictures, 1);
}

TEST_F(StreamTest, ADeviceNotWatchingHoldsNoOneBack) {
  Join(a_);
  Join(b_);
  b_->watching = false;
  b_->behind = true;
  Capture().ScreenChanged();
  EXPECT_EQ(Encoder().encoded, 1);
  EXPECT_EQ(b_->asked, 0);
  EXPECT_EQ(b_->skipped, 0);

  a_->watching = false;
  Capture().ScreenChanged();
  EXPECT_EQ(Encoder().encoded, 1);  // nobody watching: nothing to encode
}

TEST_F(StreamTest, TheEncoderRunsAtTheLowestBitrateAskedFor) {
  auto stream = Join(a_, Mirror(), kUsb);
  EXPECT_EQ(Encoder().bitrate, kUsb);
  Join(b_, Mirror(), kWifi);
  EXPECT_EQ(Encoder().bitrate, kWifi);
  stream->SetBitrate(b_.get(), 20'000'000);
  EXPECT_EQ(Encoder().bitrate, 20'000'000);
  stream->SetBitrate(a_.get(), 8'000'000);
  EXPECT_EQ(Encoder().bitrate, 8'000'000);
  stream->Leave(a_.get(), nullptr);
  EXPECT_EQ(Encoder().bitrate, 20'000'000);  // the slow one left
}

TEST_F(StreamTest, AKeyframeOneAsksForGoesToAll) {
  auto stream = Join(a_);
  Join(b_);
  Capture().ScreenChanged();  // the first picture is a keyframe
  Capture().ScreenChanged();
  EXPECT_EQ(a_->keyframes, 1);
  stream->RequestKeyframe();
  Capture().ScreenChanged();
  EXPECT_EQ(Encoder().keyframes, 1);
  EXPECT_EQ(a_->keyframes, 2);
  EXPECT_EQ(b_->keyframes, 2);
}

TEST_F(StreamTest, SoundGoesToTheDeviceThatAskedForIt) {
  Join(a_, Mirror(), kUsb, /*sound=*/true);
  Join(b_);
  EXPECT_TRUE(Capture().with_sound);
  EXPECT_EQ(Capture().starts, 1);
  Capture().on_audio(Bytes(1920));
  EXPECT_EQ(a_->sounds, 1);
  EXPECT_EQ(b_->sounds, 0);
}

TEST_F(StreamTest, ACaptureWithoutSoundStartsAgainWithItForWhoAsks) {
  Join(a_);
  EXPECT_FALSE(Capture().with_sound);
  Join(b_, Mirror(), kUsb, /*sound=*/true);
  EXPECT_EQ(Capture().starts, 2);
  EXPECT_TRUE(Capture().with_sound);
  EXPECT_EQ(system_.encoders.size(), 2U);  // a new encoder with the capture
  EXPECT_EQ(a_->started, (std::vector<std::string>{"", ""}));
  EXPECT_EQ(b_->started, std::vector<std::string>{""});
}

TEST_F(StreamTest, ARestartTakesTheSoundOnlyIfOneStillWantsIt) {
  auto stream = Join(a_, Mirror(), kUsb, /*sound=*/true);
  Join(b_);
  // The computer's sound no longer goes to a device: both start again.
  uint64_t since = streams_.Mark();
  stream->Leave(a_.get(), nullptr);
  Join(a_, Mirror(), kUsb, /*sound=*/false, since);
  EXPECT_EQ(Capture().starts, 2);
  EXPECT_FALSE(Capture().with_sound);
}

TEST_F(StreamTest, ARestartAskedForByAllStartsTheCaptureAgainOnce) {
  auto stream = Join(a_);
  Join(b_);
  // The display woke: each device asks for a capture newer than that.
  uint64_t since_a = streams_.Mark();
  uint64_t since_b = streams_.Mark();
  stream->Leave(a_.get(), nullptr);
  EXPECT_EQ(Join(a_, Mirror(), kUsb, false, since_a), stream);
  EXPECT_EQ(Capture().starts, 2);
  EXPECT_EQ(system_.encoders.size(), 2U);
  stream->Leave(b_.get(), nullptr);
  EXPECT_EQ(Join(b_, Mirror(), kUsb, false, since_b), stream);
  EXPECT_EQ(Capture().starts, 2);  // the one it got is newer
  EXPECT_EQ(Capture().stops, 1);
  EXPECT_EQ(system_.captures.size(), 1U);
}

TEST_F(StreamTest, JoiningForAnyOtherReasonLeavesTheCaptureRunning) {
  auto stream = Join(a_);
  Join(b_);
  stream->Leave(b_.get(), nullptr);
  Join(b_);
  EXPECT_EQ(Capture().starts, 1);
  EXPECT_EQ(Capture().stops, 0);
}

TEST_F(StreamTest, OneLeavingLeavesTheOthersStreaming) {
  auto stream = Join(a_);
  Join(b_);
  bool done = false;
  stream->Leave(a_.get(), [&done] { done = true; });
  EXPECT_TRUE(done);
  EXPECT_EQ(Capture().stops, 0);
  Capture().ScreenChanged();
  EXPECT_EQ(a_->pictures, 0);
  EXPECT_EQ(b_->pictures, 1);
}

TEST_F(StreamTest, TheLastToLeaveStopsTheCaptureForTheNextStream) {
  auto stream = Join(a_);
  bool done = false;
  stream->Leave(a_.get(), [&done] { done = true; });
  EXPECT_TRUE(done);
  EXPECT_EQ(Capture().stops, 1);
  Capture().ScreenChanged();  // a picture on its way out reaches no one
  EXPECT_EQ(Encoder().encoded, 0);

  auto next = Join(b_, Mirror(1280, 720));
  ASSERT_TRUE(next);
  EXPECT_NE(next, stream);
  EXPECT_EQ(system_.captures.size(), 1U);  // the same capture, again
  EXPECT_EQ(Capture().starts, 2);
  Capture().ScreenChanged();
  EXPECT_EQ(b_->pictures, 1);
  EXPECT_EQ(Encoder(1).encoded, 1);
}

TEST_F(StreamTest, ADeviceAloneChangesSizeInPlace) {
  auto stream = Join(a_);
  EXPECT_TRUE(streams_.Resize(stream, a_.get(), 1280, 720));
  EXPECT_EQ(stream->settings(), Mirror(1280, 720));
  EXPECT_EQ(Capture().resizes, 1);
  EXPECT_EQ(Capture().starts, 1);  // still the same capture
  ASSERT_EQ(system_.encoders.size(), 2U);
  EXPECT_EQ(Encoder(1).width, 1280);
  EXPECT_EQ(Encoder(1).height, 720);
  EXPECT_EQ(Encoder(1).bitrate, kUsb);
  Capture().ScreenChanged();
  EXPECT_EQ(Encoder(1).encoded, 1);
}

TEST_F(StreamTest, ADeviceSharingOrMeetingAnotherChangesStream) {
  auto shared = Join(a_);
  Join(b_);
  EXPECT_FALSE(streams_.Resize(shared, a_.get(), 1280, 720));
  EXPECT_EQ(shared->settings(), Mirror());

  auto c = std::make_shared<FakeMember>();
  auto alone = Join(c, Mirror(1280, 720));
  shared->Leave(b_.get(), nullptr);
  // a_ is alone now, but a stream of that size runs already: join it.
  EXPECT_FALSE(streams_.Resize(shared, a_.get(), 1280, 720));
  EXPECT_EQ(alone->settings(), Mirror(1280, 720));
  EXPECT_EQ(Capture().resizes, 0);
}

TEST_F(StreamTest, DevicesJoiningWhileTheCaptureStartsHearOnceItHas) {
  system_.hold = true;
  Join(a_);
  Join(b_);
  EXPECT_TRUE(a_->started.empty());
  EXPECT_TRUE(b_->started.empty());
  Capture().pending("");
  EXPECT_EQ(a_->started, std::vector<std::string>{""});
  EXPECT_EQ(b_->started, std::vector<std::string>{""});
}

TEST_F(StreamTest, ACaptureThatFailedIsNotJoined) {
  system_.fail = "no screen to capture for this display";
  auto failed = Join(a_);
  ASSERT_TRUE(failed);
  EXPECT_EQ(a_->started, std::vector<std::string>{system_.fail});
  system_.fail.clear();
  auto next = Join(b_);
  EXPECT_NE(next, failed);
  EXPECT_EQ(system_.captures.size(), 2U);
}

TEST_F(StreamTest, ACaptureTheSystemStoppedIsNotJoined) {
  auto stopped = Join(a_);
  Join(b_);
  Capture().on_stop(/*by_user=*/true);
  EXPECT_EQ(a_->stopped, std::vector<bool>{true});
  EXPECT_EQ(b_->stopped, std::vector<bool>{true});
  auto c = std::make_shared<FakeMember>();
  EXPECT_NE(Join(c), stopped);
}

TEST_F(StreamTest, AnEncoderFailingTellsAll) {
  Join(a_);
  Join(b_);
  ASSERT_TRUE(Encoder().encoder);
  Encoder().encoder->on_failure();
  EXPECT_EQ(a_->failures, 1);
  EXPECT_EQ(b_->failures, 1);
}

TEST_F(StreamTest, HevcFallsBackToH264WhereTheEncoderCantDoIt) {
  system_.hevc = false;
  StreamSettings hevc = Mirror();
  hevc.codec = Codec::kHevc;
  auto stream = Join(a_, hevc);
  ASSERT_TRUE(stream);
  EXPECT_EQ(stream->codec(), Codec::kH264);
  EXPECT_EQ(Join(b_, hevc), stream);  // asked the same, got the same
}

TEST_F(StreamTest, NoEncoderNoStream) {
  system_.encodes = false;
  EXPECT_FALSE(Join(a_));
  EXPECT_TRUE(system_.captures.empty());
}

TEST_F(StreamTest, AStreamNobodyKeepsGivesItsCaptureBack) {
  ASSERT_TRUE(streams_.Join(Mirror(), a_, kUsb, false, 0));
  EXPECT_EQ(Capture().stops, 1);
  EXPECT_FALSE(Encoder().encoder);  // gone too
  Join(b_);
  EXPECT_EQ(system_.captures.size(), 1U);
  EXPECT_EQ(Capture().starts, 2);
}

TEST_F(StreamTest, TheCursorAndTheLastPictureGoToTheCapture) {
  auto stream = Join(a_);
  stream->SetShowsCursor(false);
  EXPECT_FALSE(Capture().cursor);
  stream->ResendLast();
  EXPECT_EQ(Capture().resends, 1);
}

}  // namespace
}  // namespace spanly
