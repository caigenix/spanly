// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// What the host does for every frame allocates nothing once it has warmed up:
// this program replaces operator new to count the allocations each test makes
// on its own thread. (A program of its own, so the other tests, and Valgrind
// running them, keep the usual allocator.)
#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <span>

#include "core/link/link.hpp"
#include "core/link/send_queue.hpp"
#include "core/link/udp_video.hpp"
#include "core/protocol/flow.hpp"
#include "core/protocol/nal.hpp"
#include "core/security/records.hpp"

namespace
{

/// This thread's count, while a test counts.
struct Count
{
  bool on = false;
  size_t allocations = 0;
};
Count& ThisThread()
{
  // One per thread, for operator new, which can't be handed anything.
  thread_local Count count;
  return count;
}

void* Allocate(std::size_t n)
{
  Count& c = ThisThread();
  if (c.on)
  {
    ++c.allocations;
  }
  // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): what operator new is made of
  if (void* p = std::malloc(n == 0 ? 1 : n))
  {
    return p;
  }
  throw std::bad_alloc();
}

void Free(void* p) noexcept
{
  // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): what delete is made of
  std::free(p);
}

}  // namespace

// <new> names their parameters with reserved names.
// NOLINTNEXTLINE(readability-inconsistent-declaration-parameter-name)
void* operator new(std::size_t n)
{
  return Allocate(n);
}
// NOLINTNEXTLINE(readability-inconsistent-declaration-parameter-name)
void* operator new[](std::size_t n)
{
  return Allocate(n);
}
void operator delete(void* p) noexcept
{
  Free(p);
}
void operator delete[](void* p) noexcept
{
  Free(p);
}
void operator delete(void* p, std::size_t /*size*/) noexcept
{
  Free(p);
}
void operator delete[](void* p, std::size_t /*size*/) noexcept
{
  Free(p);
}

