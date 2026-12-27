// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A computer as the viewer of another one: the addresses a user types, the
// beacons it hears, the hosts it keeps, pairing by code from the viewer's
// side, and its Wi-Fi link end to end against the host's own TcpLink over
// loopback. Run under ThreadSanitizer in CI.
#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/discovery/discovery.hpp"
#include "core/discovery/viewer_hosts.hpp"
#include "core/link/tcp_client.hpp"
#include "core/link/tcp_link.hpp"
#include "core/security/code_pairing.hpp"
#include "tests/udp_endpoint.hpp"

namespace spanly
{
using std::chrono_literals::operator""s;

namespace
{

Bytes Filled(size_t n, uint8_t value)
{
  Bytes b(n, value);  // not {n, value}: that would be two bytes
  return b;
}

Bytes Beacon(const char* magic, const Bytes& id, const std::string& name)
{
  Bytes p(magic, magic + 4);
  p.insert(p.end(), id.begin(), id.end());
  p.insert(p.end(), name.begin(), name.end());
  return p;
}

}  // namespace

TEST(ParseAddressTest, TakesNamesAddressesAndPorts)
{
  auto a = ParseAddress("  studio.local ", 27184);
  ASSERT_TRUE(a);
  EXPECT_EQ(a->host, "studio.local");
  EXPECT_EQ(a->port, 27184);
  a = ParseAddress("100.64.0.2:4000", 27184);
  ASSERT_TRUE(a);
  EXPECT_EQ(a->host, "100.64.0.2");
  EXPECT_EQ(a->port, 4000);
  a = ParseAddress("[fd7a:115c::1]:27200", 27184);
  ASSERT_TRUE(a);
  EXPECT_EQ(a->host, "fd7a:115c::1");
  EXPECT_EQ(a->port, 27200);
  a = ParseAddress("fd7a:115c::1", 27184);  // a bare IPv6 address: no port
  ASSERT_TRUE(a);
  EXPECT_EQ(a->host, "fd7a:115c::1");
  EXPECT_EQ(a->port, 27184);
  for (const char* bad : {"", "   ", "host:", "host:0", "host:99999",
                          "host:12ab", "two words", "[::1", "[::1]x"})
  {
    EXPECT_FALSE(ParseAddress(bad, 27184)) << bad;
  }
}

TEST(ConnectTcpTest, ReachesAListenerAndGivesUpOnNone)
{
  net::Socket listener = net::ListenTcp(0, true);
  uint16_t port = net::LocalPort(listener);
  net::Socket s = ConnectTcp("127.0.0.1", port, 2000);
  EXPECT_TRUE(s.Valid());
  listener.Close();
  EXPECT_FALSE(ConnectTcp("127.0.0.1", port, 500).Valid());
}

TEST(DiscoveryTest, ListsHostsNearbyAndThoseOpenToPairing)
{
  Bytes own = Filled(16, 9);
  Bytes studio = Filled(16, 1);
  Bytes desk = Filled(16, 2);
  Discovery d(ToHex(own), 0);  // not started: the test plays the network
  d.Hear(Beacon("SPB2", studio, "Studio"), "192.168.1.5", false);
  d.Hear(Beacon("SPB2", studio, "Studio"), "fe80::5%en0", true);
  d.Hear(Beacon("SPB3", desk, "Desk"), "fe80::7%en0", true);
  d.Hear(Beacon("SPB2", own, "This one"), "192.168.1.9", false);
  d.Hear(Bytes{'S', 'P', 'B', '1', 'x'}, "192.168.1.6", false);
  d.Hear(Bytes{'S', 'P', 'B', '2'}, "192.168.1.6", false);
  auto nearby = d.Nearby();
  ASSERT_EQ(nearby.size(), 2U);
  EXPECT_EQ(nearby[0].name, "Desk");
  EXPECT_TRUE(nearby[0].pairable);
  EXPECT_EQ(nearby[0].address, "fe80::7%en0");
  EXPECT_EQ(nearby[1].name, "Studio");
  EXPECT_EQ(nearby[1].id, ToHex(studio));
  EXPECT_FALSE(nearby[1].pairable);
  EXPECT_EQ(nearby[1].address, "192.168.1.5");  // IPv4 first
}

TEST(DiscoveryTest, RemembersAtMost64Hosts)
{
  Discovery d(ToHex(Filled(16, 9)), 0);
  for (uint32_t i = 0; i < 10000; ++i)
  {
    Bytes id = Filled(16, 1);
    id[0] = static_cast<uint8_t>(i >> 8U);
    id[1] = static_cast<uint8_t>(i);
    d.Hear(Beacon("SPB3", id, "Host"), "192.168.1.5", false);
  }
  EXPECT_EQ(d.Nearby().size(), 64U);
}

TEST(DiscoveryTest, ANameStaysOnOneLine)
{
  auto h =
      ParseBeacon(Beacon("SPB2", Filled(16, 1), "Desk\nin the\x7F\toffice"));
  ASSERT_TRUE(h);
  EXPECT_EQ(h->name, "Desk in the  office");
  h = ParseBeacon(Beacon("SPB2", Filled(16, 1), "โต๊ะ é"));  // UTF-8 stays
  ASSERT_TRUE(h);
  EXPECT_EQ(h->name, "โต๊ะ é");
}

TEST(ViewerHostsTest, PairsRemembersAndForgets)
{
  std::string saved;
  ViewerHosts hosts("", [&](const std::string& s) { saved = s; });
  std::string a = ToHex(Filled(16, 1));
  std::string b = ToHex(Filled(16, 2));
  hosts.Pair(a, "Studio", Filled(32, 7));
  hosts.Remember(a, "100.64.0.2");
  hosts.Pair(b, "Desk", Filled(32, 8));
  hosts.Pair(a, "Studio Mac", Filled(32, 9));  // paired again: keeps address
  ASSERT_EQ(hosts.List().size(), 2U);
  EXPECT_EQ(hosts.List().front().id, a);
  EXPECT_EQ(hosts.Find(a)->address, "100.64.0.2");
  EXPECT_EQ(hosts.SecretFor(a), Filled(32, 9));
  EXPECT_FALSE(hosts.SecretFor(ToHex(Filled(16, 3))));
  ViewerHosts again(saved, nullptr);
  ASSERT_EQ(again.List().size(), 2U);
  EXPECT_EQ(again.Find(a)->name, "Studio Mac");
  EXPECT_EQ(again.Find(b)->address, "");
  hosts.Forget(a);
  EXPECT_FALSE(hosts.Find(a));
  for (uint8_t i = 10; i < 20; ++i)
  {
    hosts.Pair(ToHex(Filled(16, i)), "Host", Filled(32, i));
  }
  EXPECT_EQ(hosts.List().size(), ViewerHosts::kMax);
  EXPECT_TRUE(hosts.Find(ToHex(Filled(16, 19))));  // the newest stays
}

TEST(ViewerHostsTest, SavedListSurvivesOddNamesAndSkipsBadLines)
{
  std::string a = ToHex(Filled(16, 1));
  std::string text = ViewerHosts::Encode(
      {{a, "Tab\there\nand there", Filled(32, 7), 5, "[fd7a::1]:4000"}});
  text += "not a host line\n" + a + " 00 5 41 -\n";
  auto list = ViewerHosts::Decode(text);
  ASSERT_EQ(list.size(), 1U);
  EXPECT_EQ(list[0].name, "Tab\there\nand there");
  EXPECT_EQ(list[0].address, "[fd7a::1]:4000");
  EXPECT_EQ(list[0].last_used, 5);
}

namespace
{

/// Pairing by code over loopback: this computer as the viewer against the
/// host's own side. The host's user agrees; the viewer's says `viewer_yes`.
struct Paired
{
  std::optional<pairing::Agreement> viewer;
  std::optional<pairing::Agreement> host;
  std::optional<Bytes> secret;
};

Paired PairOverLoopback(bool viewer_yes, const Bytes& secret)
{
  net::Socket listener = net::ListenTcp(0, true);
  net::Socket viewer = net::ConnectLoopback(net::LocalPort(listener));
  net::Socket host = net::Accept(listener, 2000);
  net::SetReceiveTimeout(viewer, 5000);
  net::SetReceiveTimeout(host, 5000);
  auto host_side = std::async(std::launch::async, [&] {
    Bytes magic(4);  // the listener reads it before handing the socket on
    for (size_t got = 0; got < magic.size();)
    {
      int64_t n = net::Receive(host, magic.data() + got, magic.size() - got);
      if (n <= 0)
      {
        return std::optional<pairing::Agreement>();
      }
      got += static_cast<size_t>(n);
    }
    EXPECT_EQ(std::string(magic.begin(), magic.end()), pairing::kMagic);
    pairing::Host side(host, {Filled(16, 2), "Studio"});
    auto agreement = side.Start();
    bool yes = side.ViewerAnswer();
    side.Finish(yes ? std::optional(secret) : std::nullopt);
    return agreement;
  });
  pairing::Viewer side(viewer, {Filled(16, 1), "Laptop"});
  Paired out;
  out.viewer = side.Start();
  out.secret = side.Finish(viewer_yes);
  out.host = host_side.get();
  return out;
}

}  // namespace

TEST(ViewerPairingTest, BothSeeTheSameCodeAndTheSecretArrives)
{
  Bytes secret = Filled(32, 0x42);
  Paired p = PairOverLoopback(true, secret);
  ASSERT_TRUE(p.viewer && p.host);
  EXPECT_EQ(p.viewer->code.size(), 6U);
  EXPECT_EQ(p.viewer->code, p.host->code);
  EXPECT_EQ(p.viewer->key, p.host->key);
  EXPECT_EQ(p.viewer->peer.name, "Studio");
  EXPECT_EQ(p.viewer->peer.id, Filled(16, 2));
  EXPECT_EQ(p.host->peer.name, "Laptop");
  EXPECT_EQ(p.secret, secret);
}

TEST(ViewerPairingTest, NoSecretWhenTheViewerSaysNo)
{
  Paired p = PairOverLoopback(false, Filled(32, 0x42));
  ASSERT_TRUE(p.viewer && p.host);
  EXPECT_FALSE(p.secret);
}

namespace
{

/// What each side heard, from the links' own threads.
struct Events
{
  std::mutex m;
  std::condition_variable changed;
  std::optional<Hello> hello;
  std::vector<uint32_t> acks;
  std::vector<Msg> viewer_got;  // message types the viewer received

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

struct Pair
{
  std::shared_ptr<TcpLink> host;
  std::shared_ptr<ViewerLink> viewer;
};

Bytes ViewerId()
{
  return Filled(16, 0x11);
}
Bytes HostId()
{
  return Filled(16, 0x22);
}

/// A host that knows `host_knows` and a viewer that knows `viewer_knows`.
Pair Connect(Events& heard, const std::optional<Bytes>& host_knows,
             const std::optional<Bytes>& viewer_knows)
{
  net::Socket listener = net::ListenTcp(0, true);
  net::Socket viewer = net::ConnectLoopback(net::LocalPort(listener));
  net::Socket host = net::Accept(listener, 2000);
  auto host_lookup = [host_knows](const std::string& id) {
    return id == ToHex(ViewerId()) ? host_knows : std::nullopt;
  };
  Pair p;
  p.host = std::make_shared<TcpLink>(std::move(host), host_lookup, "test",
                                     HostId(), TestUdp());
  p.host->on_hello = [&heard](const Hello& h) {
    heard.Apply([&] { heard.hello = h; });
  };
  p.host->on_ack = [&heard](uint32_t id) {
    heard.Apply([&] { heard.acks.push_back(id); });
  };
  p.host->Start();
  p.viewer = std::make_shared<ViewerLink>(
      std::move(viewer), ViewerId(), [viewer_knows](const std::string& id) {
        return id == ToHex(HostId()) ? viewer_knows : std::nullopt;
      });
  p.viewer->on_message = [&heard](const Message& m) {
    heard.Apply([&] { heard.viewer_got.push_back(m.type); });
  };
  return p;
}

}  // namespace

TEST(ViewerLinkTest, SaysHelloAndStreams)
{
  Events heard;
  Bytes secret = Filled(32, 5);
  Pair p = Connect(heard, secret, secret);
  auto host_id = p.viewer->Handshake();
  ASSERT_TRUE(host_id);
  EXPECT_EQ(*host_id, ToHex(HostId()));
  p.viewer->Start();
  Hello h;
  h.w = 2560;
  h.h = 1440;
  h.dpi = 109;
  h.caps = 4 | 8 | 16;
  h.refresh = 144;
  h.id = ToHex(ViewerId());
  h.name = "Laptop";
  p.viewer->Send(Msg::kHello, h.Encode());
  ASSERT_TRUE(heard.Wait([&] { return heard.hello.has_value(); }));
  EXPECT_EQ(heard.hello->w, 2560);
  EXPECT_EQ(heard.hello->refresh, 144);
  EXPECT_EQ(heard.hello->id, ToHex(ViewerId()));
  EXPECT_EQ(heard.hello->name, "Laptop");
  Bytes size;
  for (uint32_t v : {2560U, 1440U, 1U})
  {
    PutU32(size, v);
  }
  p.host->Send(Msg::kSize, size);
  ASSERT_TRUE(heard.Wait([&] {
    return std::ranges::find(heard.viewer_got, Msg::kSize) !=
           heard.viewer_got.end();
  }));
  Bytes ack;
  PutU32(ack, 7);
  p.viewer->Send(Msg::kAck, ack);
  ASSERT_TRUE(heard.Wait([&] { return !heard.acks.empty(); }));
  EXPECT_EQ(heard.acks[0], 7U);
  p.viewer->Close("test over");
  p.host->Close("test over");
}

TEST(ViewerLinkTest, AHostThatDoesNotKnowTheViewerSaysNothing)
{
  Events heard;
  Pair p = Connect(heard, std::nullopt, Filled(32, 5));
  EXPECT_FALSE(p.viewer->Handshake());
  p.host->Close("test over");
}

TEST(ViewerLinkTest, AHostTheViewerIsNotPairedWithIsLeft)
{
  Events heard;
  Pair p = Connect(heard, Filled(32, 5), std::nullopt);
  EXPECT_FALSE(p.viewer->Handshake());
  p.host->Close("test over");
}

TEST(ViewerLinkTest, AWrongSecretGetsNowhere)
{
  Events heard;
  Pair p = Connect(heard, Filled(32, 5), Filled(32, 6));
  std::promise<std::string> closed;
  p.viewer->on_closed = [&closed](const std::string& why) {
    closed.set_value(why);
  };
  ASSERT_TRUE(p.viewer->Handshake());  // the ID matched; the keys don't
  p.viewer->Start();
  // The host can't open what the viewer sends, and hangs up.
  Hello h;
  h.id = ToHex(ViewerId());
  p.viewer->Send(Msg::kHello, h.Encode());
  auto why = closed.get_future();
  ASSERT_EQ(why.wait_for(6s), std::future_status::ready);
  EXPECT_FALSE(heard.hello.has_value());
  p.host->Close("test over");
}

}  // namespace spanly
