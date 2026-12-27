// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Video and sound over UDP on a Wi-Fi link, with the test playing the device
// over loopback: held at the start while the device registers, a ping for each
// registration, UDP once the device hears them, TCP after UDP_LOST or when UDP
// never gets through, and a keyframe after each switch. And the device's input
// over both paths: each delivered once, in order, whichever brings it first.
#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/big_endian.hpp"
#include "core/link/tcp_client.hpp"
#include "core/link/tcp_link.hpp"
#include "core/security/records.hpp"
#include "tests/bytes.hpp"
#include "tests/udp_endpoint.hpp"

namespace spanly
{
using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""s;

namespace
{

Bytes Secret()
{
  Bytes key(32, 7);  // not {32, 7}: that would be two bytes
  return key;
}
Bytes DeviceIdBytes()
{
  Bytes id(16, 0x5A);
  return id;
}

/// The device the test plays: its TCP connection, keys and UDP socket.
class Device
{
 public:
  Device()
  {
    net::Socket listener = net::ListenTcp(0, true);
    tcp_ = net::ConnectLoopback(net::LocalPort(listener));
    net::Socket host = net::Accept(listener, 2000);
    auto lookup = [](const std::string& id) -> std::optional<Bytes> {
      if (id == ToHex(DeviceIdBytes()))
      {
        return Secret();
      }
      return std::nullopt;
    };
    Bytes host_id(16, 0xC0);
    link_ = std::make_shared<TcpLink>(std::move(host), lookup, "test", host_id,
                                      TestUdp());
    // Slow, as on a busy computer: a link that says UDP_READY before it has
    // asked fails every time, not once in a while.
    link_->on_keyframe_request = [this] {
      std::this_thread::sleep_for(30ms);
      ++keyframe_requests;
    };
    link_->on_touch = [this](TouchAction /*action*/, float x, float /*y*/) {
      std::scoped_lock l(touches_m_);
      touches_.push_back(static_cast<int>(x));
    };
    link_->Start();
    net::SetReceiveTimeout(tcp_, 5000);
  }
  ~Device()
  {
    link_->Close("test over");
    tcp_.Close();
  }
  Device(const Device&) = delete;
  Device& operator=(const Device&) = delete;

  /// The handshake, then HELLO saying it takes video over UDP.
  bool Join()
  {
    auto nonce = crypto::Random<crypto::kNonceSize>();
    Bytes first(crypto::kMagic.begin(), crypto::kMagic.end());
    Bytes id = DeviceIdBytes();
    first.insert(first.end(), id.begin(), id.end());
    first.insert(first.end(), nonce.begin(), nonce.end());
    if (!net::SendAll(tcp_, first))
    {
      return false;
    }
    Bytes reply(crypto::kIdSize + crypto::kNonceSize);
    for (size_t got = 0; got < reply.size();)
    {
      int64_t n = net::Receive(tcp_, reply.data() + got, reply.size() - got);
      if (n <= 0)
      {
        return false;
      }
      got += static_cast<size_t>(n);
    }
    auto server_nonce =
        ByteView(reply).subspan(crypto::kIdSize).first<crypto::kNonceSize>();
    crypto::Keys keys = crypto::ClientKeys(Secret(), nonce, server_nonce);
    sealer_.emplace(keys.send);
    receive_key_ = keys.receive;
    udp_key_ = crypto::UdpKey(Secret(), nonce, server_nonce);
    input_key_ = crypto::UdpInputKey(Secret(), nonce, server_nonce);
    Hello h;
    h.w = 1920;
    h.h = 1080;
    h.dpi = 320;
    h.caps = 2;  // video over UDP
    return Send(Msg::kHello, h.Encode());
  }

  bool Send(Msg type, ByteView payload = {})
  {
    return net::SendAll(tcp_, sealer_->Seal(Encode(type, payload)));
  }

