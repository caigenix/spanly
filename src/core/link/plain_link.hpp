// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_PLAIN_LINK_HPP_
#define CORE_LINK_PLAIN_LINK_HPP_
// A cable link to an iPad or iPhone: a TCP connection to the Spanly app on it,
// carried over USB by Apple's usbmuxd (usbmux.hpp). Like the Android USB
// accessory, the messages go as they are (the cable is the trust), with
// HELLO_REQUEST every 0.5 s until the app says HELLO, and heartbeats after
// that; 4 s of silence means the app is gone. A reader thread turns bytes into
// messages and a writer thread sends queued ones, so callers never block.

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include "core/link/link.hpp"
#include "core/link/net.hpp"
#include "core/link/send_queue.hpp"
#include "core/protocol/flow.hpp"

namespace spanly
{

class PlainLink : public Link
{
 public:
  /// `serial`: the device's USB serial (its UDID).
  PlainLink(net::Socket socket, std::string serial);
  ~PlainLink() override;

  /// Start the reader and writer threads (after the callbacks are set).
  void Start();
  void Close(const std::string& reason);

  Kind kind() const override { return Kind::kUsb; }
  bool Connected() const override;
  const std::string& Serial() const { return serial_; }
  /// The app said HELLO on it (its user agreed to connect).
  bool SaidHello() const
  {
    std::scoped_lock l(m_);
    return hello_seen_;
  }

  /// Called once when the connection ends, whether or not the app said HELLO.
  std::function<void()> on_closed;

 protected:
  SendCost Transmit(Msg type, ByteView head, ByteView body) override;
  void HandleMessage(const Message& m) override;

 private:
  void ReadLoop();
  void WriteLoop();

  net::Socket socket_;
  const std::string serial_;
  SendQueue queue_;
  mutable std::mutex m_;
  bool hello_seen_ = false;
  bool closed_ = false;
  std::atomic<Clock::rep> last_receive_{
      Clock::now().time_since_epoch().count()};
};

}  // namespace spanly

#endif  // CORE_LINK_PLAIN_LINK_HPP_
