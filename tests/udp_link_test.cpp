// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Video and sound over UDP on a Wi-Fi link, with the test playing the tablet
// over loopback: held at the start while the tablet registers, a ping for each
// registration, UDP once the tablet hears them, TCP after UDP_LOST or when UDP
// never gets through, and a keyframe after each switch.
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "core/records.hpp"
#include "core/tcp_client.hpp"
#include "core/tcp_link.hpp"

namespace spanly {
using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""s;

namespace {

Bytes Secret() {
  Bytes key(32, 7);  // not {32, 7}: that would be two bytes
  return key;
}
Bytes TabletId() {
  Bytes id(16, 0x5A);
  return id;
}

/// The tablet the test plays: its TCP connection, keys and UDP socket.
class Tablet {
 public:
  Tablet() {
    net::Socket listener = net::ListenTcp(0, true);
    tcp_ = net::ConnectLoopback(net::LocalPort(listener));
    net::Socket host = net::Accept(listener, 2000);
    auto lookup = [](const std::string& id) -> std::optional<Bytes> {
      if (id == ToHex(TabletId())) return Secret();
      return std::nullopt;
    };
    Bytes host_id(16, 0xC0);
    link_ = std::make_shared<TcpLink>(std::move(host), lookup, "test", host_id);
    link_->on_keyframe_request = [this] { ++keyframe_requests; };
    link_->Start();
    net::SetReceiveTimeout(tcp_, 5000);
  }
  ~Tablet() {
    link_->Close("test over");
    tcp_.Close();
  }
  Tablet(const Tablet&) = delete;
  Tablet& operator=(const Tablet&) = delete;

  /// The handshake, then HELLO saying it takes video over UDP.
  bool Join() {
    Bytes nonce = crypto::Random(crypto::kNonceSize);
    Bytes first(crypto::kMagic.begin(), crypto::kMagic.end());
    Bytes id = TabletId();
    first.insert(first.end(), id.begin(), id.end());
    first.insert(first.end(), nonce.begin(), nonce.end());
    if (!net::SendAll(tcp_, first)) return false;
    Bytes reply(crypto::kIdSize + crypto::kNonceSize);
    for (size_t got = 0; got < reply.size();) {
      int64_t n = net::Receive(tcp_, reply.data() + got, reply.size() - got);
      if (n <= 0) return false;
      got += static_cast<size_t>(n);
    }
    ByteView server_nonce = ByteView(reply).subspan(crypto::kIdSize);
    crypto::Keys keys = crypto::ClientKeys(Secret(), nonce, server_nonce);
    sealer_.emplace(keys.send);
    receive_key_ = keys.receive;
    udp_key_ = crypto::UdpKey(Secret(), nonce, server_nonce);
    Hello h;
    h.w = 1920;
    h.h = 1080;
    h.dpi = 320;
    h.caps = 2;  // video over UDP
    return Send(Msg::kHello, h.Encode());
  }

  bool Send(Msg type, ByteView payload = {}) {
    return net::SendAll(tcp_, sealer_->Seal(Encode(type, payload)));
  }

  /// The next message of `type` over TCP (skipping the rest), within 5 s.
  std::optional<Message> Next(Msg type) {
    for (auto end = Clock::now() + 5s; Clock::now() < end;) {
      while (auto m = reader_.Next()) {
        if (m->type == static_cast<uint8_t>(type)) return m;
      }
      uint8_t buf[4096];
      int64_t n = net::Receive(tcp_, buf, sizeof buf);
      if (n <= 0) return std::nullopt;
      raw_.insert(raw_.end(), buf, buf + n);
      size_t off = 0;
      while (raw_.size() - off >= 4 &&
             raw_.size() - off - 4 >= U32At(raw_, off)) {
        size_t len = U32At(raw_, off);
        auto plain = crypto::Open(ByteView(raw_.data() + off + 4, len),
                                  receive_key_, counter_++);
        if (!plain) return std::nullopt;
        reader_.Push(*plain);
        off += 4 + len;
      }
      raw_.erase(raw_.begin(), raw_.begin() + static_cast<ptrdiff_t>(off));
    }
    return std::nullopt;
  }

  /// Registers over UDP (+ "I hear you"), as the app does.
  void Register(const Bytes& token, bool heard) const {
    Bytes r{'S', 'P', 'U', '1'};
    r.insert(r.end(), token.begin(), token.end());
    if (heard) r.push_back(1);
    net::SendTo(udp_, net::LoopbackAddress(kUdpVideoPort), r);
  }