  /// The next message of `type` over TCP (skipping the rest), within 5 s.
  std::optional<KeptMessage> Next(Msg type)
  {
    for (auto end = Clock::now() + 5s; Clock::now() < end;)
    {
      while (auto m = reader_.Next())
      {
        if (m->type == type)
        {
          return Keep(*m);
        }
      }
      std::array<uint8_t, 4096> buf{};
      int64_t n = net::Receive(tcp_, buf.data(), buf.size());
      if (n <= 0)
      {
        return std::nullopt;
      }
      raw_.insert(raw_.end(), buf.data(), buf.data() + n);
      size_t off = 0;
      while (raw_.size() - off >= 4 &&
             raw_.size() - off - 4 >= U32At(raw_, off))
      {
        size_t len = U32At(raw_, off);
        auto plain = crypto::Open(ByteView(raw_.data() + off + 4, len),
                                  receive_key_, counter_++);
        if (!plain)
        {
          return std::nullopt;
        }
        reader_.Push(*plain);
        off += 4 + len;
      }
      raw_.erase(raw_.begin(), raw_.begin() + static_cast<ptrdiff_t>(off));
    }
    return std::nullopt;
  }

  /// Registers over UDP (+ "I hear you"), as the app does.
  void Register(const Bytes& token, bool heard) const
  {
    Bytes r{'S', 'P', 'U', '1'};
    r.insert(r.end(), token.begin(), token.end());
    if (heard)
    {
      r.push_back(1);
    }
    net::SendTo(udp_, net::LoopbackAddress(kUdpVideoPort), r);
  }

  /// The next datagram from the host, opened: its plaintext (empty for a
  /// ping), or none within 2 s.
  std::optional<Bytes> NextDatagram() const
  {
    std::array<uint8_t, 2048> buf{};
    net::Address from;
    int64_t n = net::ReceiveFrom(udp_, buf.data(), buf.size(), from, 2000);
    if (n < 8 + static_cast<int64_t>(crypto::kTagSize))
    {
      return std::nullopt;
    }
    auto seq = LoadBig<uint64_t>(buf.data());
    return crypto::Open(ByteView(buf.data() + 8, static_cast<size_t>(n) - 8),
                        udp_key_, seq);
  }

  /// Input number `first` and the ones after it, in one datagram.
  void SendInput(uint32_t first, const std::vector<Bytes>& touches)
  {
    Bytes plain;
    PutU32(plain, first);
    plain.push_back(static_cast<uint8_t>(touches.size()));
    for (const Bytes& t : touches)
    {
      plain.push_back(static_cast<uint8_t>(Msg::kTouch));
      plain.push_back(0);
      plain.push_back(static_cast<uint8_t>(t.size()));
      plain.insert(plain.end(), t.begin(), t.end());
    }
    uint64_t seq = input_seq_++;
    Bytes d(8);
    for (unsigned b = 0; b < 8; ++b)
    {
      d[b] = static_cast<uint8_t>(seq >> (56U - 8U * b));
    }
    Bytes sealed = crypto::Seal(plain, input_key_, seq);
    d.insert(d.end(), sealed.begin(), sealed.end());
    net::SendTo(udp_, net::LoopbackAddress(kUdpVideoPort), d);
  }

  /// The x of every touch delivered so far, once `n` have come (or 5 s).
  std::vector<int> Touches(size_t n)
  {
    for (auto end = Clock::now() + 5s; Clock::now() < end;)
    {
      {
        std::scoped_lock l(touches_m_);
        if (touches_.size() >= n)
        {
          break;
        }
      }
      std::this_thread::sleep_for(5ms);
    }
    std::this_thread::sleep_for(50ms);  // and nothing more after them
    std::scoped_lock l(touches_m_);
    return touches_;
  }

  TcpLink& link() { return *link_; }
  std::atomic<int> keyframe_requests{0};

