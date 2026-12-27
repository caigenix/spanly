// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// usbmuxd's messages (core/link/usbmux.hpp): the header and the plists, as
// Apple's daemon writes and reads them. And devices coming and going, with the
// test playing usbmuxd and the app over loopback.
#include "core/link/usbmux.hpp"

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "core/link/net.hpp"
#include "core/link/plain_link.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly
{
using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""s;

namespace
{

/// usbmuxd, and the Spanly app on every device plugged into it: each
/// connection says Listen (it gets the events) or Connect (it is then the
/// app's own).
class FakeUsbmuxd
{
 public:
  FakeUsbmuxd() : listener_(net::ListenTcp(0, true))
  {
    server_ = std::thread([this] {
      while (running_)
      {
        net::Socket s = net::Accept(listener_, 100);
        if (s.Valid())
        {
          Serve(std::move(s));
        }
      }
    });
  }
  ~FakeUsbmuxd()
  {
    running_ = false;
    server_.join();
  }
  FakeUsbmuxd(const FakeUsbmuxd&) = delete;
  FakeUsbmuxd& operator=(const FakeUsbmuxd&) = delete;

  net::Socket Open() const
  {
    return net::ConnectLoopback(net::LocalPort(listener_));
  }

  /// Tells the listener, once there is one, that a device came or went.
  bool Tell(const std::string& type, int64_t id, const std::string& serial)
  {
    std::unique_lock l(m_);
    if (!changed_.wait_for(l, 5s, [this] { return events_.Valid(); }))
    {
      return false;
    }
    std::string event = usbmux::Plist(
        {{"MessageType", type}, {"SerialNumber", serial}}, {{"DeviceID", id}});
    return net::SendAll(events_, usbmux::Packet(event, 0));
  }

  /// The app's end of the next connection made to it; invalid if none comes.
  net::Socket App()
  {
    std::unique_lock l(m_);
    if (!changed_.wait_for(l, 10s, [this] { return !apps_.empty(); }))
    {
      return {};
    }
    net::Socket s = std::move(apps_.front());
    apps_.pop_front();
    return s;
  }

 private:
  void Serve(net::Socket s)
  {
    net::SetReceiveTimeout(s, 5000);
    std::string request;
    std::array<uint8_t, 1024> buf{};
    while (!request.contains("</plist>"))
    {
      int64_t n = net::Receive(s, buf.data(), buf.size());
      if (n <= 0)
      {
        return;
      }
      request.append(buf.data(), buf.data() + n);
    }
    if (!net::SendAll(s, usbmux::Packet(usbmux::Plist({}, {{"Number", 0}}), 1)))
    {
      return;
    }
    std::scoped_lock l(m_);
    if (usbmux::String(request, "MessageType") == "Listen")
    {
      events_ = std::move(s);
    }
    else
    {
      apps_.push_back(std::move(s));
    }
    changed_.notify_all();
  }

  const net::Socket listener_;
  std::atomic<bool> running_{true};
  std::thread server_;
  std::mutex m_;
  std::condition_variable changed_;
  net::Socket events_;
  std::deque<net::Socket> apps_;
};

/// The computer let go of the app's connection, within a few seconds.
bool Ended(const net::Socket& app)
{
  net::SetReceiveTimeout(app, 5000);
  std::array<uint8_t, 1024> buf{};
  int64_t n = 1;
  for (auto end = Clock::now() + 5s; n > 0 && Clock::now() < end;)
  {
    n = net::Receive(app, buf.data(), buf.size());
  }
  return n == 0;
}

TEST(UsbMuxTest, PacketHeaderIsLittleEndian)
{
  Bytes p = usbmux::Packet("<x/>", 7);
  ASSERT_EQ(p.size(), 20U);
  EXPECT_EQ(p[0], 20);  // whole length, header included
  EXPECT_EQ(p[4], 1);   // version: plist
  EXPECT_EQ(p[8], 8);   // message: plist
  EXPECT_EQ(p[12], 7);  // tag
  EXPECT_EQ(p[16], '<');
}

TEST(UsbMuxTest, WritesAndReadsPlists)
{
  std::string plist = usbmux::Plist({{"MessageType", "Connect"}},
                                    {{"DeviceID", 42}, {"PortNumber", 12906}});
  EXPECT_NE(plist.find("<key>MessageType</key><string>Connect</string>"),
            std::string::npos);
  EXPECT_EQ(usbmux::String(plist, "MessageType"), "Connect");
  EXPECT_EQ(usbmux::Integer(plist, "PortNumber"), 12906);
  EXPECT_FALSE(usbmux::Integer(plist, "MessageType").has_value());
  EXPECT_FALSE(usbmux::String(plist, "Missing").has_value());
  EXPECT_EQ(usbmux::String(usbmux::Plist({{"Name", "a<b&c"}}, {}), "Name"),
            "a&lt;b&amp;c");  // kept escaped, as written
}

TEST(UsbMuxTest, ReadsAnAttachedEvent)
{
  // As usbmuxd sends it: the device's properties nested in a dictionary.
  std::string event =
      "<plist version=\"1.0\"><dict><key>DeviceID</key><integer>3</integer>"
      "<key>MessageType</key><string>Attached</string><key>Properties</key>"
      "<dict><key>ConnectionType</key><string>USB</string>"
      "<key>DeviceID</key><integer>3</integer><key>SerialNumber</key>"
      "<string>00008110-001A2B3C4D5E6F70</string></dict></dict></plist>";
  EXPECT_EQ(usbmux::String(event, "MessageType"), "Attached");
  EXPECT_EQ(usbmux::Integer(event, "DeviceID"), 3);
  EXPECT_EQ(usbmux::String(event, "ConnectionType"), "USB");
  EXPECT_EQ(usbmux::String(event, "SerialNumber"), "00008110-001A2B3C4D5E6F70");
}

// The event can come before the link notices that its connection ended: closing
// it then must not stop the watcher, which would miss every device after that.
TEST(UsbMuxTest, UnpluggedWhileConnectedThenPluggedInAgain)
{
  FakeUsbmuxd usbmuxd;
  std::atomic<int> hellos = 0;
  std::atomic<int> disconnects = 0;
  auto mux = std::make_unique<UsbMux>([&] { return usbmuxd.Open(); });
  mux->on_link = [&](const std::shared_ptr<PlainLink>& l) {
    l->on_hello = [&](const Hello& /*h*/) { ++hellos; };
    l->on_disconnect = [&] { ++disconnects; };
    l->Start();
  };
  mux->Start();
  Hello hello;
  hello.w = 2388;
  hello.h = 1668;
  hello.dpi = 264;
  // usbmuxd gives a device a new ID each time it is plugged in.
  for (int id = 1; id <= 2; ++id)
  {
    ASSERT_TRUE(usbmuxd.Tell("Attached", id, "ipad"));
    net::Socket app = usbmuxd.App();
    if (!app.Valid())
    {
      // Its watcher may be stuck, and waiting for that would never end.
      [[maybe_unused]] const UsbMux* stuck = mux.release();
      FAIL() << "not connected to again after being unplugged";
    }
    ASSERT_TRUE(net::SendAll(app, Encode(Msg::kHello, hello.Encode())));
    for (auto end = Clock::now() + 5s; hellos < id && Clock::now() < end;)
    {
      std::this_thread::sleep_for(5ms);
    }
    ASSERT_EQ(hellos.load(), id);
    EXPECT_EQ(disconnects.load(), id - 1);
    ASSERT_TRUE(usbmuxd.Tell("Detached", id, "ipad"));
    EXPECT_TRUE(Ended(app));
  }
  mux.reset();
  EXPECT_EQ(disconnects.load(), 2);
}

}  // namespace
}  // namespace spanly
