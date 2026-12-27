// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/tcp_link.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "core/log.hpp"

namespace spanly
{

namespace
{

/// The largest first record a device may send: a HELLO or STANDBY is far
/// smaller.
constexpr size_t kMaxFirstRecord = size_t{64} * 1024;

/// The device's first bytes: "SPW3", its ID and its nonce.
constexpr size_t kFirstBytes =
    crypto::kMagic.size() + crypto::kIdSize + crypto::kNonceSize;

/// Sound's datagrams are sealed with the video's key: their numbers start
/// here, which the video's never reach.
constexpr uint64_t kFirstAudioSeq = uint64_t{1} << 63U;

/// How long video and sound wait for UDP to get through at the start.
constexpr std::chrono::milliseconds kUdpProbeTime{500};
/// How long a device has to prove that it knows its secret.
constexpr std::chrono::seconds kProofTime{5};

}  // namespace

bool UnpairedLog::Due(const std::string& peer, Clock::time_point now)
{
  // Plenty to remember, and to log, in a minute.
  constexpr size_t kMaxPeers = 64;
  static constexpr std::chrono::seconds kSayEvery{60};
  std::scoped_lock l(m_);
  std::erase_if(said_,
                [now](const auto& e) { return now - e.second >= kSayEvery; });
  return said_.size() < kMaxPeers && said_.emplace(peer, now).second;
}

void UnpairedLog::Say(const std::string& peer)
{
  if (!Due(peer, Clock::now()))
  {
    return;
  }
  Log("Wi-Fi: a device that isn't paired tried to connect ({}); pair it "
      "from the menu (Paired Devices) or plug it in with USB",
      peer);
}

TcpLink::TcpLink(net::Socket socket, SecretLookup secret, std::string peer,
                 Bytes host_id, UdpEndpoint& udp, Bytes preread,
                 std::shared_ptr<void> place,
                 std::shared_ptr<UnpairedLog> unpaired)
    : socket_(std::move(socket)),
      secret_(std::move(secret)),
      peer_(std::move(peer)),
      host_id_(std::move(host_id)),
      udp_(udp),
      preread_(std::move(preread)),
      place_(std::move(place)),
      unpaired_(std::move(unpaired))
{
  net::SetNoDelay(socket_);
}

std::string TcpLink::DeviceId() const
{
  std::scoped_lock l(m_);
  return device_id_;
}

TcpLink::~TcpLink() = default;

void TcpLink::Start()
{
  auto self = std::static_pointer_cast<TcpLink>(shared_from_this());
  std::thread([self] { self->ReadLoop(); }).detach();
  std::thread([self] { self->WriteLoop(); }).detach();
}

bool TcpLink::Connected() const
{
  std::scoped_lock l(m_);
  return hello_seen_ && !closed_;
}

SendCost TcpLink::Transmit(Msg type, ByteView head, ByteView body)
{
  {
    std::scoped_lock l(m_);
    if (!established_ || closed_)
    {
      return {};
    }
  }
  bool picture = type == Msg::kFrame || type == Msg::kFramePart;
  bool video = picture || type == Msg::kConfig;
  bool sound = type == Msg::kAudio && body.empty();
  if ((video || sound) && HoldingForUdp())
  {
    if (picture)
    {
      need_key_ = true;
    }
    return {};
  }
  if (picture && need_key_.load())
  {
    // A keyframe, from its first part: until one, the device couldn't show it.
    bool first = type == Msg::kFrame ||
                 (head.size() >= kFramePartHead && head[kFrameHead] == 0);
    if (head.empty() || (head[0] & kKeyframeFlag) == 0 || !first)
    {
      NeedKeyframe();
      return {};
    }
    need_key_ = false;
  }
  if (video)
  {
    if (auto cost = SendUdp(type, head, body))
    {
      return *cost;
    }
  }
  else if (sound)
  {
    if (auto cost = SendAudioUdp(head))
    {
      return *cost;
    }
  }
  queue_.Push(type, head, body);
  return {};
}

bool TcpLink::HoldingForUdp()
{
  Clock::rep until = hold_until_.load();
  if (until == 0)
  {
    return false;
  }
  if (Clock::now().time_since_epoch().count() < until)
  {
    return true;
  }
  if (!hold_until_.compare_exchange_strong(until, 0))
  {
    return false;
  }
  Log("UDP isn't getting through: Wi-Fi video and sound over TCP");
  if (need_key_.load())
  {
    NeedKeyframe();
  }
  return false;
}

void TcpLink::NeedKeyframe()
{
  need_key_ = true;
  if (on_keyframe_request)
  {
    on_keyframe_request();
  }
}

void TcpLink::OfferUdp()
{
  if (!udp_.Available())
  {
    return;
  }
  const UdpToken token = crypto::Random<kUdpTokenSize>();
  udp_token_ = token;
  {
    std::scoped_lock l(udp_m_);
    packetizer_.emplace(udp_key_);
  }
  {
    std::scoped_lock l(audio_m_);
    audio_packetizer_.emplace(udp_key_, kFirstAudioSeq);
  }
  hold_until_ = (Clock::now() + kUdpProbeTime).time_since_epoch().count();
  udp_.Expect(token, std::static_pointer_cast<TcpLink>(shared_from_this()));
  FixedBytes<kUdpOfferLength> offer;
  queue_.Push(Msg::kUdpOffer, offer.Raw(token).U16(kUdpVideoPort));
}

/// Every registration gets a ping, so the device knows UDP reaches it; once it
/// does, both ways work and the video and sound move over.
void TcpLink::OnRegistered(const net::Address& from, bool heard)
{
  {
    std::scoped_lock l(audio_m_);
    if (audio_packetizer_)
    {
      udp_.Send(from, audio_packetizer_->Ping());
    }
  }
  if (!heard)
  {
    return;
  }
  bool first = false;
  {
    std::scoped_lock l(m_);
    first = !udp_peer_;
    udp_peer_ = from;  // also follows the device if its address changes
  }
  if (!first)
  {
    return;
  }
  bool held = hold_until_.exchange(0) != 0;
  // At the start nothing went over TCP: a keyframe only if one was dropped.
  if (!held || need_key_.load())
  {
    NeedKeyframe();
  }
  // Said last, when it is true: nothing is held, the keyframe is asked for.
  queue_.Push(Msg::kUdpReady);
  Log("Wi-Fi video and sound over UDP");
}

/// Encoder thread.
std::optional<SendCost> TcpLink::SendUdp(Msg type, ByteView head, ByteView body)
{
  std::optional<net::Address> peer;
  {
    std::scoped_lock l(m_);
    peer = udp_peer_;
  }
  if (!peer)
  {
    return std::nullopt;
  }
  std::scoped_lock l(udp_m_);
  if (!packetizer_)
  {
    return std::nullopt;
  }
  // A frame's own ID comes after its flags.
  uint32_t id = 0;
  if (type == Msg::kFrame && head.size() + body.size() >= kFrameHead)
  {
    std::array<uint8_t, kFrameHead> start{};
    CopyJoined(head, body, 0, start.size(), start.data());
    id = U32At(start, 1);
  }
  else
  {
    id = ++config_id_;
  }
  SendCost cost;
  {
    std::scoped_lock fl(fec_m_);
    packetizer_->SetOverhead(fec_overhead_.Current(Clock::now()));
  }
  packetizer_->Start(type, id, head, body);
  for (ByteView d = packetizer_->Next(); !d.empty(); d = packetizer_->Next())
  {
    auto before = Clock::now();
    bool sent = udp_.Send(*peer, d);
    cost.in_system += Clock::now() - before;
    ++cost.datagrams;
    if (!sent)
    {
      ++cost.refused;
    }
  }
  return cost;
}

/// Capture thread: one Opus packet, a message of its own (one data shard and
/// its parity, a copy).
std::optional<SendCost> TcpLink::SendAudioUdp(ByteView packet)
{
  std::optional<net::Address> peer;
  {
    std::scoped_lock l(m_);
    peer = udp_peer_;
  }
  if (!peer)
  {
    return std::nullopt;
  }
  std::scoped_lock l(audio_m_);
  if (!audio_packetizer_)
  {
    return std::nullopt;
  }
  SendCost cost;
  audio_packetizer_->Start(Msg::kAudio, ++audio_id_, packet);
  for (ByteView d = audio_packetizer_->Next(); !d.empty();
       d = audio_packetizer_->Next())
  {
    ++cost.datagrams;
    if (!udp_.Send(*peer, d))
    {
      ++cost.refused;
    }
  }
  return cost;
}

void TcpLink::Close(const std::string& reason)
{
  bool was_up = false;
  {
    std::scoped_lock l(m_);
    if (closed_)
    {
      return;
    }
    closed_ = true;
    was_up = hello_seen_;
  }
  queue_.Close();      // wakes the writer
  socket_.Shutdown();  // wakes the reader
  if (udp_token_)
  {
    udp_.Forget(*udp_token_);
  }
  if (on_closed)
  {
    on_closed();
  }
  if (!was_up)
  {
    return;
  }
  Log("Wi-Fi link closed ({})", reason);
  if (on_disconnect)
  {
    on_disconnect();
  }
}

void TcpLink::HandleMessage(const Message& m)
{
  if (IsInput(m.type))
  {
    std::scoped_lock l(input_m_);
    Input(tcp_inputs_++, m);
    return;
  }
  if (m.type == Msg::kHello)
  {
    bool first = false;
    {
      std::scoped_lock l(m_);
      first = !hello_seen_;
      hello_seen_ = established_ = true;
    }
    if (first)
    {
      Log("device connected over Wi-Fi");
    }
    if (first && (Hello::Parse(m.payload).caps & kCanUdp) != 0)
    {
      OfferUdp();
    }
  }
  else if (m.type == Msg::kUdpLost)
  {
    bool was = false;
    {
      std::scoped_lock l(m_);
      was = udp_peer_.has_value();
      udp_peer_.reset();
    }
    if (was)
    {
      NeedKeyframe();
      Log("UDP went quiet: Wi-Fi video and sound over TCP until it's back");
    }
  }
  else if (m.type == Msg::kKeyframeRequest)
  {
    // A frame was lost all the same: send more parity for a while.
    std::scoped_lock l(fec_m_);
    fec_overhead_.OnLoss(Clock::now());
  }
  else if (m.type == Msg::kStandby)
  {
    bool first = false;
    {
      std::scoped_lock l(m_);
      first = !established_;
      established_ = true;
    }
    if (first)
    {
      Log("device keeps Wi-Fi ready while on USB");
    }
  }
  Link::HandleMessage(m);
}

void TcpLink::ReadLoop()
{
  constexpr int kWaitMs = 1000;
  net::SetReceiveTimeout(socket_, kWaitMs);
  Bytes raw = std::move(preread_);
  // Given back once the device proves it is paired, or when this returns.
  std::shared_ptr<void> place = std::move(place_);
  const auto started = Clock::now();
  Reader reader;
  net::ReadChunk chunk{};
  bool keys_ready = false;
  while (true)
  {
    int64_t n = net::Receive(socket_, chunk.data(), chunk.size());
    {
      std::scoped_lock l(m_);
      if (closed_)
      {
        return;
      }
    }
    if (n == 0)
    {
      return Close("connection ended");
    }
    // A device sends its first record as soon as it has our nonce.
    if (!(opener_ && opener_->Proven()) && Clock::now() - started > kProofTime)
    {
      if (unpaired_)
      {
        unpaired_->Say(peer_);
      }
      return Close("not proven in time");
    }
    if (n < 0)
    {
      auto silent =
          Clock::now().time_since_epoch().count() - last_receive_.load();
      if (Clock::duration(silent) > kSilence)
      {
        return Close("no heartbeat");
      }
      continue;  // receive timeout: check again
    }
    last_receive_ = Clock::now().time_since_epoch().count();
    raw.insert(raw.end(), chunk.begin(), chunk.begin() + n);
    if (!keys_ready)
    {
      if (raw.size() < kFirstBytes)
      {
        continue;
      }
      if (!Handshake(raw))
      {
        if (unpaired_)
        {
          unpaired_->Say(peer_);
        }
        return Close("not paired");
      }
      keys_ready = true;
    }
    bool too_long = opener_ && !opener_->Proven() && raw.size() >= 4 &&
                    U32At(raw, 0) > kMaxFirstRecord;
    if (!opener_ || too_long || !opener_->Open(raw, reader))
    {
      if (unpaired_)
      {
        unpaired_->Say(peer_);
      }
      return Close("failed authentication");
    }
    if (opener_->Proven())
    {
      place.reset();
    }
    Drain(reader);
  }
}

/// "SPW3" + the device's ID + its nonce; we answer with our ID and nonce (the
/// device picks its pairing by our ID: it may have come by address, not by our
/// beacon) and derive the session keys from that device's secret. False if it
/// isn't paired.
bool TcpLink::Handshake(Bytes& raw)
{
  FieldReader in(raw);
  if (!std::ranges::equal(in.Raw(crypto::kMagic.size()), crypto::kMagic))
  {
    return false;
  }
  std::string id = ToHex(in.Raw(crypto::kIdSize));
  std::optional<Bytes> secret = secret_ ? secret_(id) : std::nullopt;
  if (!secret)
  {
    return false;
  }
  auto client_nonce = in.Raw(crypto::kNonceSize).first<crypto::kNonceSize>();
  auto server_nonce = crypto::Random<crypto::kNonceSize>();
  crypto::Keys keys = crypto::ServerKeys(*secret, client_nonce, server_nonce);
  {
    std::scoped_lock l(m_);  // the writer thread reads sealer_
    sealer_.emplace(keys.send);
    device_id_ = id;
  }
  opener_.emplace(keys.receive);
  udp_key_ = crypto::UdpKey(*secret, client_nonce, server_nonce);
  input_aead_.emplace(crypto::UdpInputKey(*secret, client_nonce, server_nonce));
  raw.erase(raw.begin(), raw.begin() + kFirstBytes);
  FixedBytes<crypto::kIdSize + crypto::kNonceSize> reply;
  reply.Raw(host_id_).Raw(server_nonce);
  return net::SendAll(socket_, reply);
}

/// Everything queued goes out together, each message in its own record.
void TcpLink::WriteLoop()
{
  Buffer batch;
  Buffer wire;
  while (true)
  {
    SendQueue::Taken taken = queue_.Take(batch, kHeartbeatEvery);
    if (taken == SendQueue::Taken::kClosed)
    {
      return;
    }
    RecordSealer* sealer = nullptr;
    {
      std::scoped_lock l(m_);
      if (closed_)
      {
        return;
      }
      // An idle screen sends nothing: heartbeat every 0.5 s so the device knows
      // we're here.
      if (taken == SendQueue::Taken::kTimeout)
      {
        if (!established_)
        {
          continue;
        }
        EncodeTo(batch, Msg::kNop);
      }
      if (!sealer_)
      {
        continue;  // nothing goes out before the handshake
      }
      sealer = &*sealer_;
    }
    wire.Clear();
    sealer->SealMessages(wire, batch);
    if (!net::SendAll(socket_, wire))
    {
      return Close("write failed");
    }
  }
}

}  // namespace spanly
