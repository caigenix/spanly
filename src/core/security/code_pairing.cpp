// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/code_pairing.hpp"

#include <format>
#include <string>
#include <utility>

namespace spanly::pairing {

namespace {

constexpr size_t kMaxKey = 200;

ByteView Text(std::string_view s) {
  return {reinterpret_cast<const uint8_t*>(s.data()), s.size()};
}

/// Exactly `n` bytes, or none if the connection ended or timed out first.
std::optional<Bytes> Read(const net::Socket& s, size_t n) {
  Bytes out(n);
  for (size_t got = 0; got < n;) {
    int64_t r = net::Receive(s, out.data() + got, n - got);
    if (r <= 0) return std::nullopt;
    got += static_cast<size_t>(r);
  }
  return out;
}

std::optional<size_t> ReadU16(const net::Socket& s) {
  auto b = Read(s, 2);
  if (!b) return std::nullopt;
  return (static_cast<size_t>((*b)[0]) << 8U) | (*b)[1];
}

std::optional<Peer> ReadPeer(const net::Socket& s) {
  auto id = Read(s, crypto::kIdSize);
  auto length = id ? Read(s, 1) : std::nullopt;
  auto name = length ? Read(s, (*length)[0]) : std::nullopt;
  if (!name) return std::nullopt;
  return Peer{std::move(*id), std::string(name->begin(), name->end())};
}

void PutKey(Bytes& out, ByteView key) {
  out.push_back(static_cast<uint8_t>(key.size() >> 8U));
  out.push_back(static_cast<uint8_t>(key.size()));
  out.insert(out.end(), key.begin(), key.end());
}

void PutPeer(Bytes& out, const Peer& p) {
  out.insert(out.end(), p.id.begin(), p.id.end());
  std::string name = p.name.substr(0, 255);
  out.push_back(static_cast<uint8_t>(name.size()));
  out.insert(out.end(), name.begin(), name.end());
}

}  // namespace

Bytes Commitment(ByteView public_key, ByteView nonce) {
  return crypto::LengthPrefixedSha256(
      {Text("spanly commit"), public_key, nonce});
}

std::string Code(ByteView viewer_key, ByteView host_key, ByteView viewer_nonce,
                 ByteView host_nonce, const Peer& viewer, const Peer& host) {
  Bytes h = crypto::LengthPrefixedSha256(
      {Text("spanly code"), viewer_key, host_key, viewer_nonce, host_nonce,
       viewer.id, Text(viewer.name), host.id, Text(host.name)});
  return std::format("{:06}", U32At(h, 0) % 1'000'000U);
}

Host::Host(const net::Socket& socket, Peer self)
    : socket_(socket), self_(std::move(self)) {}

std::optional<Agreement> Host::Start() {
  auto key_size = ReadU16(socket_);
  if (!key_size || *key_size == 0 || *key_size > kMaxKey) return std::nullopt;
  auto viewer_key = Read(socket_, *key_size);
  auto viewer = viewer_key ? ReadPeer(socket_) : std::nullopt;
  if (!viewer) return std::nullopt;
  Bytes own_key = key_.PublicKey();
  Bytes nonce = crypto::Random(crypto::kNonceSize);
  if (!net::SendAll(socket_, Commitment(own_key, nonce))) return std::nullopt;
  auto viewer_nonce = Read(socket_, crypto::kNonceSize);
  if (!viewer_nonce) return std::nullopt;
  Bytes reply;
  PutKey(reply, own_key);
  reply.insert(reply.end(), nonce.begin(), nonce.end());
  PutPeer(reply, self_);
  if (!net::SendAll(socket_, reply)) return std::nullopt;
  auto shared = key_.Agree(*viewer_key);
  if (!shared) return std::nullopt;
  Bytes salt = *viewer_nonce;
  salt.insert(salt.end(), nonce.begin(), nonce.end());
  agreed_ = crypto::Hkdf(*shared, salt, "spanly pair");
  return Agreement{
      Code(*viewer_key, own_key, *viewer_nonce, nonce, *viewer, self_),
      *agreed_, std::move(*viewer)};
}

Viewer::Viewer(const net::Socket& socket, Peer self)
    : socket_(socket), self_(std::move(self)) {
  // The name as it goes out, which is what the host's code covers.
  if (self_.name.size() > 255) self_.name.resize(255);
}

std::optional<Agreement> Viewer::Start() {
  Bytes own_key = key_.PublicKey();
  // Each step goes out whole, so the host never waits on half of it.
  Bytes hello(kMagic.begin(), kMagic.end());
  PutKey(hello, own_key);
  PutPeer(hello, self_);
  if (!net::SendAll(socket_, hello)) return std::nullopt;
  auto promised = Read(socket_, 32);
  if (!promised) return std::nullopt;
  Bytes nonce = crypto::Random(crypto::kNonceSize);
  if (!net::SendAll(socket_, nonce)) return std::nullopt;
  auto key_size = ReadU16(socket_);
  if (!key_size || *key_size == 0 || *key_size > kMaxKey) return std::nullopt;
  auto host_key = Read(socket_, *key_size);
  auto host_nonce = host_key ? Read(socket_, crypto::kNonceSize) : std::nullopt;
  auto host = host_nonce ? ReadPeer(socket_) : std::nullopt;
  // The host promised this key and nonce before it saw ours: holding it to
  // that leaves a device in the middle one guess at the code.
  if (!host || *promised != Commitment(*host_key, *host_nonce))
    return std::nullopt;
  auto shared = key_.Agree(*host_key);
  if (!shared) return std::nullopt;
  Bytes salt = nonce;
  salt.insert(salt.end(), host_nonce->begin(), host_nonce->end());
  agreed_ = crypto::Hkdf(*shared, salt, "spanly pair");
  // Its name as the code covers it: what the host sent, as it was.
  std::string code = Code(own_key, *host_key, nonce, *host_nonce, self_, *host);
  return Agreement{std::move(code), *agreed_, std::move(*host)};
}

std::optional<Bytes> Viewer::Finish(bool accept) const {
  if (!net::SendAll(socket_, Bytes{static_cast<uint8_t>(accept ? 1 : 0)}) ||
      !accept || !agreed_) {
    return std::nullopt;
  }
  auto result = Read(socket_, 1);
  if (!result || (*result)[0] != 1) return std::nullopt;
  auto sealed = Read(socket_, 32 + crypto::kTagSize);
  if (!sealed) return std::nullopt;
  return crypto::Open(*sealed, *agreed_, 0);
}

bool Host::ViewerAnswer() const {
  auto answer = Read(socket_, 1);
  return answer && (*answer)[0] == 1;
}

bool Host::Finish(const std::optional<Bytes>& secret) const {
  if (!secret || !agreed_) return net::SendAll(socket_, Bytes{0});
  Bytes out{1};
  Bytes sealed = crypto::Seal(*secret, *agreed_, 0);
  out.insert(out.end(), sealed.begin(), sealed.end());
  return net::SendAll(socket_, out);
}

}  // namespace spanly::pairing
