// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/code_pairing.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <string>
#include <utility>

namespace spanly::pairing
{

namespace
{

constexpr size_t kMaxKey = 200;
constexpr size_t kMaxName = 255;  // its length goes in one byte
/// Each side's answer to the question on its screen.
constexpr uint8_t kNo = 0;
constexpr uint8_t kYes = 1;

using KeyBytes = InplaceVector<uint8_t, kMaxKey>;
/// Room for any message of the exchange: a magic, a key with its length, a
/// nonce, and an ID and a name with its length.
using Outgoing =
    FixedBytes<kMagic.size() + sizeof(uint16_t) + kMaxKey + crypto::kNonceSize +
               kIdSize + sizeof(uint8_t) + kMaxName>;

ByteView Text(std::string_view s)
{
  return {reinterpret_cast<const uint8_t*>(s.data()), s.size()};
}

/// The next `kSize` bytes, or none if the connection ended or timed out first.
template <size_t kSize>
std::optional<std::array<uint8_t, kSize>> Read(const net::Socket& s)
{
  std::array<uint8_t, kSize> out{};
  if (!net::ReceiveAll(s, out))
  {
    return std::nullopt;
  }
  return out;
}

std::optional<KeyBytes> ReadKey(const net::Socket& s)
{
  auto length = Read<sizeof(uint16_t)>(s);
  if (!length)
  {
    return std::nullopt;
  }
  size_t size = LoadBig<uint16_t>(length->data());
  if (size == 0 || size > kMaxKey)
  {
    return std::nullopt;
  }
  KeyBytes key;
  if (!net::ReceiveAll(s, {key.Extend(size), size}))
  {
    return std::nullopt;
  }
  return key;
}

std::optional<Peer> ReadPeer(const net::Socket& s)
{
  auto id = Read<kIdSize>(s);
  auto length = id ? Read<1>(s) : std::nullopt;
  if (!length)
  {
    return std::nullopt;
  }
  std::array<uint8_t, kMaxName> name{};
  std::span<uint8_t> said = std::span(name).first(length->front());
  if (!net::ReceiveAll(s, said))
  {
    return std::nullopt;
  }
  return Peer{Bytes(id->begin(), id->end()),
              std::string(said.begin(), said.end())};
}

void PutKey(Outgoing& out, ByteView key)
{
  out.U16(static_cast<uint16_t>(key.size())).Raw(key);
}

void PutPeer(Outgoing& out, const Peer& p)
{
  ByteView name = Text(p.name);
  name = name.first(std::min(name.size(), kMaxName));
  out.Raw(p.id).U8(static_cast<uint8_t>(name.size())).Raw(name);
}

}  // namespace

crypto::Digest Commitment(ByteView public_key, ByteView nonce)
{
  return crypto::LengthPrefixedSha256(
      {Text("spanly commit"), public_key, nonce});
}

std::string Code(ByteView viewer_key, ByteView host_key, ByteView viewer_nonce,
                 ByteView host_nonce, const Peer& viewer, const Peer& host)
{
  constexpr uint32_t kCodes = 1'000'000;  // six digits
  crypto::Digest h = crypto::LengthPrefixedSha256(
      {Text("spanly code"), viewer_key, host_key, viewer_nonce, host_nonce,
       viewer.id, Text(viewer.name), host.id, Text(host.name)});
  return std::format("{:06}", U32At(h, 0) % kCodes);
}

Host::Host(const net::Socket& socket, Peer self)
    : socket_(socket), self_(std::move(self))
{}

std::optional<Agreement> Host::Start()
{
  auto viewer_key = ReadKey(socket_);
  auto viewer = viewer_key ? ReadPeer(socket_) : std::nullopt;
  if (!viewer)
  {
    return std::nullopt;
  }
  auto own_key = key_.PublicKey();
  auto nonce = crypto::Random<crypto::kNonceSize>();
  if (!net::SendAll(socket_, Commitment(own_key, nonce)))
  {
    return std::nullopt;
  }
  auto viewer_nonce = Read<crypto::kNonceSize>(socket_);
  if (!viewer_nonce)
  {
    return std::nullopt;
  }
  Outgoing reply;
  PutKey(reply, own_key);
  reply.Raw(nonce);
  PutPeer(reply, self_);
  if (!net::SendAll(socket_, reply))
  {
    return std::nullopt;
  }
  auto shared = key_.Agree(*viewer_key);
  if (!shared)
  {
    return std::nullopt;
  }
  agreed_ = crypto::PairingKey(*shared, *viewer_nonce, nonce);
  return Agreement{
      Code(*viewer_key, own_key, *viewer_nonce, nonce, *viewer, self_),
      *agreed_, std::move(*viewer)};
}

Viewer::Viewer(const net::Socket& socket, Peer self)
    : socket_(socket), self_(std::move(self))
{
  // The name as it goes out, which is what the host's code covers.
  if (self_.name.size() > kMaxName)
  {
    self_.name.resize(kMaxName);
  }
}

std::optional<Agreement> Viewer::Start()
{
  auto own_key = key_.PublicKey();
  // Each step goes out whole, so the host never waits on half of it.
  Outgoing hello;
  hello.Raw(Text(kMagic));
  PutKey(hello, own_key);
  PutPeer(hello, self_);
  if (!net::SendAll(socket_, hello))
  {
    return std::nullopt;
  }
  auto promised = Read<std::tuple_size_v<crypto::Digest>>(socket_);
  if (!promised)
  {
    return std::nullopt;
  }
  auto nonce = crypto::Random<crypto::kNonceSize>();
  if (!net::SendAll(socket_, nonce))
  {
    return std::nullopt;
  }
  auto host_key = ReadKey(socket_);
  auto host_nonce = host_key ? Read<crypto::kNonceSize>(socket_) : std::nullopt;
  auto host = host_nonce ? ReadPeer(socket_) : std::nullopt;
  // The host promised this key and nonce before it saw ours: holding it to
  // that leaves a device in the middle one guess at the code.
  if (!host || *promised != Commitment(*host_key, *host_nonce))
  {
    return std::nullopt;
  }
  auto shared = key_.Agree(*host_key);
  if (!shared)
  {
    return std::nullopt;
  }
  agreed_ = crypto::PairingKey(*shared, nonce, *host_nonce);
  // Its name as the code covers it: what the host sent, as it was.
  std::string code = Code(own_key, *host_key, nonce, *host_nonce, self_, *host);
  return Agreement{std::move(code), *agreed_, std::move(*host)};
}

std::optional<Bytes> Viewer::Finish(bool accept) const
{
  const std::array<uint8_t, 1> answer{accept ? kYes : kNo};
  if (!net::SendAll(socket_, answer) || !accept || !agreed_)
  {
    return std::nullopt;
  }
  auto result = Read<1>(socket_);
  if (!result || result->front() != kYes)
  {
    return std::nullopt;
  }
  auto sealed = Read<kSecretSize + crypto::kTagSize>(socket_);
  if (!sealed)
  {
    return std::nullopt;
  }
  return crypto::Open(*sealed, *agreed_, 0);
}

bool Host::ViewerAnswer() const
{
  auto answer = Read<1>(socket_);
  return answer && answer->front() == kYes;
}

bool Host::Finish(const std::optional<Bytes>& secret) const
{
  FixedBytes<1 + kSecretSize + crypto::kTagSize> out;
  if (!secret || secret->size() != kSecretSize || !agreed_)
  {
    return net::SendAll(socket_, out.U8(kNo));
  }
  out.U8(kYes);
  uint8_t* sealed = out.Extend(kSecretSize + crypto::kTagSize);
  crypto::Aead(*agreed_).Seal(secret->data(), secret->size(), sealed, 0);
  return net::SendAll(socket_, out);
}

}  // namespace spanly::pairing
