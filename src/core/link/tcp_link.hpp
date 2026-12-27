// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_TCP_LINK_HPP_
#define CORE_LINK_TCP_LINK_HPP_
// One device connection over Wi-Fi (TCP), encrypted with keys derived from that
// device's own pairing secret (see crypto.hpp): it says its ID first, and a
// device that isn't paired, or doesn't know the secret, gets nowhere. A reader
// thread turns bytes into messages; a writer thread sends queued ones, so
// callers never block on the network. Heartbeats both ways every 0.5 s: 4 s of
// silence from the device means it is gone.
//
// Video and sound go over UDP when the device can take them: held for up to
// 0.5 s at the start while the device registers, over TCP if UDP doesn't get
// through both ways, and back on TCP whenever the device says UDP went quiet
// (UDP_LOST) until it hears our pings again. A keyframe follows each switch.
// The device's input comes both ways, over TCP and in UDP datagrams that also
// carry the input just before it: each goes to the callbacks once, in order,
// from whichever path brings it first (tcp_link_input.cpp).

#include <array>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "core/link/link.hpp"
#include "core/link/net.hpp"
#include "core/link/send_queue.hpp"
#include "core/link/udp_video.hpp"
#include "core/protocol/flow.hpp"
#include "core/security/crypto.hpp"
#include "core/security/records.hpp"

namespace spanly
{

/// Says that a device isn't paired: one with an old or wrong pairing retries
/// every half second, so once a minute for each. Any thread.
class UnpairedLog
{
 public:
  void Say(const std::string& peer);
  /// Whether it is time to say it of `peer` (and then it counts as said).
  bool Due(const std::string& peer, Clock::time_point now);

 private:
  std::mutex m_;
  std::map<std::string, Clock::time_point> said_;
};

class TcpLink : public Link, public UdpPeer
{
 public:
  /// A paired device's secret by its ID (hex), or none: not paired. Called on
  /// the link's reader thread.
  using SecretLookup =
      std::function<std::optional<Bytes>(const std::string& id)>;

  /// `preread`: the connection's first bytes, already read by the listener.
  /// `host_id`: this computer's 16-byte ID, told to the device in the
  /// handshake (it picks its pairing by it). `udp`: where video and sound go
  /// out, for a device that can take them over UDP. `place`: the listener's
  /// count of connections that have proven nothing yet, let go of once this
  /// one has or ends. `unpaired`: where it says that its device isn't paired
  /// (null: nowhere), the listener's too.
  TcpLink(net::Socket socket, SecretLookup secret, std::string peer,
          Bytes host_id, UdpEndpoint& udp, Bytes preread = {},
          std::shared_ptr<void> place = nullptr,
          std::shared_ptr<UnpairedLog> unpaired = nullptr);
  ~TcpLink() override;

  /// The paired device it proved to be (hex ID), once the handshake is done.
  std::string DeviceId() const override;

  /// Start the reader and writer threads (after the callbacks are set).
  void Start();
  void Close(const std::string& reason);

  Kind kind() const override { return Kind::kWifi; }
  bool Connected() const override;

  /// The device registered over UDP (receive thread).
  void OnRegistered(const net::Address& from, bool heard) override;
  /// A datagram from the device's UDP address (receive thread): its input.
  void OnDatagram(ByteView datagram) override;

  /// Called once when the connection ends, whether or not the device said
  /// HELLO.
  std::function<void()> on_closed;

 protected:
  SendCost Transmit(Msg type, ByteView head, ByteView body) override;
  void HandleMessage(const Message& m) override;

 private:
  void ReadLoop();
  void WriteLoop();
  bool Handshake(Bytes& raw);
  void OfferUdp();
  /// True while video and sound wait for UDP at the start (then dropped).
  bool HoldingForUdp();
  /// The path changed: no picture until a keyframe, which is asked for.
  void NeedKeyframe();
  /// None if the device isn't on UDP (send over TCP instead).
  std::optional<SendCost> SendUdp(Msg type, ByteView head, ByteView body);
  std::optional<SendCost> SendAudioUdp(ByteView packet);
  /// The device's input number `index`, from either path, under input_m_.
  void Input(uint32_t index, const Message& m);

  net::Socket socket_;
  const SecretLookup secret_;
  const std::string peer_;
  const Bytes host_id_;
  UdpEndpoint& udp_;
  Bytes preread_;
  std::shared_ptr<void> place_;
  const std::shared_ptr<UnpairedLog> unpaired_;
  // Set up by the handshake (reader thread). The writer thread seals with
  // sealer_ (set under m_); the reader thread opens with opener_.
  std::optional<RecordSealer> sealer_;
  std::optional<RecordOpener> opener_;

  SendQueue queue_;
  mutable std::mutex m_;
  std::string device_id_;
  bool hello_seen_ = false;
  // HELLO or STANDBY seen: heartbeats and sends may flow.
  bool established_ = false;
  bool closed_ = false;
  std::atomic<Clock::rep> last_receive_{
      Clock::now().time_since_epoch().count()};

  // Video and sound over UDP, when the device can take it.
  crypto::Key udp_key_{};
  std::optional<UdpToken> udp_token_;
  std::optional<net::Address> udp_peer_;  // guarded by m_
  // The encoder's thread sends with them (one at a time: an encoder being
  // replaced may still be finishing a frame).
  std::mutex udp_m_;
  std::optional<UdpPacketizer> packetizer_;
  // How much parity to send: raised by the reader thread when the device
  // still loses a frame, read by the encoder's.
  std::mutex fec_m_;
  fec::FecOverhead fec_overhead_;  // guarded by fec_m_
  uint32_t config_id_ = 0;
  // Sound has its own, so a frame going out never holds it up: the capture
  // thread sends with it. Its sequence numbers start at 2^63.
  std::mutex audio_m_;
  std::optional<UdpPacketizer> audio_packetizer_;
  uint32_t audio_id_ = 0;
  // Steady-clock time until which video and sound wait for UDP; 0: no wait.
  std::atomic<Clock::rep> hold_until_{0};
  // A frame was dropped or the path changed: frames wait for a keyframe.
  std::atomic<bool> need_key_{false};

  // Input: counted on TCP and numbered in datagrams, delivered once each.
  std::optional<crypto::Aead> input_aead_;  // the receive thread's, once set
  std::mutex input_m_;
  uint32_t tcp_inputs_ = 0;  // guarded by input_m_
  uint32_t next_input_ = 0;  // the next one to deliver; input_m_
  uint64_t input_seq_ = 0;   // the newest datagram's; input_m_
  /// Inputs that came before the ones ahead of them, each at its number
  /// modulo kMaxEarly; input_m_.
  static constexpr uint32_t kMaxEarly = 64;
  struct EarlyInput
  {
    bool waiting = false;
    Msg type = Msg::kNop;
    InplaceVector<uint8_t, kMaxInputLength> payload;
  };
  std::array<EarlyInput, kMaxEarly> early_;
};

}  // namespace spanly

#endif  // CORE_LINK_TCP_LINK_HPP_
