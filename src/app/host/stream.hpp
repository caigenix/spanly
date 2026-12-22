// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_HOST_STREAM_HPP_
#define APP_HOST_STREAM_HPP_
// The capture -> encode pipeline, and the devices it streams to. A device on a
// display of its own has a stream to itself; devices showing the same display
// at the same size, frame rate and codec (mirroring the main screen, say)
// share one, so that display is captured and encoded once however many devices
// show it.
//
// The devices in a stream get every picture it makes, so they keep one pace: a
// picture is encoded only when each device that is watching has room for it
// (skipping before the encoder keeps the reference chain intact, as for one
// device), at the lowest bitrate any of them asks for, and a keyframe one asks
// for goes to all. Each keeps its own link, frame IDs, ACKs and stats.

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/protocol/flow.hpp"
#include "core/protocol/protocol.hpp"
#include "platform/platform.hpp"

namespace spanly {

class Stream;
// In stream.cpp: what Streams and its streams share (the backend, the captures
// to use again, the clock), and where a capture calls back to.
struct StreamShared;
struct CaptureRoute;

/// What a stream captures and how it encodes it: two devices that would differ
/// in none of these share one.
struct StreamSettings {
  platform::DisplayId display = 0;
  int width = 0, height = 0, fps = 0;
  /// The codec asked for (H.264 where the encoder can't do it).
  platform::Codec codec = platform::Codec::kH264;
  bool operator==(const StreamSettings&) const = default;
};

/// A device a stream streams to (DeviceSession), called on the thread each
/// says.
class StreamMember {
 public:
  virtual ~StreamMember() = default;
  /// Capture thread: it wants pictures now (watching, on a connected link).
  virtual bool Watching() = 0;
  /// Capture thread: too many of its pictures are in flight (FlowControl).
  virtual bool Behind() = 0;
  /// Capture thread: this capture was skipped (it or another was behind).
  virtual void Skipped() = 0;
  /// Encoder thread: a picture, or part `part` of one (Encoder::on_part).
  virtual void Picture(ByteView au, bool key,
                       const std::optional<Bytes>& config,
                       Clock::time_point captured, uint8_t part, bool last) = 0;
  /// Capture thread: the computer's sound, for the ones that asked for it.
  virtual void Sound(const Bytes& pcm) = 0;
  /// Any thread: the capture started (""), or why it didn't.
  virtual void Started(const std::shared_ptr<Stream>& stream,
                       const std::string& error) = 0;
  /// Any thread: the capture ended by itself (Capture::on_stop).
  virtual void Stopped(const std::shared_ptr<Stream>& stream, bool by_user) = 0;
  /// Capture thread: the encoder can't go on in this codec
  /// (Encoder::on_failure).
  virtual void EncoderFailed(const std::shared_ptr<Stream>& stream) = 0;
};

/// The streams running now (Controller): finds the one a device can share, or
/// makes it one. Main thread.
class Streams {
 public:
  /// What streams are made of: the system's, or a test's.
  struct Backend {
    std::function<std::unique_ptr<platform::Capture>()> capture;
    std::function<std::unique_ptr<platform::Encoder>(
        int width, int height, int fps, int bitrate, platform::Codec codec,
        platform::DisplayId display)>
        encoder;
    std::function<void(std::function<void()>)> on_main;
  };

  explicit Streams(Backend backend);

  /// A point in time, for Join's `since`.
  uint64_t Mark();
  /// Streams to `member` from the stream with these settings, or a new one;
  /// null if no encoder takes them. That stream starts again first (a new
  /// capture and encoder, for everyone in it) if it last started before
  /// `since`, or without the computer's sound when `member` asks for it
  /// (`sound`). `member` hears Started once the capture runs; until it leaves,
  /// the encoder runs at no more than `bitrate`.
  std::shared_ptr<Stream> Join(const StreamSettings& settings,
                               const std::shared_ptr<StreamMember>& member,
                               int bitrate, bool sound, uint64_t since);
  /// `member` changes size. True when its stream changed with it, keeping the
  /// capture running: it streams to `member` alone, and no other stream has
  /// that size. Otherwise `member` should Join a stream of that size.
  bool Resize(const std::shared_ptr<Stream>& stream, const StreamMember* member,
              int width, int height);

