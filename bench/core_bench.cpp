// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Google Benchmark for the work the host does for every video frame and audio
// packet: framing messages, reading them back, sealing them for Wi-Fi (records
// over TCP, or datagrams over UDP), handing them to the writer and the system,
// opening what arrives, and finding the parts of an encoded frame. Each reports
// bytes per second, to compare with what the links carry (USB about 55 Mbit/s,
// Wi-Fi less). Run out/build/<preset>/spanly_benchmarks; see docs/building.md.
#include <benchmark/benchmark.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/link/fec.hpp"
#include "core/link/net.hpp"
#include "core/link/send_queue.hpp"
#include "core/link/udp_video.hpp"
#include "core/media/nv12.hpp"
#include "core/protocol/nal.hpp"
#include "core/protocol/protocol.hpp"
#include "core/security/crypto.hpp"
#include "core/security/records.hpp"

namespace spanly
{
namespace
{

// Payload sizes: an input message (a scroll is 19 bytes), 10 ms of 48 kHz
// stereo audio, a typical encoded frame (40 Mbit/s at 60 fps) and a large
// keyframe.
constexpr int64_t kInput = 19;
constexpr int64_t kAudio = 1920;
constexpr int64_t kFrame = 83'000;
constexpr int64_t kKeyframe = 1 << 20;

/// Bytes with no two zeros in a row, so they hold no Annex-B start code (as an
/// encoder's output, which escapes them).
Bytes Payload(int64_t size)
{
  Bytes out(static_cast<size_t>(size));
  uint32_t x = 2463534242U;  // xorshift32
  for (auto& b : out)
  {
    x ^= x << 13U;
    x ^= x >> 17U;
    x ^= x << 5U;
    b = static_cast<uint8_t>(1 + x % 255);
  }
  return out;
}

crypto::Key TestKey()
{
  crypto::Key key{};
  for (size_t i = 0; i < key.size(); ++i)
  {
    key[i] = static_cast<uint8_t>(i);
  }
  return key;
}

void SetThroughput(benchmark::State& state)
{
  state.SetBytesProcessed(state.iterations() * state.range(0));
}

/// A message as written to the USB link.
void EncodeMessage(benchmark::State& state)
{
  Bytes payload = Payload(state.range(0));
  for ([[maybe_unused]] auto iteration : state)
  {
    Bytes message = Encode(Msg::kFrame, payload);
    benchmark::DoNotOptimize(message.data());
  }
  SetThroughput(state);
}
BENCHMARK(EncodeMessage)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

/// The same, queued as the links do: a frame's header and picture copied into
/// memory used again for every frame.
void EncodeIntoBuffer(benchmark::State& state)
{
  Bytes picture = Payload(state.range(0));
  const std::array<uint8_t, 5> head{1};
  Buffer out;
  for ([[maybe_unused]] auto iteration : state)
  {
    out.Clear();
    EncodeTo(out, Msg::kFrame, head, picture);
    benchmark::DoNotOptimize(out.data());
  }
  SetThroughput(state);
}
BENCHMARK(EncodeIntoBuffer)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

/// Messages from the device read back in 16 KiB pieces, as a link delivers
/// them.
void ReadMessages(benchmark::State& state)
{
  Bytes stream;
  for (int i = 0; i < 8; ++i)
  {
    Bytes message = Encode(Msg::kShareFrame, Payload(state.range(0)));
    stream.insert(stream.end(), message.begin(), message.end());
  }
  constexpr size_t kPiece = size_t{16} * 1024;
  for ([[maybe_unused]] auto iteration : state)
  {
    Reader reader;
    for (size_t off = 0; off < stream.size(); off += kPiece)
    {
      reader.Push(ByteView(stream).subspan(off).first(
          std::min(kPiece, stream.size() - off)));
      while (auto message = reader.Next())
      {
        benchmark::DoNotOptimize(message->payload.data());
      }
    }
  }
  state.SetBytesProcessed(state.iterations() *
                          static_cast<int64_t>(stream.size()));
}
BENCHMARK(ReadMessages)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

/// AES-256-GCM on one payload, the Wi-Fi link's encryption.
void SealPayload(benchmark::State& state)
{
  Bytes payload = Payload(state.range(0));
  crypto::Key key = TestKey();
  uint64_t counter = 0;
  for ([[maybe_unused]] auto iteration : state)
  {
    Bytes sealed = crypto::Seal(payload, key, counter++);
    benchmark::DoNotOptimize(sealed.data());
  }
  SetThroughput(state);
}
BENCHMARK(SealPayload)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

/// The same with the key set up once, in place, as the links do.
void SealInPlace(benchmark::State& state)
{
  Bytes data = Payload(state.range(0));
  auto n = static_cast<size_t>(state.range(0));
  data.resize(n + crypto::kTagSize);
  crypto::Aead aead(TestKey());
  uint64_t counter = 0;
  for ([[maybe_unused]] auto iteration : state)
  {
    aead.Seal(data.data(), n, data.data(), counter++);
    benchmark::DoNotOptimize(data.data());
  }
  SetThroughput(state);
}
BENCHMARK(SealInPlace)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

void OpenPayload(benchmark::State& state)
{
  crypto::Key key = TestKey();
  Bytes sealed = crypto::Seal(Payload(state.range(0)), key, 1);
  for ([[maybe_unused]] auto iteration : state)
  {
    auto plain = crypto::Open(sealed, key, 1);
    benchmark::DoNotOptimize(plain);
  }
  SetThroughput(state);
}
BENCHMARK(OpenPayload)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

/// Records from the Wi-Fi link opened and read back as messages, as the link's
/// reader thread gets them: in 64 KiB pieces.
void OpenRecords(benchmark::State& state)
{
  RecordSealer sealer(TestKey());
  Bytes stream;
  for (int i = 0; i < 8; ++i)
  {
    Bytes record =
        sealer.Seal(Encode(Msg::kShareFrame, Payload(state.range(0))));
    stream.insert(stream.end(), record.begin(), record.end());
  }
  constexpr size_t kPiece = size_t{64} * 1024;
  for ([[maybe_unused]] auto iteration : state)
  {
    RecordOpener opener(TestKey());
    Reader reader;
    Bytes raw;
    for (size_t off = 0; off < stream.size(); off += kPiece)
    {
      ByteView piece = ByteView(stream).subspan(off).first(
          std::min(kPiece, stream.size() - off));
      raw.insert(raw.end(), piece.begin(), piece.end());
      if (!opener.Open(raw, reader))
      {
        state.SkipWithError("a record failed to open");
        return;
      }
      while (auto message = reader.Next())
      {
        benchmark::DoNotOptimize(message->payload.data());
      }
    }
  }
  state.SetBytesProcessed(state.iterations() *
                          static_cast<int64_t>(stream.size()));
}
BENCHMARK(OpenRecords)->Arg(kInput)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

/// A framed message sealed into a record, for the Wi-Fi TCP link (into the
/// writer's memory, used again for every batch).
void SealRecord(benchmark::State& state)
{
  Bytes message = Encode(Msg::kFrame, Payload(state.range(0)));
  RecordSealer sealer(TestKey());
  Buffer wire;
  for ([[maybe_unused]] auto iteration : state)
  {
    wire.Clear();
    sealer.SealTo(wire, message);
    benchmark::DoNotOptimize(wire.data());
  }
  SetThroughput(state);
}
BENCHMARK(SealRecord)->Arg(kAudio)->Arg(kFrame)->Arg(kKeyframe);

/// One shard folded into one parity shard, with each kind of instructions
/// this CPU has (0 plain, 1 SSSE3, 2 AVX2, 3 NEON): parity's inner loop.
void ParityMulAdd(benchmark::State& state)
{
  auto simd = static_cast<fec::Simd>(state.range(1));
  if (!fec::Supported(simd))
  {
    state.SkipWithMessage("not on this CPU");
    return;
  }
  Bytes shard = Payload(state.range(0));
  Bytes parity(shard.size());
  for ([[maybe_unused]] auto iteration : state)
  {
    fec::MulRegion(simd, parity.data(), shard.data(), shard.size(), 0x53, true);
    benchmark::DoNotOptimize(parity.data());
  }
  SetThroughput(state);
}
BENCHMARK(ParityMulAdd)->ArgsProduct({{1150}, {0, 1, 2, 3}});

/// A frame split into sealed datagrams with their parity, for video over UDP,
/// at the usual and the highest overhead (percent).
void PacketizeForUdp(benchmark::State& state)
{
  Bytes payload = Payload(state.range(0));
  UdpPacketizer packetizer(TestKey());
  packetizer.SetOverhead(static_cast<double>(state.range(1)) / 100);
  uint32_t id = 0;
  for ([[maybe_unused]] auto iteration : state)
  {
    packetizer.Start(Msg::kFrame, id++, payload);
    for (ByteView d = packetizer.Next(); !d.empty(); d = packetizer.Next())
    {
      benchmark::DoNotOptimize(d.data());
    }
  }
  SetThroughput(state);
}
BENCHMARK(PacketizeForUdp)
    ->Args({kFrame, 15})
    ->Args({kKeyframe, 15})
    ->Args({kKeyframe, 50});

/// A frame and two audio packets as the Wi-Fi TCP link sends them, all but the
/// socket's write: queued for the writer, taken at once and sealed, each
/// message into a record of its own.
void QueueAndSealForTcp(benchmark::State& state)
{
  SendQueue queue;
  RecordSealer sealer(TestKey());
  Buffer batch;
  Buffer wire;
  const Bytes picture = Payload(state.range(0));
  const Bytes audio = Payload(kAudio);
  const std::array<uint8_t, 5> head{1};
  for ([[maybe_unused]] auto iteration : state)
  {
    queue.Push(Msg::kFrame, head, picture);
    queue.Push(Msg::kAudio, audio);
    queue.Push(Msg::kAudio, audio);
    queue.Take(batch, std::chrono::milliseconds(0));
    wire.Clear();
    sealer.SealMessages(wire, batch);
    benchmark::DoNotOptimize(wire.data());
  }
  state.SetBytesProcessed(state.iterations() * (state.range(0) + 2 * kAudio));
}
BENCHMARK(QueueAndSealForTcp)->Arg(kFrame)->Arg(kKeyframe);

/// A frame packetized and sent as the Wi-Fi link sends video over UDP, from
/// the same kind of socket, to another on this computer (loopback): the
/// system's sendto, once a datagram, is most of what it costs. Wi-Fi's driver
/// costs more than loopback; --stats measures that.
void SendOverLoopbackUdp(benchmark::State& state)
{
  // The receiver's address, as the video socket sees it: from its first
  // datagram.
  net::Socket sender = net::BindUdp(0);
  net::Socket receiver = net::Udp(false);
  const std::array<uint8_t, 1> ping{0};
  net::SendBroadcast(receiver, {127, 0, 0, 1}, net::LocalPort(sender), ping);
  std::array<uint8_t, 2048> buf{};
  net::Address to;
  if (!sender.Valid() || !receiver.Valid() ||
      net::ReceiveFrom(sender, buf.data(), buf.size(), to, 1000) <= 0)
  {
    state.SkipWithError("no UDP over loopback");
    return;
  }
  Bytes payload = Payload(state.range(0));
  UdpPacketizer packetizer(TestKey());
  uint32_t id = 0;
  int64_t datagrams = 0;
  int64_t refused = 0;
  for ([[maybe_unused]] auto iteration : state)
  {
    packetizer.Start(Msg::kFrame, id++, payload);
    for (ByteView d = packetizer.Next(); !d.empty(); d = packetizer.Next())
    {
      ++datagrams;
      if (!net::SendTo(sender, to, d))
      {
        ++refused;
      }
    }
    // The receiver keeps up between frames, as a device would.
    state.PauseTiming();
    net::Address from;
    while (net::ReceiveFrom(receiver, buf.data(), buf.size(), from, 0) > 0)
    {
    }
    state.ResumeTiming();
  }
  SetThroughput(state);
  state.counters["datagrams"] = benchmark::Counter(
      static_cast<double>(datagrams), benchmark::Counter::kAvgIterations);
  state.counters["refused"] = static_cast<double>(refused);
}
BENCHMARK(SendOverLoopbackUdp)->Arg(kFrame)->Arg(kKeyframe);

/// An H.264 keyframe as the encoder hands it over: SPS, PPS and IDR slices.
Bytes Keyframe(int64_t size)
{
  spanly::Bytes out;
  auto add = [&out](uint8_t type, int64_t length) {
    out.insert(out.end(), {0, 0, 0, 1, type});
    Bytes body = Payload(length);
    out.insert(out.end(), body.begin(), body.end());
  };
  add(0x67, 20);  // SPS
  add(0x68, 4);   // PPS
  for (int slice = 0; slice < 4; ++slice)
  {
    add(0x65, size / 4);
  }
  return out;
}

/// Finding the NAL units of a frame (start-code scan).
void FindNalUnits(benchmark::State& state)
{
  Bytes frame = Keyframe(state.range(0));
  for ([[maybe_unused]] auto iteration : state)
  {
    for (ByteView unit : NalUnits(frame))
    {
      benchmark::DoNotOptimize(unit.data());
    }
  }
  SetThroughput(state);
}
BENCHMARK(FindNalUnits)->Arg(kFrame)->Arg(kKeyframe);

/// Moving a keyframe's parameter sets to the decoder configuration.
void SplitKeyframe(benchmark::State& state)
{
  Bytes frame = Keyframe(state.range(0));
  SplitAccessUnit split;  // kept by the encoder, as here
  for ([[maybe_unused]] auto iteration : state)
  {
    split.Split(frame);
    benchmark::DoNotOptimize(split.picture.data());
  }
  SetThroughput(state);
}
BENCHMARK(SplitKeyframe)->Arg(kFrame)->Arg(kKeyframe);

}  // namespace
}  // namespace spanly

// A captured 2560x1600 screen to the 2304x1440 stream (Windows' CPU path), with
// SIMD and without.
template <void (*kConvert)(const uint8_t*, int, int, int, int, int,
                           spanly::Nv12Rows&, spanly::Bytes&)>
static void ConvertNv12(benchmark::State& state)
{
  const int sw = 2560;
  const int sh = 1600;
  const int w = 2304;
  const int h = 1440;
  std::vector<uint8_t> src(static_cast<size_t>(sw) * sh * 4);
  for (size_t i = 0; i < src.size(); ++i)
  {
    src[i] = static_cast<uint8_t>(i * 31);
  }
  spanly::Bytes out;
  spanly::Nv12Rows rows;
  for (auto _ : state)
  {
    kConvert(src.data(), sw, sh, sw * 4, w, h, rows, out);
    benchmark::DoNotOptimize(out.data());
  }
}
BENCHMARK(ConvertNv12<spanly::BgraToNv12>)->Name("BgraToNv12/simd");
BENCHMARK(ConvertNv12<spanly::BgraToNv12Plain>)->Name("BgraToNv12/plain");