 private:
  std::shared_ptr<TcpLink> link_;
  net::Socket tcp_;
  net::Socket udp_ = net::BindUdp(0);
  std::optional<RecordSealer> sealer_;
  crypto::Key receive_key_{};
  crypto::Key udp_key_{};
  crypto::Key input_key_{};
  uint64_t counter_ = 0;
  uint64_t input_seq_ = 1;
  std::mutex touches_m_;
  std::vector<int> touches_;
  Bytes raw_;
  ViewerReader reader_;
};

/// A frame's head: flags (bit 0 keyframe) and its ID.
Bytes FrameHead(bool key, uint32_t id)
{
  Bytes head{static_cast<uint8_t>(key ? 1 : 0)};
  PutU32(head, id);
  return head;
}

/// A touch at (x, 0).
Bytes Touch(float x)
{
  Bytes t{1};
  uint32_t bits = 0;
  std::memcpy(&bits, &x, sizeof bits);
  PutU32(t, bits);
  PutU32(t, 0);
  return t;
}

}  // namespace

TEST(UdpLinkTest, StartsOnUdpAndFallsBackToTcpWhenItGoesQuiet)
{
  if (!TestUdp().Available())
  {
    GTEST_SKIP() << "UDP port taken";
  }
  Device t;
  ASSERT_TRUE(t.Join());
  auto offer = t.Next(Msg::kUdpOffer);
  ASSERT_TRUE(offer.has_value());
  Bytes token(offer->payload.begin(), offer->payload.begin() + kUdpTokenSize);

  // Held while the device registers: nothing goes out, and it waits for a key.
  t.link().Send(Msg::kFrame, FrameHead(true, 1), Bytes(100, 1));

  // A ping for each registration; UDP once the device says it hears them.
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

  // UDP went quiet for the device: back to TCP, from a keyframe.
  ASSERT_TRUE(t.Send(Msg::kUdpLost));
  for (auto end = Clock::now() + 5s;
       t.keyframe_requests.load() < 3 && Clock::now() < end;)
  {
    std::this_thread::sleep_for(10ms);
  }
  EXPECT_EQ(t.keyframe_requests.load(), 3);
  t.link().Send(Msg::kFrame, FrameHead(true, 4), Bytes(100, 4));
  auto frame = t.Next(Msg::kFrame);
  ASSERT_TRUE(frame.has_value());
  EXPECT_EQ(U32At(frame->payload, 1), 4U);
}

TEST(UdpLinkTest, UsesTcpWhenUdpNeverGetsThrough)
{
  if (!TestUdp().Available())
  {
    GTEST_SKIP() << "UDP port taken";
  }
  Device t;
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

TEST(UdpLinkTest, TakesEachInputOnceFromWhicheverPathBringsItFirst)
{
  if (!TestUdp().Available())
  {
    GTEST_SKIP() << "UDP port taken";
  }
  Device t;
  ASSERT_TRUE(t.Join());
  auto offer = t.Next(Msg::kUdpOffer);
  ASSERT_TRUE(offer.has_value());
  Bytes token(offer->payload.begin(), offer->payload.begin() + kUdpTokenSize);
  t.Register(token, true);
  ASSERT_TRUE(t.Next(Msg::kUdpReady).has_value());

  t.SendInput(0, {Touch(0)});
  EXPECT_EQ(t.Touches(1), (std::vector<int>{0}));  // UDP alone brings it
  ASSERT_TRUE(t.Send(Msg::kTouch, Touch(0)));      // its copy over TCP
  t.SendInput(2, {Touch(2)});  // input 1 lost over UDP: this one waits
  ASSERT_TRUE(t.Send(Msg::kTouch, Touch(1)));  // TCP brings 1, then 2 goes
  ASSERT_TRUE(t.Send(Msg::kTouch, Touch(2)));
  t.SendInput(2, {Touch(2), Touch(3)});  // 2 again, with the one after it
  EXPECT_EQ(t.Touches(4), (std::vector<int>{0, 1, 2, 3}));
}

}  // namespace spanly
