// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/host/stream.hpp"

#include <algorithm>
#include <functional>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace spanly
{

/// Where a capture's callbacks go: the stream using it now. They are set once,
/// when the capture is made (one winding down may still call them), so a
/// capture passes from one stream to the next through this.
struct CaptureRoute
{
  std::shared_ptr<Stream> Get()
  {
    std::scoped_lock lock(m);
    return stream.lock();
  }
  void Set(const std::weak_ptr<Stream>& s)
  {
    std::scoped_lock lock(m);
    stream = s;
  }

  std::mutex m;
  std::weak_ptr<Stream> stream;
};

struct StreamShared
{
  explicit StreamShared(Streams::Backend b) : backend(std::move(b)) {}

  const Streams::Backend backend;
  uint64_t clock = 0;  // main thread
  /// Captures a stream has finished with, for the next: the system keeps a
  /// little of each one for good (macOS), so they are made only as needed.
  struct Idle
  {
    std::shared_ptr<platform::Capture> capture;
    std::shared_ptr<CaptureRoute> route;
  };
  std::mutex m;  // guards idle: a capture comes back on the thread it stops on
  std::vector<Idle> idle;
};

namespace
{

/// Stops `capture` (main thread), then keeps it for the next stream; `done`
/// (any thread) then.
void GiveBack(const std::shared_ptr<StreamShared>& shared,
              const std::shared_ptr<CaptureRoute>& route,
              const std::shared_ptr<platform::Capture>& capture,
              std::function<void()> done)
{
  route->Set({});  // what it captures on its way out goes nowhere
  capture->Stop([shared, route, capture, done = std::move(done)] {
    {
      std::scoped_lock lock(shared->m);
      shared->idle.push_back({.capture = capture, .route = route});
    }
    if (done)
    {
      done();
    }
  });
}

}  // namespace

// MARK: Streams

Streams::Streams(Backend backend)
    : shared_(std::make_shared<StreamShared>(std::move(backend)))
{}

uint64_t Streams::Mark()
{
  return ++shared_->clock;
}

std::shared_ptr<Stream> Streams::Join(
    const StreamSettings& settings, const std::shared_ptr<StreamMember>& member,
    int bitrate, bool sound, uint64_t since)
{
  Stream::Entry entry{
      .member = member, .id = member.get(), .sound = sound, .bitrate = bitrate};
  if (auto s = Find(settings))
  {
    bool starting = s->Add(std::move(entry));
    s->UpdateBitrate();
    if (s->started_ < since || (sound && !s->sound_))
    {
      int lowest = 0;
      {
        std::scoped_lock lock(s->m_);
        lowest = s->bitrate_;
        // With the sound if any of them wants it (one still to come back may).
        s->sound_ = std::ranges::any_of(*s->entries_, &Stream::Entry::sound);
      }
      if (auto encoder = MakeEncoder(settings, lowest, s))
      {
        s->SetEncoder(std::move(encoder));
      }
      s->Restart(Mark());
    }
    else if (!starting)
    {
      member->Started(s, "");
    }
    return s;
  }
  auto s = std::shared_ptr<Stream>(new Stream(shared_, settings));
  auto encoder = MakeEncoder(settings, bitrate, s);
  if (!encoder)
  {
    return nullptr;
  }
  auto [capture, route] = TakeCapture();
  if (!capture)
  {
    return nullptr;
  }
  route->Set(s);
  s->capture_ = std::move(capture);
  s->route_ = std::move(route);
  s->sound_ = sound;
  {
    std::scoped_lock lock(s->m_);
    s->encoder_ = std::move(encoder);
    s->bitrate_ = bitrate;
    s->entries_ =
        std::make_shared<Stream::Entries>(Stream::Entries{std::move(entry)});
  }
  streams_.push_back(s);
  s->Begin(Mark());
  return s;
}

bool Streams::Resize(const std::shared_ptr<Stream>& stream,
                     const StreamMember* member, int width, int height)
{
  if (!stream->Live())
  {
    return false;
  }
  auto entries = stream->Snapshot();
  if (entries->size() != 1 || entries->front().id != member)
  {
    return false;
  }
  StreamSettings target = stream->settings_;
  target.width = width;
  target.height = height;
  if (Find(target))
  {
    return false;
  }
  int bitrate = 0;
  {
    std::scoped_lock lock(stream->m_);
    bitrate = stream->bitrate_;
  }
  auto encoder = MakeEncoder(target, bitrate, stream);
  if (!encoder)
  {
    return false;
  }
  stream->Resize(width, height, std::move(encoder));
  return true;
}

std::shared_ptr<Stream> Streams::Find(const StreamSettings& settings)
{
  std::erase_if(streams_, [](const std::weak_ptr<Stream>& w) {
    auto s = w.lock();
    return !s || !s->Live();
  });
  for (const auto& w : streams_)
  {
    auto s = w.lock();
    if (s && s->settings_ == settings)
    {
      return s;
    }
  }
  return nullptr;
}

/// The codec asked for, or H.264 where the encoder can't do that one.
std::shared_ptr<platform::Encoder> Streams::MakeEncoder(
    const StreamSettings& settings, int bitrate,
    const std::shared_ptr<Stream>& stream) const
{
  const auto& make = shared_->backend.encoder;
  std::shared_ptr<platform::Encoder> encoder =
      make(settings.width, settings.height, settings.fps, bitrate,
           settings.codec, settings.display);
  if (!encoder && settings.codec != platform::Codec::kH264)
  {
    encoder = make(settings.width, settings.height, settings.fps, bitrate,
                   platform::Codec::kH264, settings.display);
  }
  if (!encoder)
  {
    return nullptr;
  }
  std::weak_ptr<Stream> weak = stream;
  encoder->on_frame = [weak](ByteView au, bool key, ByteView config,
                             Clock::time_point captured) {
    if (auto s = weak.lock())
    {
      s->Deliver(au, key, config, captured, 0, true);
    }
  };
  encoder->on_part = [weak](ByteView data, bool key, ByteView config,
                            Clock::time_point captured, uint8_t part,
                            bool last) {
    if (auto s = weak.lock())
    {
      s->Deliver(data, key, config, captured, part, last);
    }
  };
  encoder->on_failure = [weak] {
    if (auto s = weak.lock())
    {
      s->OnEncoderFailed();
    }
  };
  return encoder;
}

std::pair<std::shared_ptr<platform::Capture>, std::shared_ptr<CaptureRoute>>
Streams::TakeCapture()
{
  {
    std::scoped_lock lock(shared_->m);
    if (!shared_->idle.empty())
    {
      StreamShared::Idle idle = std::move(shared_->idle.back());
      shared_->idle.pop_back();
      return {std::move(idle.capture), std::move(idle.route)};
    }
  }
  std::shared_ptr<platform::Capture> capture = shared_->backend.capture();
  if (!capture)
  {
    return {};
  }
  auto route = std::make_shared<CaptureRoute>();
  capture->on_frame = [route](const platform::Frame& f) {
    if (auto s = route->Get())
    {
      s->OnFrame(f);
    }
  };
  capture->on_audio = [route](ByteView pcm) {
    if (auto s = route->Get())
    {
      s->OnSound(pcm);
    }
  };
  capture->on_stop = [route](bool by_user) {
    if (auto s = route->Get())
    {
      s->OnStopped(by_user);
    }
  };
  return {std::move(capture), std::move(route)};
}

// MARK: Stream

Stream::Stream(std::shared_ptr<StreamShared> shared,
               const StreamSettings& settings)
    : shared_(std::move(shared)), settings_(settings)
{}

/// Its last device leaving gave its capture back (Release). What is left goes
/// on the main thread: let go of inside its own callback, an encoder or a
/// capture would wait for itself.
Stream::~Stream()
{
  if (!encoder_ && !capture_)
  {
    return;
  }
  try
  {
    shared_->backend.on_main([shared = shared_, route = std::move(route_),
                              capture = std::move(capture_),
                              encoder = std::move(encoder_)] {
      if (capture)
      {
        GiveBack(shared, route, capture, nullptr);
      }
    });
    // Nothing more to do while going away.
  }
  // NOLINTNEXTLINE(bugprone-empty-catch)
  catch (...)
  {}
}

platform::Codec Stream::codec() const
{
  std::scoped_lock lock(m_);
  return encoder_ ? encoder_->codec() : settings_.codec;
}

size_t Stream::Members() const
{
  return Snapshot()->size();
}

void Stream::Leave(const StreamMember* member, std::function<void()> done)
{
  bool last = false;
  {
    std::scoped_lock lock(m_);
    auto rest = std::make_shared<Entries>();
    std::ranges::copy_if(*entries_, std::back_inserter(*rest),
                         [member](const Entry& e) { return e.id != member; });
    bool found = rest->size() != entries_->size();
    entries_ = std::move(rest);
    last = found && entries_->empty();
    if (last)
    {
      live_ = false;
      ++generation_;  // a start on its way no longer matters
    }
  }
  if (!last)
  {
    UpdateBitrate();
    if (done)
    {
      done();
    }
    return;
  }
  Release(std::move(done));
}

void Stream::SetBitrate(const StreamMember* member, int bitrate)
{
  {
    std::scoped_lock lock(m_);
    auto it = std::ranges::find(*entries_, member, &Entry::id);
    if (it == entries_->end() || it->bitrate == bitrate)
    {
      return;
    }
    auto next = std::make_shared<Entries>(*entries_);
    std::ranges::find(*next, member, &Entry::id)->bitrate = bitrate;
    entries_ = std::move(next);
  }
  UpdateBitrate();
}

void Stream::RequestKeyframe()
{
  std::shared_ptr<platform::Encoder> encoder;
  {
    std::scoped_lock lock(m_);
    encoder = encoder_;
  }
  if (encoder)
  {
    encoder->RequestKeyframe();
  }
}

void Stream::ResendLast()
{
  if (capture_)
  {
    capture_->ResendLast();
  }
}

void Stream::SetShowsCursor(bool show)
{
  if (capture_)
  {
    capture_->SetShowsCursor(show);
  }
}

bool Stream::Add(Entry e)
{
  std::scoped_lock lock(m_);
  auto next = std::make_shared<Entries>(*entries_);
  next->push_back(std::move(e));
  entries_ = std::move(next);
  return starting_;
}

void Stream::UpdateBitrate()
{
  std::shared_ptr<platform::Encoder> encoder;
  int lowest = 0;
  {
    std::scoped_lock lock(m_);
    if (entries_->empty())
    {
      return;
    }
    lowest = std::ranges::min(*entries_, {}, &Entry::bitrate).bitrate;
    if (lowest == bitrate_)
    {
      return;
    }
    bitrate_ = lowest;
    encoder = encoder_;
  }
  if (encoder)
  {
    encoder->SetBitrate(lowest);
  }
}

bool Stream::Live() const
{
  std::scoped_lock lock(m_);
  return live_;
}

void Stream::SetEncoder(std::shared_ptr<platform::Encoder> encoder)
{
  std::shared_ptr<platform::Encoder> old;
  {
    std::scoped_lock lock(m_);
    old = std::exchange(encoder_, std::move(encoder));
  }
  // `old` goes here, outside the lock its last pictures may be waiting for.
}

void Stream::Begin(uint64_t mark)
{
  uint64_t generation = 0;
  {
    std::scoped_lock lock(m_);
    if (!live_)
    {
      return;
    }
    starting_ = true;
    generation = ++generation_;
  }
  started_ = mark;
  std::weak_ptr<Stream> weak = weak_from_this();
  capture_->Start(settings_.display, settings_.width, settings_.height,
                  settings_.fps, sound_,
                  [weak, generation](const std::string& error) {
                    if (auto s = weak.lock())
                    {
                      s->Began(generation, error);
                    }
                  });
}

void Stream::Began(uint64_t generation, const std::string& error)
{
  std::shared_ptr<const Entries> entries;
  {
    std::scoped_lock lock(m_);
    if (generation != generation_)
    {
      return;
    }
    starting_ = false;
    if (!error.empty())
    {
      live_ = false;
    }
    entries = entries_;
  }
  auto self = shared_from_this();
  for (const auto& e : *entries)
  {
    if (auto m = e.member.lock())
    {
      m->Started(self, error);
    }
  }
}

void Stream::Restart(uint64_t mark)
{
  {
    std::scoped_lock lock(m_);
    if (!live_)
    {
      return;
    }
    starting_ = true;
    ++generation_;
  }
  started_ = mark;
  std::weak_ptr<Stream> weak = weak_from_this();
  capture_->Stop([weak, mark, shared = shared_] {
    shared->backend.on_main([weak, mark] {
      if (auto s = weak.lock())
      {
        s->Begin(mark);
      }
    });
  });
}

void Stream::Release(std::function<void()> done)
{
  if (!capture_)
  {
    if (done)
    {
      done();
    }
    return;
  }
  GiveBack(shared_, std::exchange(route_, nullptr),
           std::exchange(capture_, nullptr), std::move(done));
}

void Stream::Resize(int width, int height,
                    std::shared_ptr<platform::Encoder> encoder)
{
  settings_.width = width;
  settings_.height = height;
  SetEncoder(std::move(encoder));
  capture_->Resize(width, height);
}

// MARK: Callbacks

std::shared_ptr<const Stream::Entries> Stream::Snapshot() const
{
  std::scoped_lock lock(m_);
  return entries_;
}

/// Capture thread: one picture for all of them, or none.
void Stream::OnFrame(const platform::Frame& frame)
{
  std::shared_ptr<const Entries> entries;
  std::shared_ptr<platform::Encoder> encoder;
  {
    std::scoped_lock lock(m_);
    entries = entries_;
    encoder = encoder_;
  }
  bool watched = false;
  bool behind = false;
  for (const auto& e : *entries)
  {
    auto m = e.member.lock();
    if (!m || !m->Watching())
    {
      continue;
    }
    watched = true;
    if (m->Behind())
    {
      behind = true;  // each is asked: each keeps its own time
    }
  }
  if (!watched || !encoder)
  {
    return;
  }
  if (behind)
  {
    for (const auto& e : *entries)
    {
      auto m = e.member.lock();
      if (m && m->Watching())
      {
        m->Skipped();
      }
    }
    return;
  }
  encoder->Encode(frame);
}

void Stream::OnSound(ByteView pcm)
{
  auto entries = Snapshot();
  for (const auto& e : *entries)
  {
    if (!e.sound)
    {
      continue;
    }
    if (auto m = e.member.lock())
    {
      m->Sound(pcm);
    }
  }
}

void Stream::OnStopped(bool by_user)
{
  std::shared_ptr<const Entries> entries;
  {
    std::scoped_lock lock(m_);
    if (!live_)
    {
      return;  // stopped on purpose
    }
    live_ = false;
    entries = entries_;
  }
  auto self = shared_from_this();
  for (const auto& e : *entries)
  {
    if (auto m = e.member.lock())
    {
      m->Stopped(self, by_user);
    }
  }
}

void Stream::Deliver(ByteView au, bool key, ByteView config,
                     Clock::time_point captured, uint8_t part, bool last)
{
  auto entries = Snapshot();
  for (const auto& e : *entries)
  {
    if (auto m = e.member.lock())
    {
      m->Picture(au, key, config, captured, part, last);
    }
  }
}

void Stream::OnEncoderFailed()
{
  auto entries = Snapshot();
  auto self = shared_from_this();
  for (const auto& e : *entries)
  {
    if (auto m = e.member.lock())
    {
      m->EncoderFailed(self);
    }
  }
}

}  // namespace spanly