namespace spanly
{
namespace
{

using std::chrono_literals::operator""ms;

/// The heap allocations `f` makes on this thread.
template <class F>
size_t AllocationsIn(F f)
{
  Count& c = ThisThread();
  c = {.on = true};
  f();
  c.on = false;
  return c.allocations;
}

crypto::Key TestKey()
{
  crypto::Key key{};
  key[0] = 1;
  return key;
}

TEST(NoAllocationTest, CountsAllocations)
{
  // Called directly: a new-expression's allocation may be optimised away.
  EXPECT_EQ(AllocationsIn([] { ::operator delete(::operator new(1)); }), 1U);
}

/// Video over UDP: every datagram, parity included, is built in the
/// packetizer's own memory, from the very first frame.
TEST(NoAllocationTest, VideoOverUdp)
{
  UdpPacketizer packetizer(TestKey());
  packetizer.SetOverhead(fec::kMaxOverhead);
  const Bytes picture(300'000, 7);
  const std::array<uint8_t, 5> head{1};
  size_t datagrams = 0;
  EXPECT_EQ(AllocationsIn([&] {
              for (uint32_t id = 0; id < 10; ++id)
              {
                packetizer.Start(Msg::kFrame, id, head, picture);
                for (ByteView d = packetizer.Next(); !d.empty();
                     d = packetizer.Next())
                {
                  ++datagrams;
                }
              }
            }),
            0U);
  // 261 data shards in five blocks (53, 52, 52, 52, 52), each with half as
  // many parity shards, rounded up.
  EXPECT_EQ(datagrams, 10U * (261 + 27 + (4 * 26)));
}

/// Over TCP (Wi-Fi) and USB: frames and audio queued for the link's writer,
/// which takes them all at once and seals each into a record. Once its two
/// buffers have both held the largest burst, nothing more is allocated.
TEST(NoAllocationTest, QueueingAndSealing)
{
  SendQueue queue;
  RecordSealer sealer(TestKey());
  Buffer batch;
  Buffer wire;
  const Bytes picture(300'000, 7);
  const Bytes audio(1920, 1);
  const std::array<uint8_t, 5> head{1};
  bool ok = true;
  auto burst = [&] {
    queue.Push(Msg::kFrame, head, picture);
    queue.Push(Msg::kAudio, audio);
    queue.Push(Msg::kAudio, audio);
    ok = ok && queue.Take(batch, 0ms) == SendQueue::Taken::kBatch;
    wire.Clear();
    sealer.SealMessages(wire, batch);
  };
  burst();
  burst();
  EXPECT_EQ(AllocationsIn([&] {
              for (int i = 0; i < 10; ++i)
              {
                burst();
              }
            }),
            0U);
  EXPECT_TRUE(ok);
  EXPECT_EQ(wire.size(), 3 * (4 + crypto::kTagSize + kHeader) + head.size() +
                             picture.size() + 2 * audio.size());
}

/// Records coming in over Wi-Fi (a device sharing its screen, or the viewer's
/// video): each is opened where it lies, with the key set up once, so once the
/// reader's buffer has held the largest burst, opening allocates nothing.
TEST(NoAllocationTest, OpeningRecords)
{
  RecordSealer sealer(TestKey());
  RecordOpener opener(TestKey());
  Reader reader;
  const Bytes picture(300'000, 7);
  const Bytes audio(1920, 1);
  const std::array<uint8_t, 5> head{1};
  Buffer messages;
  Buffer wire;
  Bytes raw;
  size_t opened = 0;
  size_t allocations = 0;
  bool ok = true;
  auto burst = [&](bool count) {
    messages.Clear();
    EncodeTo(messages, Msg::kShareFrame, head, picture);
    EncodeTo(messages, Msg::kShareAudio, audio);
    EncodeTo(messages, Msg::kShareAudio, audio);
    wire.Clear();
    sealer.SealMessages(wire, messages);
    ByteView sealed = wire;
    raw.insert(raw.end(), sealed.begin(), sealed.end());
    size_t made = AllocationsIn([&] {
      ok = opener.Open(raw, reader) && ok;
      while (reader.Next())
      {
        ++opened;
      }
    });
    if (count)
    {
      allocations += made;
    }
  };
  burst(false);
  burst(false);
  for (int i = 0; i < 10; ++i)
  {
    burst(true);
  }
  EXPECT_EQ(allocations, 0U);
  EXPECT_TRUE(ok);
  EXPECT_TRUE(raw.empty());
  EXPECT_EQ(opened, 12U * 3);
}

/// A link fed the bytes a device sent.
class FedLink : public Link
{
 public:
  void Feed(ByteView wire)
  {
    reader_.Push(wire);
    Drain(reader_);
  }

 private:
  Reader reader_;
};

/// The device's input, and the pictures and sound it shares: each message is
/// read where it lies in the reader's buffer and handed on as plain values or
/// a view, so once that buffer has held the largest burst, nothing more is
/// allocated.
TEST(NoAllocationTest, MessagesFromTheDevice)
{
  FedLink link;
  size_t heard = 0;
  link.on_touch = [&](TouchAction, float, float) { ++heard; };
  link.on_pen = [&](const PenEvent&) { ++heard; };
  link.on_mouse = [&](const MouseEvent&) { ++heard; };
  link.on_key = [&](const KeyEvent&) { ++heard; };
  link.on_touches = [&](std::span<const Finger> f) { heard += f.size(); };
  link.on_share_frame = [&](ByteView) { ++heard; };
  link.on_share_audio = [&](ByteView) { ++heard; };
  std::array<Finger, kMaxTouches> fingers{};
  KeyEvent key{
      .kind = KeyEvent::Kind::kHid, .pressed = true, .usage = 4, .text = {}};
  Buffer wire;
  EncodeTo(wire, Msg::kTouch, FixedBytes<kTouchLength>().U8(0).F32(0).F32(0));
  EncodeTo(wire, Msg::kPen, PenEvent{}.Encode());
  EncodeTo(wire, Msg::kMouse, MouseEvent{}.Encode());
  EncodeTo(wire, Msg::kKey, key.Encode());
  EncodeTo(wire, Msg::kTouches, EncodeTouches(fingers));
  EncodeTo(wire, Msg::kShareFrame, Bytes(300'000, 7));
  EncodeTo(wire, Msg::kShareAudio, Bytes(1920, 1));
  link.Feed(wire);
  link.Feed(wire);
  heard = 0;
  EXPECT_EQ(AllocationsIn([&] {
              for (int i = 0; i < 10; ++i)
              {
                link.Feed(wire);
              }
            }),
            0U);
  EXPECT_EQ(heard, 10U * (6 + kMaxTouches));
}

/// What the other side of those messages costs a computer showing another's
/// screen: nothing, from the first one.
TEST(NoAllocationTest, EncodingInput)
{
  std::array<Finger, kMaxTouches> fingers{};
  size_t bytes = 0;
  EXPECT_EQ(AllocationsIn([&] {
              bytes += PenEvent{}.Encode().size();
              bytes += MouseEvent{}.Encode().size();
              bytes += EncodeTouches(fingers).size();
            }),
            0U);
  EXPECT_EQ(bytes, kPenLength + kMouseLength + 1 + kFingerLength * kMaxTouches);
}

/// Frames sent and ACKed, whether or not every one is.
TEST(NoAllocationTest, FlowControl)
{
  FlowControl flow;
  flow.Reset(kWifiInFlight);
  size_t timed = 0;
  EXPECT_EQ(AllocationsIn([&] {
              for (int i = 0; i < 100; ++i)
              {
                uint32_t id = flow.RegisterFrame(Clock::now());
                if (i % 3 == 0 && flow.Acked(id))
                {
                  ++timed;
                }
                (void)flow.TooManyInFlight();
              }
            }),
            0U);
  EXPECT_EQ(timed, 34U);
}

/// A keyframe's parameter sets moved out: into the same memory every time.
TEST(NoAllocationTest, SplittingKeyframes)
{
  Bytes keyframe{0, 0, 0, 1, 0x67, 1, 0, 0, 1, 0x68, 2, 0, 0, 1, 0x65};
  keyframe.resize(300'000, 7);
  SplitAccessUnit split;
  split.Split(keyframe);
  EXPECT_EQ(AllocationsIn([&] {
              for (int i = 0; i < 10; ++i)
              {
                split.Split(keyframe);
              }
            }),
            0U);
  EXPECT_EQ(split.config.size(), 2 * (4 + 2U));
  // Its start code has one byte more than in the stream.
  EXPECT_EQ(split.picture.size(), keyframe.size() - 11 + 1);
}

}  // namespace
}  // namespace spanly
