// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_TCP_LINK_HPP_
#define SRC_CORE_TCP_LINK_HPP_
// One tablet connection over Wi-Fi (TCP), encrypted with keys derived from that
// tablet's own pairing secret (see crypto.hpp): it says its ID first, and a
// tablet that isn't paired, or doesn't know the secret, gets nowhere. A reader
// thread turns bytes into messages; a writer thread sends queued ones, so
// callers never block on the network. Heartbeats both ways every 0.5 s: 4 s of
// silence from the tablet means it is gone.

#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <optional>
#include <string>

#include "core/crypto.hpp"
#include "core/flow.hpp"
#include "core/link.hpp"
#include "core/net.hpp"
#include "core/records.hpp"
#include "core/udp_video.hpp"

namespace spanly {

class TcpLink : public Link {
 public:
  /// A paired device's secret by its ID (hex), or none: not paired. Called on
  /// the link's reader thread.
  using SecretLookup =
      std::function<std::optional<Bytes>(const std::string& id)>;

  /// `preread`: the connection's first bytes, already read by the listener.
  /// `host_id`: this computer's 16-byte ID, told to the tablet in the
  /// handshake (it picks its pairing by it).
  TcpLink(net::Socket socket, SecretLookup secret, std::string peer,
          Bytes host_id, Bytes preread = {});
  ~TcpLink() override;

  /// The paired device it proved to be (hex ID), once the handshake is done.
  std::string DeviceId() const override;

  /// Start the reader and writer threads (after the callbacks are set).
  void Start();
  void Close(const std::string& reason);

  Kind kind() const override { return Kind::kWifi; }
  bool Connected() const override;
  size_t Backlog() const override;

  /// Called once when the connection ends, whether or not the tablet said
  /// HELLO.
  std::function<void()> on_closed;

 protected:
  void Transmit(Msg type, ByteView payload) override;
  void HandleMessage(const Message& m) override;

 private:
  void ReadLoop();
  void WriteLoop();
  bool Handshake(Bytes& raw);
  void Queue(Bytes message);
  void OfferUdp();
  bool SendUdp(Msg type, ByteView payload);

  net::Socket socket_;
  const SecretLookup secret_;
  const std::string peer_;
  const Bytes host_id_;
  Bytes preread_;
  // Set up by the handshake (reader thread). The writer thread seals with
  // sealer_ (set under m_); the reader thread opens with opener_.
  std::optional<RecordSealer> sealer_;
  std::optional<RecordOpener> opener_;

  mutable std::mutex m_;
  std::condition_variable wake_;
  std::deque<Bytes> queue_;
  size_t pending_ = 0;
  std::string device_id_;
  bool hello_seen_ = false;
  // HELLO or STANDBY seen: heartbeats and sends may flow.
  bool established_ = false;
  bool closed_ = false;
  std::atomic<Clock::rep> last_receive_{
      Clock::now().time_since_epoch().count()};

  // Video over UDP, when the tablet can take it.
  crypto::Key udp_key_{};
  Bytes udp_token_;
  std::unique_ptr<UdpPacketizer> packetizer_;
  std::optional<net::Address> udp_peer_;  // guarded by m_
  uint32_t config_id_ = 0;                // encoder thread
};

}  // namespace spanly

#endif  // SRC_CORE_TCP_LINK_HPP_
