// Copyright 2026 The Spanly Authors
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

#include "core/records.hpp"
#include "core/send_queue.hpp"
#include "core/udp_video.hpp"

namespace {

/// This thread's count, while a test counts.
struct Count {
  bool on = false;
  size_t allocations = 0;
};
Count& ThisThread() {
  thread_local Count count;
  return count;
}

void* Allocate(std::size_t n) {
  Count& c = ThisThread();
  if (c.on) ++c.allocations;
  // NOLINTNEXTLINE(cppcoreguidelines-no-malloc): what operator new is made of
  if (void* p = std::malloc(n == 0 ? 1 : n)) return p;
  throw std::bad_alloc();
}

// NOLINTNEXTLINE(cppcoreguidelines-no-malloc): what operator delete is made of
void Free(void* p) noexcept { std::free(p); }

}  // namespace

// <new> names their parameters with reserved names.
// NOLINTNEXTLINE(readability-inconsistent-declaration-parameter-name)
void* operator new(std::size_t n) { return Allocate(n); }
// NOLINTNEXTLINE(readability-inconsistent-declaration-parameter-name)
void* operator new[](std::size_t n) { return Allocate(n); }
void operator delete(void* p) noexcept { Free(p); }
void operator delete[](void* p) noexcept { Free(p); }
void operator delete(void* p, std::size_t /*size*/) noexcept { Free(p); }
void operator delete[](void* p, std::size_t /*size*/) noexcept { Free(p); }

namespace spanly {
namespace {

using std::chrono_literals::operator""ms;

/// The heap allocations `f` makes on this thread.
template <class F>
size_t AllocationsIn(F f) {
  Count& c = ThisThread();
  c = {.on = true};
  f();
  c.on = false;
  return c.allocations;
}

crypto::Key TestKey() {
  crypto::Key key{};
  key[0] = 1;
  return key;
}

TEST(NoAllocationTest, CountsAllocations) {
  // Called directly: a new-expression's allocation may be optimised away.
  EXPECT_EQ(AllocationsIn([] { ::operator delete(::operator new(1)); }), 1U);
}

/// Video over UDP: every datagram is built in the packetizer's own memory,
/// from the very first frame.
TEST(NoAllocationTest, VideoOverUdp) {
  UdpPacketizer packetizer(TestKey());
  const Bytes picture(300'000, 7);
  const std::array<uint8_t, 5> head{1};
  size_t datagrams = 0;
  EXPECT_EQ(AllocationsIn([&] {
              for (uint32_t id = 0; id < 10; ++id) {
                packetizer.Start(static_cast<uint8_t>(Msg::kFrame), id, head,
                                 picture);
                for (ByteView d = packetizer.Next(); !d.empty();
                     d = packetizer.Next()) {
                  ++datagrams;
                }
              }
            }),
            0U);
  EXPECT_EQ(datagrams, 10 * ((5 + picture.size() + kUdpChunk - 1) / kUdpChunk));
}

/// The same with error correction: parity is made in the packetizer's memory
/// too.
TEST(NoAllocationTest, VideoOverUdpWithParity) {
  UdpPacketizer packetizer(TestKey());
  packetizer.SetFec(true, fec::kMaxOverhead);
  const Bytes picture(300'000, 7);
  const std::array<uint8_t, 5> head{1};
  size_t datagrams = 0;
  EXPECT_EQ(AllocationsIn([&] {
              for (uint32_t id = 0; id < 10; ++id) {
                packetizer.Start(static_cast<uint8_t>(Msg::kFrame), id, head,
                                 picture);
                for (ByteView d = packetizer.Next(); !d.empty();
                     d = packetizer.Next()) {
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
TEST(NoAllocationTest, QueueingAndSealing) {
  SendQueue queue;
  RecordSealer sealer(TestKey());
  Buffer batch, wire;
  const Bytes picture(300'000, 7), audio(1920, 1);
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
              for (int i = 0; i < 10; ++i) burst();
            }),
            0U);
  EXPECT_TRUE(ok);
  EXPECT_EQ(wire.size(), 3 * (4 + crypto::kTagSize + kHeader) + head.size() +
                             picture.size() + 2 * audio.size());
}

}  // namespace
}  // namespace spanly
