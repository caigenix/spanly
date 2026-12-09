// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// TcpLink end to end over loopback, with the test playing the tablet: the
// reader and writer threads, the Wi-Fi handshake and records, and closing. Run
// under ThreadSanitizer in CI.
#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "core/records.hpp"
#include "core/tcp_link.hpp"

namespace spanly {
using std::chrono_literals::operator""s;

namespace {

/// What the link reported, from its own threads.
struct Events {
  std::mutex m;
  std::condition_variable changed;
  std::optional<Hello> hello;
  std::vector<uint32_t> acks;
  bool closed = false;

  template <class Done>
  bool Wait(Done done) {
    std::unique_lock l(m);
    return changed.wait_for(l, 5s, done);
  }
  template <class Update>
  void Apply(Update u) {
    std::scoped_lock l(m);
    u();
    changed.notify_all();
  }
};

struct Connection {
  std::shared_ptr<TcpLink> link;
  net::Socket tablet;
};

// The paired tablet the tests play, and the host it connects to.
Bytes TabletId() {
  Bytes id(16, 0x5A);  // not {16, 0x5A}: that would be two bytes
  return id;
}
Bytes HostId() {
  Bytes id(16, 0xC0);
  return id;
}

Connection Connect(const Bytes& secret, Events& ev) {
  net::Socket listener = net::ListenTcp(0, true);
  net::Socket tablet = net::ConnectLoopback(net::LocalPort(listener));
  net::Socket host = net::Accept(listener, 2000);
  auto lookup = [secret](const std::string& id) -> std::optional<Bytes> {
    if (id == ToHex(TabletId())) return secret;
    return std::nullopt;
  };
  auto link =
      std::make_shared<TcpLink>(std::move(host), lookup, "test", HostId());
  link->on_hello = [&ev](const Hello& h) { ev.Apply([&] { ev.hello = h; }); };
  link->on_ack = [&ev](uint32_t id) {
    ev.Apply([&] { ev.acks.push_back(id); });
  };
  link->on_closed = [&ev] { ev.Apply([&] { ev.closed = true; }); };
  link->Start();
  net::SetReceiveTimeout(tablet, 5000);
  return {link, std::move(tablet)};
}

Bytes HelloPayload() {
  Hello h;
  h.w = 2560;
  h.h = 1600;
  h.dpi = 320;
  return Encode(Msg::kHello, h.Encode());
}

Bytes Ack(uint32_t id) {
  Bytes p;
  PutU32(p, id);
  return Encode(Msg::kAck, p);
}

bool ReceiveExactly(const net::Socket& s, uint8_t* out, size_t n) {
  for (size_t got = 0; got < n;) {
    int64_t r = net::Receive(s, out + got, n - got);
    if (r <= 0) return false;
    got += static_cast<size_t>(r);
  }
  return true;
}

/// The next ACK the host sends (skipping heartbeats). ACK is a type the Reader
/// accepts, so the test uses it for host -> tablet messages.
std::optional<uint32_t> NextAck(const net::Socket& tablet,
                                RecordOpener& opener) {
  Reader reader;
  Bytes raw;
  uint8_t buf[4096];
  for (auto deadline = Clock::now() + 5s; Clock::now() < deadline;) {
    while (auto m = reader.Next()) {
      if (m->type == static_cast<uint8_t>(Msg::kAck))
        return U32At(m->payload, 0);
    }
    int64_t n = net::Receive(tablet, buf, sizeof buf);
    if (n <= 0) return std::nullopt;
    raw.insert(raw.end(), buf, buf + n);
    if (!opener.Open(raw, reader)) return std::nullopt;
  }
  return std::nullopt;
}

Bytes Secret(uint8_t fill) {
  Bytes key(32, fill);  // not {32, fill}: that would be two bytes
  return key;
}

/// The tablet's side of the Wi-Fi handshake: its keys, or none if the host hung
/// up. The host says its ID before its nonce.
std::optional<crypto::Keys> Handshake(const net::Socket& tablet,
                                      const Bytes& key,
                                      const Bytes& id = TabletId()) {
  Bytes first(crypto::kMagic.begin(), crypto::kMagic.end());
  first.insert(first.end(), id.begin(), id.end());
  Bytes client_nonce = crypto::Random(crypto::kNonceSize);
  first.insert(first.end(), client_nonce.begin(), client_nonce.end());
  if (!net::SendAll(tablet, first)) return std::nullopt;
  Bytes reply(crypto::kIdSize + crypto::kNonceSize);
  if (!ReceiveExactly(tablet, reply.data(), reply.size())) return std::nullopt;
  EXPECT_EQ(Bytes(reply.begin(), reply.begin() + crypto::kIdSize), HostId());
  Bytes server_nonce(reply.begin() + crypto::kIdSize, reply.end());
  // The tablet's send key is the host's receive key.
  return crypto::ClientKeys(key, client_nonce, server_nonce);
}

TEST(TcpLinkTest, WifiLinkReassemblesSplitRecordsAndNoticesClosing) {
  Events ev;
  Bytes key = Secret(7);
  auto [link, tablet] = Connect(key, ev);
  auto keys = Handshake(tablet, key);
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  RecordOpener opener(keys->receive);
  Bytes both = sealer.Seal(HelloPayload());
  Bytes second = sealer.Seal(Ack(7));
  both.insert(both.end(), second.begin(), second.end());
  // Split mid-record: the reader must put it back together.
  ASSERT_TRUE(net::SendAll(tablet, ByteView(both).first(10)));
  ASSERT_TRUE(net::SendAll(tablet, ByteView(both).subspan(10)));
  ASSERT_TRUE(ev.Wait([&] { return ev.hello && !ev.acks.empty(); }));
  EXPECT_EQ(ev.hello->w, 2560);
  EXPECT_EQ(ev.hello->dpi, 320);
  EXPECT_TRUE(link->Connected());
  EXPECT_EQ(link->DeviceId(), ToHex(TabletId()));

  link->Send(Msg::kAck, ByteView(Ack(42)).subspan(kHeader));
  EXPECT_EQ(NextAck(tablet, opener), 42U);

  tablet.Close();
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_FALSE(link->Connected());
}

TEST(TcpLinkTest, WifiLinkEncryptsBothWays) {
  Events ev;
  Bytes key = Secret(7);
  auto [link, tablet] = Connect(key, ev);
  auto keys = Handshake(tablet, key);
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  RecordOpener opener(keys->receive);
  ASSERT_TRUE(net::SendAll(tablet, sealer.Seal(HelloPayload())));
  ASSERT_TRUE(net::SendAll(tablet, sealer.Seal(Ack(9))));
  ASSERT_TRUE(ev.Wait([&] { return ev.hello && !ev.acks.empty(); }));
  EXPECT_EQ(ev.acks.front(), 9U);

  link->Send(Msg::kAck, ByteView(Ack(43)).subspan(kHeader));
  EXPECT_EQ(NextAck(tablet, opener), 43U);

  Bytes tampered = sealer.Seal(Ack(10));
  tampered.back() ^= 1U;
  ASSERT_TRUE(net::SendAll(tablet, tampered));
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_EQ(ev.acks.size(), 1U);
}

TEST(TcpLinkTest, WifiLinkRejectsAnotherPairing) {
  Events ev;
  auto [link, tablet] = Connect(Secret(7), ev);
  // The host still answers with its nonce.
  auto keys = Handshake(tablet, Secret(8));
  ASSERT_TRUE(keys.has_value());
  RecordSealer sealer(keys->send);
  ASSERT_TRUE(net::SendAll(tablet, sealer.Seal(HelloPayload())));
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_FALSE(ev.hello.has_value());
}

TEST(TcpLinkTest, WifiLinkRejectsADeviceThatIsNotPaired) {
  Events ev;
  auto [link, tablet] = Connect(Secret(7), ev);
  // Another device that knows the secret still isn't the paired one: no nonce
  // comes back.
  EXPECT_FALSE(Handshake(tablet, Secret(7), Bytes(16, 1)).has_value());
  ASSERT_TRUE(ev.Wait([&] { return ev.closed; }));
  EXPECT_EQ(link->DeviceId(), "");
}

TEST(TcpLinkTest, WifiLinkRejectsAPlainConnection) {
  Events ev;
  auto [link, tablet] = Connect(Secret(7), ev);
  Bytes plain = HelloPayload();
  plain.resize(crypto::kMagic.size() + crypto::kIdSize + crypto::kNonceSize);
  ASSERT_TRUE(net::SendAll(tablet, plain));
  EXPECT_TRUE(ev.Wait([&] { return ev.closed; }));
}

TEST(RecordsTest, SealedRecordsSurviveAnySplit) {
  crypto::Key key{};
  key[0] = 1;
  RecordSealer sealer(key);
  Bytes stream;
  for (uint32_t id = 0; id < 3; ++id) {
    Bytes r = sealer.Seal(Ack(id));
    stream.insert(stream.end(), r.begin(), r.end());
  }
  for (size_t step = 1; step <= stream.size(); step += 7) {
    RecordOpener opener(key);
    Reader reader;
    Bytes raw;
    std::vector<uint32_t> ids;
    for (size_t off = 0; off < stream.size(); off += step) {
      size_t n = std::min(step, stream.size() - off);
      raw.insert(raw.end(), stream.begin() + static_cast<ptrdiff_t>(off),
                 stream.begin() + static_cast<ptrdiff_t>(off + n));
      ASSERT_TRUE(opener.Open(raw, reader));
      while (auto m = reader.Next()) ids.push_back(U32At(m->payload, 0));
    }
    EXPECT_EQ(ids, (std::vector<uint32_t>{0, 1, 2})) << "split every " << step;
  }
}

}  // namespace
}  // namespace spanly
