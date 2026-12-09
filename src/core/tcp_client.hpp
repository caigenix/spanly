// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_TCP_CLIENT_HPP_
#define SRC_CORE_TCP_CLIENT_HPP_
// The viewer's side of the Wi-Fi link (PROTOCOL.md, "Wi-Fi" and "Connecting
// by address"), for a computer showing another computer's screen. It says who
// it is ("SPW3", its ID and a nonce), learns from the answer which of its
// paired hosts is there (the host's ID and nonce), and speaks encrypted records
// from then on. A reader thread turns them into messages; a writer thread sends
// queued ones, and a heartbeat every 0.5 s. 4 s without a word from the host
// means it is gone.

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

#include "core/crypto.hpp"
#include "core/flow.hpp"
#include "core/net.hpp"
#include "core/records.hpp"

namespace spanly {

/// Where to connect: a host name or address, and a port.
struct HostAddress {
  std::string host;
  uint16_t port = 0;
};

/// "host", "host:port", "[v6 address]:port" or a bare IPv6 address (no port);
/// `default_port` where none is given. None for an empty or malformed text.
std::optional<HostAddress> ParseAddress(std::string_view text,
                                        uint16_t default_port);

/// A TCP connection to `host` (a name or a numeric address) within
/// `timeout_ms`, trying each address the name resolves to. Invalid on failure.
net::Socket ConnectTcp(const std::string& host, uint16_t port, int timeout_ms);

/// Collects bytes from a host and yields complete messages, skipping anything
/// that doesn't start a plausible one: Reader, with the checks for what a host
/// sends.
class ViewerReader {
 public:
  void Push(ByteView data);
  std::optional<Message> Next();
  size_t skipped = 0;  // bytes skipped to get back in sync

 private:
  Bytes buf_;
  size_t start_ = 0;
};

class ViewerLink : public std::enable_shared_from_this<ViewerLink> {
 public:
  /// The secret this computer was given by the paired host with this ID (hex),
  /// or none: not paired with it. Called on the handshake's thread.
  using SecretLookup =
      std::function<std::optional<Bytes>(const std::string& host_id)>;

  /// `own_id`: this computer's 16-byte ID, as the host paired it.
  ViewerLink(net::Socket socket, Bytes own_id, SecretLookup secret);
  ~ViewerLink();
  ViewerLink(const ViewerLink&) = delete;
  ViewerLink& operator=(const ViewerLink&) = delete;

  /// Blocking, before Start(): the host's ID (hex) once it has answered and
  /// this computer is paired with it; none if it hung up (it doesn't know this
  /// computer) or answered as a host this computer isn't paired with.
  std::optional<std::string> Handshake();
  /// Start the reader and writer threads (after the callbacks are set).
  void Start();
  /// Queue a message for the host (dropped once closed).
  void Send(Msg type, ByteView payload = {});
  void Close(const std::string& reason);
  bool Closed() const;

  /// Each message from the host, on the reader thread.
  std::function<void(const Message&)> on_message;
  /// Once, when the connection ends (any thread).
  std::function<void(const std::string& reason)> on_closed;

 private:
  void ReadLoop();
  void WriteLoop();

  net::Socket socket_;
  const Bytes own_id_;
  const SecretLookup secret_;
  std::optional<crypto::Key> receive_key_;  // reader thread
  uint64_t receive_counter_ = 0;

  mutable std::mutex m_;
  std::condition_variable wake_;
  std::deque<Bytes> queue_;
  std::optional<RecordSealer> sealer_;
  bool started_ = false;
  bool closed_ = false;
  std::atomic<Clock::rep> last_receive_{0};
};

}  // namespace spanly

#endif  // SRC_CORE_TCP_CLIENT_HPP_