  /// The next datagram from the host, opened: its plaintext (empty for a
  /// ping), or none within 2 s.
  std::optional<Bytes> NextDatagram() const {
    uint8_t buf[2048];
    net::Address from;
    int64_t n = net::ReceiveFrom(udp_, buf, sizeof buf, from, 2000);
    if (n < 8 + static_cast<int64_t>(crypto::kTagSize)) return std::nullopt;
    uint64_t seq = 0;
    for (int i = 0; i < 8; ++i) seq = (seq << 8U) | buf[i];
    return crypto::Open(ByteView(buf + 8, static_cast<size_t>(n) - 8), udp_key_,
                        seq);
  }

  TcpLink& link() { return *link_; }
  std::atomic<int> keyframe_requests{0};

 private:
  std::shared_ptr<TcpLink> link_;
  net::Socket tcp_;
  net::Socket udp_ = net::BindUdp(0);
  std::optional<RecordSealer> sealer_;
  crypto::Key receive_key_{}, udp_key_{};
  uint64_t counter_ = 0;
  Bytes raw_;
  ViewerReader reader_;
};

/// A frame's head: flags (bit 0 keyframe) and its ID.
Bytes FrameHead(bool key, uint32_t id) {
  Bytes head{static_cast<uint8_t>(key ? 1 : 0)};
  PutU32(head, id);
  return head;
}

}  // namespace

TEST(UdpLinkTest, StartsOnUdpAndFallsBackToTcpWhenItGoesQuiet) {
  if (!UdpEndpoint::Shared().Available()) GTEST_SKIP() << "UDP port taken";
  Tablet t;
  ASSERT_TRUE(t.Join());
  auto offer = t.Next(Msg::kUdpOffer);
  ASSERT_TRUE(offer.has_value());
  Bytes token(offer->payload.begin(), offer->payload.begin() + kUdpTokenSize);

  // Held while the tablet registers: nothing goes out, and it waits for a key.
  t.link().Send(Msg::kFrame, FrameHead(true, 1), Bytes(100, 1));

  // A ping for each registration; UDP once the tablet says it hears them.
  t.Register(token, false);
  auto ping = t.NextDatagram();
  ASSERT_TRUE(ping.has_value());
  EXPECT_TRUE(ping->empty());
  t.Register(token, true);
  ASSERT_TRUE(t.NextDatagram().has_value());  // its ping
  ASSERT_TRUE(t.Next(Msg::kUdpReady).has_value());
  EXPECT_EQ(t.keyframe_requests.load(), 1);  // the held keyframe was dropped

  t.link().Send(Msg::kFrame, FrameHead(false, 2), Bytes(100, 2));  // no key
  t.link().Send(Msg::kFrame, FrameHead(true, 3), Bytes(100, 3));
  auto shard = t.NextDatagram();
  ASSERT_TRUE(shard.has_value());
  ASSERT_GT(shard->size(), UdpPacketizer::kHeader);
  EXPECT_EQ((*shard)[0], static_cast<uint8_t>(Msg::kFrame));
  EXPECT_EQ(U32At(*shard, 1), 3U);  // the keyframe, not the frame before it
  EXPECT_EQ(t.keyframe_requests.load(), 2);  // asked again for frame 2

  // UDP went quiet for the tablet: back to TCP, from a keyframe.
  ASSERT_TRUE(t.Send(Msg::kUdpLost));
  for (auto end = Clock::now() + 5s;
       t.keyframe_requests.load() < 3 && Clock::now() < end;) {
    std::this_thread::sleep_for(10ms);
  }
  EXPECT_EQ(t.keyframe_requests.load(), 3);
  t.link().Send(Msg::kFrame, FrameHead(true, 4), Bytes(100, 4));
  auto frame = t.Next(Msg::kFrame);
  ASSERT_TRUE(frame.has_value());
  EXPECT_EQ(U32At(frame->payload, 1), 4U);
}

TEST(UdpLinkTest, UsesTcpWhenUdpNeverGetsThrough) {
  if (!UdpEndpoint::Shared().Available()) GTEST_SKIP() << "UDP port taken";
  Tablet t;
  ASSERT_TRUE(t.Join());
  ASSERT_TRUE(t.Next(Msg::kUdpOffer).has_value());
  t.link().Send(Msg::kFrame, FrameHead(true, 1), Bytes(100, 1));  // held
  std::this_thread::sleep_for(600ms);
  // The wait is over: a keyframe is asked for, and goes over TCP.
  t.link().Send(Msg::kFrame, FrameHead(false, 2), Bytes(100, 2));
  EXPECT_EQ(t.keyframe_requests.load(), 2);  // at the switch, and for frame 2
  t.link().Send(Msg::kFrame, FrameHead(true, 3), Bytes(100, 3));
  auto frame = t.Next(Msg::kFrame);
  ASSERT_TRUE(frame.has_value());
  EXPECT_EQ(U32At(frame->payload, 1), 3U);
}

}  // namespace spanly
