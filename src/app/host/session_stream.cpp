// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A device in its stream (app/host/stream.hpp): what the stream asks of it and
// tells it, and the pictures it passes on to the device.
#include <format>
#include <memory>
#include <string>
#include <utility>

#include "app/host/session.hpp"
#include "core/log.hpp"

namespace spanly
{

using platform::Codec;

void DeviceSession::OnStreamStarted(const std::shared_ptr<Stream>& from,
                                    const std::string& error)
{
  if (from != stream())
  {
    return;  // it has left that one since
  }
  if (!error.empty())
  {
    Log("capture failed: {}{}", error,
        platform::ScreenRecordingAllowed()
            ? ""
            : " (allow Spanly in Screen Recording settings)");
    ScheduleRestart(3);
    return;
  }
  const StreamSettings& set = from->settings();
  size_t members = from->Members();
  size_t others = members > 1 ? members - 1 : 0;
  std::string shared = others == 0
                           ? ""
                           : std::format(", shared with {} other device{}",
                                         others, others == 1 ? "" : "s");
  Log("capturing display {} at {}x{} @ {} fps{}, {}, {} Mbit/s{}{}",
      set.display, set.width, set.height, set.fps,
      host_.OnBattery() ? " (on battery)" : "",
      from->codec() == Codec::kHevc ? "hevc" : "h264", active_bitrate_,
      sound_ ? ", with the computer's sound" : "", shared);
  if (link()->Connected())
  {
    flow_.SetMaxInFlight(MaxInFlight());
    // Streaming again (e.g. after "Resume Sharing"): the device keeps its
    // screen on.
    SendDisplay(host_.DisplayOn());
    if (std::exchange(send_size_, false))
    {
      SendSize();
    }
    from->RequestKeyframe();
    from->ResendLast();  // a stream it joined may have nothing new to show
  }
  host_.UpdateSpeakers();
  host_.UpdateMicrophone();
}

/// Capture thread. Nothing to encode for it while the device's app is in the
/// background.
bool DeviceSession::Watching()
{
  return viewing_ && link()->Connected();
}

/// Capture thread. Link backed up: skip this capture rather than encode it.
/// Skipping before the encoder keeps the reference chain intact, so no keyframe
/// is needed to recover.
bool DeviceSession::Behind()
{
  return flow_.TooManyInFlight();
}

void DeviceSession::Skipped()
{
  stats_.Drop();
}

void DeviceSession::Started(const std::shared_ptr<Stream>& from,
                            const std::string& error)
{
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunOnMain([weak, from, error] {
    if (auto self = weak.lock())
    {
      self->OnStreamStarted(from, error);
    }
  });
}

void DeviceSession::Stopped(const std::shared_ptr<Stream>& from, bool by_user)
{
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunOnMain([weak, from, by_user] {
    auto self = weak.lock();
    if (!self || self->stream() != from)
    {
      return;
    }
    if (by_user)
    {
      self->Pause();
    }
    else
    {
      self->ScheduleRestart();
    }
  });
}

/// HEVC turned out not to work here: H.264 from now on, for this device.
void DeviceSession::EncoderFailed(const std::shared_ptr<Stream>& /*from*/)
{
  std::weak_ptr<DeviceSession> weak = weak_from_this();
  platform::RunOnMain([weak] {
    auto s = weak.lock();
    if (!s || s->hevc_failed_.exchange(true))
    {
      return;
    }
    Log("{}: HEVC isn't available for this display; using H.264", s->Name());
    s->RestartCapture();
  });
}

/// Encoder thread. A shared stream's pictures come while the device's app is in
/// the background too: from part 0 on, they wait for it to come back.
void DeviceSession::Picture(ByteView au, bool key, ByteView config,
                            Clock::time_point captured, uint8_t part, bool last)
{
  auto l = link();
  if (!l->Connected())
  {
    return;
  }
  if (part == 0)
  {
    skipping_parts_ = !viewing_ || (!key && waiting_for_key_);
    if (skipping_parts_)
    {
      return;
    }
    waiting_for_key_ = false;
    part_frame_ = flow_.RegisterFrame(captured);
    part_bytes_ = 0;
    part_cost_ = {};
    part_time_ = {};
  }
  else if (skipping_parts_)
  {
    return;
  }
  bool measure = opts_.stats;
  Clock::time_point start = measure ? Clock::now() : Clock::time_point{};
  SendCost cost;
  if (!config.empty())
  {
    cost = l->Send(Msg::kConfig, config);
  }
  // Flags, frame ID and part number, then the picture as it is. All of it at
  // once: a FRAME, without the part.
  bool whole = part == 0 && last;
  uint8_t flags = key ? kKeyframeFlag : 0;
  if (last && !whole)
  {
    flags |= kLastPartFlag;
  }
  FixedBytes<kFramePartHead> h;
  h.U8(flags).U32(part_frame_);
  if (!whole)
  {
    h.U8(part);
  }
  SendCost sent = l->Send(whole ? Msg::kFrame : Msg::kFramePart, h, au);
  if (!measure)
  {
    return;
  }
  part_cost_.datagrams += cost.datagrams + sent.datagrams;
  part_cost_.refused += cost.refused + sent.refused;
  part_cost_.in_system += cost.in_system + sent.in_system;
  part_bytes_ += h.size() + au.size();
  part_time_ += Clock::now() - start;
  if (last)
  {
    stats_.CountFrame(part_bytes_, part_time_, part_cost_);
  }
}

}  // namespace spanly
