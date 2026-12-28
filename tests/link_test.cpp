// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// TcpLink end to end over loopback, with the test playing the device: the
// reader and writer threads, the Wi-Fi handshake and records, and closing. Run
// under ThreadSanitizer in CI.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <initializer_list>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/link/listeners.hpp"
#include "core/link/send_queue.hpp"
#include "core/link/tcp_link.hpp"
#include "core/security/records.hpp"
#include "tests/udp_endpoint.hpp"

namespace spanly
{
using std::chrono_literals::operator""s;

namespace
{

/// What the link reported, from its own threads.
struct Events
{
  std::mutex m;
  std::condition_variable changed;
  std::optional<Hello> hello;
  std::vector<uint32_t> acks;
  bool closed = false;

  template <class Done>
  bool Wait(Done done)
  {
    std::unique_lock l(m);
    return changed.wait_for(l, 5s, done);
  }
  template <class Update>
  void Apply(Update u)
  {
    std::scoped_lock l(m);
    u();
    changed.notify_all();
  }
};

struct Connection
{
  std::shared_ptr<TcpLink> link;
  net::Socket device;
};

// The paired device the tests play, and the host it connects to.
Bytes DeviceIdBytes()
{
  Bytes id(16, 0x5A);  // not {16, 0x5A}: that would be two bytes
  return id;
}
Bytes HostId()
{
  Bytes id(16, 0xC0);
  return id;
}

Connection Connect(const Bytes& secret, Events& ev)
{
  net::Socket listener = net::ListenTcp(0, true);
  net::Socket device = net::ConnectLoopback(net::LocalPort(listener));
  net::Socket host = net::Accept(listener, 2000);
  auto lookup = [secret](const std::string& id) -> std::optional<Bytes> {
    if (id == ToHex(DeviceIdBytes()))
    {
      return secret;
    }
    return std::nullopt;
  };
  auto link = std::make_shared<TcpLink>(std::move(host), lookup, "test",
                                        HostId(), TestUdp());
  link->on_hello = [&ev](const Hello& h) { ev.Apply([&] { ev.hello = h; }); };
  link->on_ack = [&ev](uint32_t id) {
    ev.Apply([&] { ev.acks.push_back(id); });
  };
  link->on_closed = [&ev] { ev.Apply([&] { ev.closed = true; }); };
  link->Start();
  net::SetReceiveTimeout(device, 5000);
  return {link, std::move(device)};
}

Bytes HelloPayload()
{
  Hello h;
  h.w = 2560;
  h.h = 1600;
  h.dpi = 320;
  return Encode(Msg::kHello, h.Encode());
}

Bytes Ack(uint32_t id)
{
  Bytes p;
  PutU32(p, id);
  return Encode(Msg::kAck, p);
}

bool ReceiveExactly(const net::Socket& s, uint8_t* out, size_t n)
{
  for (size_t got = 0; got < n;)
  {
    int64_t r = net::Receive(s, out + got, n - got);
    if (r <= 0)
    {
      return false;
    }
    got += static_cast<size_t>(r);
  }
  return true;
}

/// The next ACK the host sends (skipping heartbeats). ACK is a type the Reader
/// accepts, so the test uses it for host -> device messages.
std::optional<uint32_t> NextAck(const net::Socket& device, RecordOpener& opener)
{
  Reader reader;
  Bytes raw;
  std::array<uint8_t, 4096> buf{};
  for (auto deadline = Clock::now() + 5s; Clock::now() < deadline;)
  {
    while (auto m = reader.Next())
    {
      if (m->type == Msg::kAck)
      {
        return U32At(m->payload, 0);
      }
    }
    int64_t n = net::Receive(device, buf.data(), buf.size());
    if (n <= 0)
    {
      return std::nullopt;
    }
    raw.insert(raw.end(), buf.data(), buf.data() + n);
    if (!opener.Open(raw, reader))
    {
      return std::nullopt;
    }
  }
  return std::nullopt;
}

/// The next `n` ACKs the host sends, in order (fewer if they stop coming).
std::vector<uint32_t> NextAcks(const net::Socket& device, RecordOpener& opener,
                               size_t n)
{
  Reader reader;
  Bytes raw;
  std::array<uint8_t, 4096> buf{};
  std::vector<uint32_t> ids;
  for (auto deadline = Clock::now() + 5s; Clock::now() < deadline;)
  {
    while (auto m = reader.Next())
    {
      if (m->type == Msg::kAck)
      {
        ids.push_back(U32At(m->payload, 0));
      }
    }
    if (ids.size() >= n)
    {
      break;
    }
    int64_t got = net::Receive(device, buf.data(), buf.size());
    if (got <= 0)
    {
      break;
    }
    raw.insert(raw.end(), buf.data(), buf.data() + got);
    if (!opener.Open(raw, reader))
    {
      break;
    }
  }
  return ids;
}

Bytes Secret(uint8_t fill)
{
  Bytes key(32, fill);  // not {32, fill}: that would be two bytes
  return key;
}

/// The device's side of the Wi-Fi handshake: its keys, or none if the host hung
/// up. The host says its ID before its nonce.
std::optional<crypto::Keys> Handshake(const net::Socket& device,
                                      const Bytes& key,
                                      const Bytes& id = DeviceIdBytes())
{
  auto client_nonce = crypto::Random<crypto::kNonceSize>();
  // Sized once: growing a 4-byte vector here, GCC 15 at -O3 wrongly warns
  // that the copy writes past it (-Warray-bounds).
  Bytes first(crypto::kMagic.size() + id.size() + client_nonce.size());
  auto out = std::ranges::copy(crypto::kMagic, first.begin()).out;
  out = std::ranges::copy(id, out).out;
  std::ranges::copy(client_nonce, out);
  if (!net::SendAll(device, first))
  {
    return std::nullopt;
  }
  Bytes reply(crypto::kIdSize + crypto::kNonceSize);
  if (!ReceiveExactly(device, reply.data(), reply.size()))
  {
    return std::nullopt;
  }
  EXPECT_EQ(Bytes(reply.begin(), reply.begin() + crypto::kIdSize), HostId());
  auto server_nonce =
      ByteView(reply).subspan(crypto::kIdSize).first<crypto::kNonceSize>();
  // The device's send key is the host's receive key.
  return crypto::ClientKeys(key, client_nonce, server_nonce);
}

TEST(TcpLinkTest, WifiLinkReassemblesSplitRecordsAndNoticesClosing)
{
  Events ev;
  Bytes key = Secret(7);
  auto [link, device] = Connect(key, ev);
  auto keys = Handshake(device, key);
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  RecordOpener opener(keys->receive);
  Bytes both = sealer.Seal(HelloPayload());
  Bytes second = sealer.Seal(Ack(7));
  both.insert(both.end(), second.begin(), second.end());
  // Split mid-record: the reader must put it back together.
  ASSERT_TRUE(net::SendAll(device, ByteView(both).first(10)));
  ASSERT_TRUE(net::SendAll(device, ByteView(both).subspan(10)));
  ASSERT_TRUE(ev.Wait([&] { return ev.hello && !ev.acks.empty(); }));
  EXPECT_EQ(ev.hello->w, 2560);
  EXPECT_EQ(ev.hello->dpi, 320);
  EXPECT_TRUE(link->Connected());
  EXPECT_EQ(link->DeviceId(), ToHex(DeviceIdBytes()));

  link->Send(Msg::kAck, ByteView(Ack(42)).subspan(kHeader));
  EXPECT_EQ(NextAck(device, opener), 42U);

  device.Close();
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_FALSE(link->Connected());
}

TEST(TcpLinkTest, WifiLinkEncryptsBothWays)
{
  Events ev;
  Bytes key = Secret(7);
  auto [link, device] = Connect(key, ev);
  auto keys = Handshake(device, key);
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  RecordOpener opener(keys->receive);
  ASSERT_TRUE(net::SendAll(device, sealer.Seal(HelloPayload())));
  ASSERT_TRUE(net::SendAll(device, sealer.Seal(Ack(9))));
  ASSERT_TRUE(ev.Wait([&] { return ev.hello && !ev.acks.empty(); }));
  EXPECT_EQ(ev.acks.front(), 9U);

  link->Send(Msg::kAck, ByteView(Ack(43)).subspan(kHeader));
  EXPECT_EQ(NextAck(device, opener), 43U);

  Bytes tampered = sealer.Seal(Ack(10));
  tampered.back() ^= 1U;
  ASSERT_TRUE(net::SendAll(device, tampered));
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_EQ(ev.acks.size(), 1U);
}

TEST(TcpLinkTest, WifiLinkSendsABurstInOrder)
{
  Events ev;
  auto [link, device] = Connect(Secret(7), ev);
  auto keys = Handshake(device, Secret(7));
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  RecordOpener opener(keys->receive);
  ASSERT_TRUE(net::SendAll(device, sealer.Seal(HelloPayload())));
  ASSERT_TRUE(ev.Wait([&] { return ev.hello.has_value(); }));
  // Queued faster than the writer sends: they go out together, each in a
  // record of its own.
  std::vector<uint32_t> sent;
  for (uint32_t id = 0; id < 200; ++id)
  {
    link->Send(Msg::kAck, ByteView(Ack(id)).subspan(kHeader));
    sent.push_back(id);
  }
  EXPECT_EQ(NextAcks(device, opener, sent.size()), sent);

  device.Close();  // the link's threads use `ev` until they see it close
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
}

TEST(TcpLinkTest, WifiLinkRejectsAnotherPairing)
{
  Events ev;
  auto [link, device] = Connect(Secret(7), ev);
  // The host still answers with its nonce.
  auto keys = Handshake(device, Secret(8));
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  ASSERT_TRUE(net::SendAll(device, sealer.Seal(HelloPayload())));
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_FALSE(ev.hello.has_value());
}

TEST(TcpLinkTest, WifiLinkTakesOnlyAShortFirstRecord)
{
  Events ev;
  auto [link, device] = Connect(Secret(7), ev);
  ASSERT_TRUE(Handshake(device, Secret(8)).has_value());
  Bytes header;
  PutU32(header, static_cast<uint32_t>(kMaxRecord));
  ASSERT_TRUE(net::SendAll(device, header));
  // Closed on the length alone.
  auto sent = Clock::now();
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_LT(Clock::now() - sent, 2s);
  EXPECT_FALSE(ev.hello.has_value());
}

TEST(TcpLinkTest, WifiLinkTakesLongRecordsAfterTheFirst)
{
  Events ev;
  auto [link, device] = Connect(Secret(7), ev);
  auto keys = Handshake(device, Secret(7));
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  ASSERT_TRUE(net::SendAll(device, sealer.Seal(HelloPayload())));
  Bytes frame = Encode(Msg::kShareFrame, Bytes(300000, 1));
  ASSERT_TRUE(net::SendAll(device, sealer.Seal(frame)));
  ASSERT_TRUE(net::SendAll(device, sealer.Seal(Ack(5))));
  ASSERT_TRUE(ev.Wait([&] { return ev.hello && !ev.acks.empty(); }));
  device.Close();
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
}

TEST(TcpLinkTest, WifiLinkWaits5SecondsForTheFirstRecord)
{
  Events ev;
  auto [link, device] = Connect(Secret(7), ev);
  ASSERT_TRUE(Handshake(device, Secret(8)).has_value());
  Bytes header;
  PutU32(header, 1000);
  ASSERT_TRUE(net::SendAll(device, header));
  auto closed = [&] {
    std::scoped_lock l(ev.m);
    return ev.closed;
  };
  auto start = Clock::now();
  while (!closed() && Clock::now() - start < 9s)
  {
    (void)net::SendAll(device, Bytes{0});
    std::this_thread::sleep_for(1s);
  }
  EXPECT_TRUE(closed());
}

/// Whether the host closes `s` within `ms`, having sent nothing on it.
bool ClosedByHost(const net::Socket& s, int ms)
{
  net::SetReceiveTimeout(s, ms);
  uint8_t byte = 0;
  return net::Receive(s, &byte, 1) == 0;
}

TEST(UnpairedLogTest, SaysItOfEachDeviceOnceAMinute)
{
  UnpairedLog log;
  const Clock::time_point start{};
  EXPECT_TRUE(log.Due("a", start));
  EXPECT_TRUE(log.Due("b", start));
  EXPECT_FALSE(log.Due("a", start + std::chrono::seconds(59)));
  EXPECT_TRUE(log.Due("a", start + std::chrono::seconds(60)));
  // Another listener's says it for itself.
  EXPECT_TRUE(UnpairedLog().Due("a", start));
}

TEST(TcpListenerTest, KeepsAtMost64ConnectionsBeforeTheirFirstRecord)
{
  // Any free port: taken by a listener of our own, then given to TcpListener.
  uint16_t port = net::LocalPort(net::ListenTcp(0, true));
  auto lookup = [](const std::string&) -> std::optional<Bytes> {
    return Secret(7);
  };
  auto listener =
      std::make_unique<TcpListener>(port, lookup, HostId(), TestUdp());
  std::mutex m;
  std::vector<std::shared_ptr<TcpLink>> links;
  listener->on_connection = [&](const std::shared_ptr<TcpLink>& l) {
    std::scoped_lock lock(m);
    links.push_back(l);
  };
  if (!listener->SetEnabled(true))
  {
    GTEST_SKIP() << "no port to listen on";
  }

  // A paired device is connected, and proven.
  net::Socket paired = net::ConnectLoopback(port);
  net::SetReceiveTimeout(paired, 5000);
  auto keys = Handshake(paired, Secret(7));
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  ASSERT_TRUE(net::SendAll(paired, sealer.Seal(HelloPayload())));
  RecordOpener opener(keys->receive);
  auto connected = [&] {
    std::scoped_lock lock(m);
    return !links.empty() && links.front()->Connected();
  };
  for (int i = 0; i < 100 && !connected(); ++i)
  {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }
  ASSERT_TRUE(connected());

  // All places but one go to devices that stop after the handshake. Its answer
  // says that the listener has taken the connection: connecting faster than it
  // takes them fills the system's queue, which then leaves some waiting for a
  // second, and the first ones time out meanwhile.
  std::vector<net::Socket> unproven;
  for (int i = 1; i < TcpListener::kMaxUnproven; ++i)
  {
    const net::Socket& s = unproven.emplace_back(net::ConnectLoopback(port));
    net::SetReceiveTimeout(s, 5000);
    ASSERT_TRUE(Handshake(s, Secret(7)).has_value()) << "connection " << i;
  }
  // The last place goes to one that says nothing, and the rest are closed at
  // once: sooner than for their silence, which takes 3 seconds.
  net::Socket silent = net::ConnectLoopback(port);
  for (int i = 0; i < 10; ++i)
  {
    EXPECT_TRUE(ClosedByHost(net::ConnectLoopback(port), 2000)) << i;
  }
  EXPECT_TRUE(connected());  // the paired device is still served

  // The silent one times out and makes room, a moment after it is closed: a
  // paired device gets in again.
  EXPECT_TRUE(ClosedByHost(silent, 5000));
  bool in_again = false;
  for (int i = 0; i < 50 && !in_again; ++i)
  {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    net::Socket again = net::ConnectLoopback(port);
    net::SetReceiveTimeout(again, 5000);
    in_again = Handshake(again, Secret(7)).has_value();
  }
  EXPECT_TRUE(in_again);
  listener->SetEnabled(false);
}

TEST(TcpLinkTest, WifiLinkRejectsADeviceThatIsNotPaired)
{
  Events ev;
  auto [link, device] = Connect(Secret(7), ev);
  // Another device that knows the secret still isn't the paired one: no nonce
  // comes back.
  EXPECT_FALSE(Handshake(device, Secret(7), Bytes(16, 1)).has_value());
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_EQ(link->DeviceId(), "");
}

TEST(TcpLinkTest, WifiLinkRejectsAPlainConnection)
{
  Events ev;
  auto [link, device] = Connect(Secret(7), ev);
  Bytes plain = HelloPayload();
  plain.resize(crypto::kMagic.size() + crypto::kIdSize + crypto::kNonceSize);
  ASSERT_TRUE(net::SendAll(device, plain));
  EXPECT_TRUE(ev.Wait([&] { return ev.closed; }));
}

TEST(RecordsTest, SealedRecordsSurviveAnySplit)
{
  crypto::Key key{};
  key[0] = 1;
  RecordSealer sealer(key);
  Bytes stream;
  for (uint32_t id = 0; id < 3; ++id)
  {
    Bytes r = sealer.Seal(Ack(id));
    stream.insert(stream.end(), r.begin(), r.end());
  }
  for (size_t step = 1; step <= stream.size(); step += 7)
  {
    RecordOpener opener(key);
    Reader reader;
    Bytes raw;
    std::vector<uint32_t> ids;
    for (size_t off = 0; off < stream.size(); off += step)
    {
      size_t n = std::min(step, stream.size() - off);
      raw.insert(raw.end(), stream.begin() + static_cast<ptrdiff_t>(off),
                 stream.begin() + static_cast<ptrdiff_t>(off + n));
      ASSERT_TRUE(opener.Open(raw, reader));
      while (auto m = reader.Next())
      {
        ids.push_back(U32At(m->payload, 0));
      }
    }
    EXPECT_EQ(ids, (std::vector<uint32_t>{0, 1, 2})) << "split every " << step;
  }
}

TEST(RecordSealerTest, SealsEachMessageOfABatchAsARecordOfItsOwn)
{
  crypto::Key key{};
  key[0] = 2;
  Buffer batch;
  EncodeTo(batch, Msg::kAck, ByteView(Ack(1)).subspan(kHeader));
  EncodeTo(batch, Msg::kNop);
  EncodeTo(batch, Msg::kAck, ByteView(Ack(2)).subspan(kHeader));
  Buffer wire;
  RecordSealer(key).SealMessages(wire, batch);

  RecordSealer one_by_one(key);
  Bytes expected;
  for (const Bytes& m : {Ack(1), Encode(Msg::kNop), Ack(2)})
  {
    Bytes r = one_by_one.Seal(m);
    expected.insert(expected.end(), r.begin(), r.end());
  }
  ByteView sealed = wire;
  EXPECT_EQ(Bytes(sealed.begin(), sealed.end()), expected);
}

Bytes Joined(std::initializer_list<Bytes> parts)
{
  Bytes out;
  for (const Bytes& p : parts)
  {
    out.insert(out.end(), p.begin(), p.end());
  }
  return out;
}

Bytes Copy(ByteView v)
{
  return {v.begin(), v.end()};
}

TEST(SendQueueTest, HandsTheWriterEverythingQueuedInOrder)
{
  using Taken = SendQueue::Taken;
  using std::chrono_literals::operator""ms;
  SendQueue q;
  Buffer batch;
  EXPECT_EQ(q.Take(batch, 1ms), Taken::kTimeout);
  EXPECT_TRUE(batch.empty());
  EXPECT_TRUE(q.Idle());

  q.Push(Msg::kAck, ByteView(Ack(1)).subspan(kHeader));
  q.Push(Msg::kAck, ByteView(Ack(2)).subspan(kHeader));
  EXPECT_FALSE(q.Idle());
  ASSERT_EQ(q.Take(batch, 1ms), Taken::kBatch);
  EXPECT_EQ(Copy(batch), Joined({Ack(1), Ack(2)}));
  EXPECT_FALSE(q.Idle());  // until the writer is back for more
  EXPECT_EQ(q.Take(batch, 1ms), Taken::kTimeout);
  EXPECT_TRUE(q.Idle());

  q.Push(Msg::kAck, ByteView(Ack(3)).subspan(kHeader));
  q.Close();  // drops it
  EXPECT_EQ(q.Take(batch), Taken::kClosed);
  q.Push(Msg::kAck, ByteView(Ack(4)).subspan(kHeader));  // dropped too
  q.Reopen();
  q.Push(Msg::kAck, ByteView(Ack(5)).subspan(kHeader));
  ASSERT_EQ(q.Take(batch), Taken::kBatch);
  EXPECT_EQ(Copy(batch), Ack(5));
}

TEST(SendQueueTest, WakesTheWriter)
{
  SendQueue q;
  Buffer batch;
  std::thread writer([&] {
    while (q.Take(batch) == SendQueue::Taken::kBatch)
    {
    }
  });
  q.Push(Msg::kNop);
  q.Close();
  writer.join();  // a writer that never woke would hang here
}

}  // namespace
}  // namespace spanly