 private:
  std::shared_ptr<Stream> Find(const StreamSettings& settings);
  std::shared_ptr<platform::Encoder> MakeEncoder(
      const StreamSettings& settings, int bitrate,
      const std::shared_ptr<Stream>& stream) const;
  /// An idle capture, or a new one; its callbacks go where its route says.
  std::pair<std::shared_ptr<platform::Capture>, std::shared_ptr<CaptureRoute>>
  TakeCapture();

  std::shared_ptr<StreamShared> shared_;
  std::vector<std::weak_ptr<Stream>> streams_;
};

class Stream : public std::enable_shared_from_this<Stream> {
 public:
  Stream(const Stream&) = delete;
  Stream& operator=(const Stream&) = delete;
  ~Stream();

  /// Main thread.
  const StreamSettings& settings() const { return settings_; }
  /// The encoder's codec.
  platform::Codec codec() const;
  /// How many devices it streams to.
  size_t Members() const;

  /// Main thread. Stops streaming to `member`; `done` (any thread) once that's
  /// done: for the last one, once the capture has stopped.
  void Leave(const StreamMember* member, std::function<void()> done);
  /// Main thread: the bitrate `member` asks for (bits per second). The encoder
  /// takes the lowest.
  void SetBitrate(const StreamMember* member, int bitrate);
  void RequestKeyframe();
  /// Main thread (Capture::ResendLast).
  void ResendLast();
  /// Main thread.
  void SetShowsCursor(bool show);

 private:
  friend class Streams;
  struct Entry {
    std::weak_ptr<StreamMember> member;
    const StreamMember* id = nullptr;
    bool sound = false;
    int bitrate = 0;
  };
  using Entries = std::vector<Entry>;

  Stream(std::shared_ptr<StreamShared> shared, const StreamSettings& settings);
  /// Adds `e`; whether the capture is still starting.
  bool Add(Entry e);
  /// The encoder runs at the lowest bitrate asked for.
  void UpdateBitrate();
  bool Live() const;
  void SetEncoder(std::shared_ptr<platform::Encoder> encoder);
  /// Starts the capture (main thread); `mark` is when.
  void Begin(uint64_t mark);
  void Began(uint64_t generation, const std::string& error);
  /// Stops the capture and starts it again.
  void Restart(uint64_t mark);
  /// The last one left: stops the capture and gives it back for another stream.
  void Release(std::function<void()> done);
  void Resize(int width, int height,
              std::shared_ptr<platform::Encoder> encoder);

  // The capture's and the encoder's callbacks.
  void OnFrame(const platform::Frame& frame);
  void OnSound(const Bytes& pcm);
  void OnStopped(bool by_user);
  void Deliver(ByteView au, bool key, const std::optional<Bytes>& config,
               Clock::time_point captured, uint8_t part, bool last);
  void OnEncoderFailed();
  /// Who it streams to now, for the threads that call them back. Kept until
  /// the next change (copy-on-write): those threads never allocate for it.
  std::shared_ptr<const Entries> Snapshot() const;

  const std::shared_ptr<StreamShared> shared_;
  // Main thread.
  StreamSettings settings_;
  std::shared_ptr<platform::Capture> capture_;
  std::shared_ptr<CaptureRoute> route_;
  bool sound_ = false;    // its capture takes the computer's sound
  uint64_t started_ = 0;  // the Mark of its last start

  mutable std::mutex m_;  // guards what follows
  std::shared_ptr<platform::Encoder> encoder_;
  std::shared_ptr<const Entries> entries_ = std::make_shared<Entries>();
  int bitrate_ = 0;          // the encoder's
  bool live_ = true;         // false once stopping, stopped or failed
  bool starting_ = false;    // the capture is starting
  uint64_t generation_ = 0;  // of the capture's latest start
};

}  // namespace spanly

#endif  // APP_HOST_STREAM_HPP_
