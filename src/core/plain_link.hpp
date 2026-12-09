// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_PLAIN_LINK_HPP_
#define SRC_CORE_PLAIN_LINK_HPP_
// A cable link to an iPad or iPhone: a TCP connection to the Spanly app on it,
// carried over USB by Apple's usbmuxd (usbmux.hpp). Like the Android USB
// accessory, the messages go as they are (the cable is the trust), with
// HELLO_REQUEST every 0.5 s until the app says HELLO, and heartbeats after
// that; 4 s of silence means the app is gone. A reader thread turns bytes into
// messages and a writer thread sends queued ones, so callers never block.

#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>

#include "core/flow.hpp"
#include "core/link.hpp"
#include "core/net.hpp"

namespace spanly {

class PlainLink : public Link {
 public:
  /// `serial`: the device's USB serial (its UDID).
  PlainLink(net::Socket socket, std::string serial);
  ~PlainLink() override;

  /// Start the reader and writer threads (after the callbacks are set).
  void Start();
  void Close(const std::string& reason);

  Kind kind() const override { return Kind::kUsb; }
  bool Connected() const override;
  size_t Backlog() const override;
  const std::string& Serial() const { return serial_; }
  /// The app said HELLO on it (its user agreed to connect).
  bool SaidHello() const {
    std::scoped_lock l(m_);
    return hello_seen_;
  }

  /// Called once when the connection ends, whether or not the app said HELLO.
  std::function<void()> on_closed;

 protected:
  void Transmit(Msg type, ByteView payload) override;
  void HandleMessage(const Message& m) override;

 private:
  void ReadLoop();
  void WriteLoop();

  net::Socket socket_;
  const std::string serial_;
  mutable std::mutex m_;
  std::condition_variable wake_;
  std::deque<Bytes> queue_;
  size_t pending_ = 0;
  bool hello_seen_ = false;
  bool closed_ = false;
  std::atomic<Clock::rep> last_receive_{
      Clock::now().time_since_epoch().count()};
};

}  // namespace spanly

#endif  // SRC_CORE_PLAIN_LINK_HPP_
