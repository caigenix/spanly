// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/tcp_link.hpp"

#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "core/log.hpp"

namespace spanly {

using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""s;

namespace {

/// A device with an old or wrong pairing retries every half second: say so once
/// a minute.
void LogUnpaired(const std::string& peer) {
  // Never destroyed: connections are handled on threads that outlive main.
  struct Said {
    std::mutex lock;
    std::map<std::string, Clock::time_point> last;
  };
  static auto& said = *new Said;
  std::scoped_lock l(said.lock);
  auto& t = said.last[peer];
  if (t != Clock::time_point{} && Clock::now() - t < 60s) return;
  t = Clock::now();
  Log("Wi-Fi: a device that isn't paired tried to connect ({}); pair it "
      "from the menu (Paired Devices) or plug it in with USB",
      peer);
}

}  // namespace

TcpLink::TcpLink(net::Socket socket, SecretLookup secret, std::string peer,
                 Bytes host_id, Bytes preread)
    : socket_(std::move(socket)),
      secret_(std::move(secret)),
      peer_(std::move(peer)),
      host_id_(std::move(host_id)),
      preread_(std::move(preread)) {
  net::SetNoDelay(socket_);
}

std::string TcpLink::DeviceId() const {
  std::scoped_lock l(m_);
  return device_id_;
}

TcpLink::~TcpLink() = default;

void TcpLink::Start() {
  auto self = std::static_pointer_cast<TcpLink>(shared_from_this());
  std::thread([self] { self->ReadLoop(); }).detach();
  std::thread([self] { self->WriteLoop(); }).detach();
}

bool TcpLink::Connected() const {
  std::scoped_lock l(m_);
  return hello_seen_ && !closed_;
}

size_t TcpLink::Backlog() const {
  std::scoped_lock l(m_);
  return pending_;
}

void TcpLink::Transmit(Msg type, ByteView payload) {
  {
    std::scoped_lock l(m_);
    if (!established_ || closed_) return;
  }
  if ((type == Msg::kFrame || type == Msg::kConfig) && SendUdp(type, payload))
    return;
  Queue(Encode(type, payload));
}

void TcpLink::OfferUdp() {
  auto& endpoint = UdpEndpoint::Shared();
  if (!endpoint.Available()) return;
  udp_token_ = crypto::Random(kUdpTokenSize);
  packetizer_ = std::make_unique<UdpPacketizer>(udp_key_);
  std::weak_ptr<TcpLink> weak =
      std::static_pointer_cast<TcpLink>(shared_from_this());
  endpoint.Expect(udp_token_, [weak](const net::Address& from) {
    auto self = weak.lock();
    if (!self) return;
    bool first = false;
    {
      std::scoped_lock l(self->m_);
      first = !self->udp_peer_;
      self->udp_peer_ = from;  // also follows the tablet if its address changes
    }
    if (!first) return;
    self->Queue(Encode(Msg::kUdpReady));
    Log("Wi-Fi video over UDP");
  });
  Bytes offer = udp_token_;
  offer.push_back(static_cast<uint8_t>(kUdpVideoPort >> 8U));
  offer.push_back(static_cast<uint8_t>(kUdpVideoPort & 0xFFU));
  Queue(Encode(Msg::kUdpOffer, offer));
}

/// Encoder thread. False if the tablet isn't on UDP (send over TCP instead).
bool TcpLink::SendUdp(Msg type, ByteView payload) {
  std::optional<net::Address> peer;
  {
    std::scoped_lock l(m_);
    peer = udp_peer_;
  }
  if (!peer || !packetizer_) return false;
  uint32_t id = type == Msg::kFrame && payload.size() >= 5 ? U32At(payload, 1)
                                                           : ++config_id_;
  for (const Bytes& d :
       packetizer_->Packetize(static_cast<uint8_t>(type), id, payload)) {
    UdpEndpoint::Shared().Send(*peer, d);
  }
  return true;
}

void TcpLink::Queue(Bytes message) {
  std::scoped_lock l(m_);
  queue_.push_back(std::move(message));
  ++pending_;
  wake_.notify_one();
}

void TcpLink::Close(const std::string& reason) {
  bool was_up = false;
  {
    std::scoped_lock l(m_);
    if (closed_) return;
    closed_ = true;
    was_up = hello_seen_;
    queue_.clear();
    pending_ = 0;
    wake_.notify_all();
  }
  socket_.Shutdown();  // wakes the reader
  if (!udp_token_.empty()) UdpEndpoint::Shared().Forget(udp_token_);
  if (on_closed) on_closed();
  if (!was_up) return;
  Log("Wi-Fi link closed ({})", reason);
  if (on_disconnect) on_disconnect();
}

void TcpLink::HandleMessage(const Message& m) {
  if (m.type == static_cast<uint8_t>(Msg::kHello)) {
    bool first = false;
    {
      std::scoped_lock l(m_);
      first = !hello_seen_;
      hello_seen_ = established_ = true;
    }
    if (first) Log("device connected over Wi-Fi");
    // Caps bit 1: the tablet can take its video over UDP.
    if (first && m.payload.size() >= 16 && (U32At(m.payload, 12) & 2U)) {
      OfferUdp();
    }
  } else if (m.type == static_cast<uint8_t>(Msg::kStandby)) {
    bool first = false;
    {
      std::scoped_lock l(m_);
      first = !established_;
      established_ = true;
    }
    if (first) Log("device keeps Wi-Fi ready while on USB");
  }
  Link::HandleMessage(m);
}

void TcpLink::ReadLoop() {
  net::SetReceiveTimeout(socket_, 1000);
  Bytes raw = std::move(preread_);
  Reader reader;
  Bytes chunk(64 * 1024);
  bool keys_ready = false;
  while (true) {
    int64_t n = net::Receive(socket_, chunk.data(), chunk.size());
    {
      std::scoped_lock l(m_);
      if (closed_) return;
    }
    if (n == 0) return Close("connection ended");
    if (n < 0) {
      auto silent =
          Clock::now().time_since_epoch().count() - last_receive_.load();
      if (Clock::duration(silent) > 4s) return Close("no heartbeat");
      continue;  // receive timeout: check again
    }
    last_receive_ = Clock::now().time_since_epoch().count();
    raw.insert(raw.end(), chunk.begin(), chunk.begin() + n);
    if (!keys_ready) {
      if (raw.size() <
          crypto::kMagic.size() + crypto::kIdSize + crypto::kNonceSize) {
        continue;
      }
      if (!Handshake(raw)) {
        LogUnpaired(peer_);
        return Close("not paired");
      }
      keys_ready = true;
    }
    if (!opener_ || !opener_->Open(raw, reader)) {
      LogUnpaired(peer_);
      return Close("failed authentication");
    }
    Drain(reader);
  }
}

/// "SPW3" + the tablet's ID + its nonce; we answer with our ID and nonce (the
/// tablet picks its pairing by our ID: it may have come by address, not by our
/// beacon) and derive the session keys from that tablet's secret. False if it
/// isn't paired.
bool TcpLink::Handshake(Bytes& raw) {
  if (std::memcmp(raw.data(), crypto::kMagic.data(), crypto::kMagic.size()) !=
      0) {
    return false;
  }
  std::string id =
      ToHex(ByteView(raw.data() + crypto::kMagic.size(), crypto::kIdSize));
  std::optional<Bytes> secret = secret_ ? secret_(id) : std::nullopt;
  if (!secret) return false;
  ByteView client_nonce(raw.data() + crypto::kMagic.size() + crypto::kIdSize,
                        crypto::kNonceSize);
  Bytes server_nonce = crypto::Random(crypto::kNonceSize);
  crypto::Keys keys = crypto::ServerKeys(*secret, client_nonce, server_nonce);
  {
    std::scoped_lock l(m_);  // the writer thread reads sealer_
    sealer_.emplace(keys.send);
    device_id_ = id;
  }
  opener_.emplace(keys.receive);
  udp_key_ = crypto::UdpKey(*secret, client_nonce, server_nonce);
  raw.erase(raw.begin(),
            raw.begin() +
                static_cast<ptrdiff_t>(crypto::kMagic.size() + crypto::kIdSize +
                                       crypto::kNonceSize));
  Bytes reply = host_id_;
  reply.resize(crypto::kIdSize);
  reply.insert(reply.end(), server_nonce.begin(), server_nonce.end());
  return net::SendAll(socket_, reply);
}

void TcpLink::WriteLoop() {
  while (true) {
    Bytes next;
    RecordSealer* sealer = nullptr;
    {
      std::unique_lock l(m_);
      // An idle screen sends nothing: heartbeat every 0.5 s so the tablet knows
      // we're here.
      if (!wake_.wait_for(l, 500ms,
                          [&] { return closed_ || !queue_.empty(); })) {
        if (!established_) continue;
        queue_.push_back(Encode(Msg::kNop));
        ++pending_;
      }
      if (closed_) return;
      next = std::move(queue_.front());
      queue_.pop_front();
      if (!sealer_) {  // nothing goes out before the handshake
        if (pending_ > 0) --pending_;
        continue;
      }
      sealer = &*sealer_;
    }
    Bytes wire = sealer->Seal(next);
    bool ok = net::SendAll(socket_, wire);
    {
      std::scoped_lock l(m_);
      if (pending_ > 0) --pending_;
    }
    if (!ok) return Close("write failed");
  }
}

}  // namespace spanly
