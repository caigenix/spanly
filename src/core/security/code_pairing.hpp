// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_SECURITY_CODE_PAIRING_HPP_
#define CORE_SECURITY_CODE_PAIRING_HPP_
// Pairing a device over Wi-Fi with no cable (PROTOCOL.md, "Pairing by code"):
// the host and the device agree on a key (ECDH, P-256), and both show a 6-digit
// code made from everything exchanged. The user checks the codes match and
// agrees on both; then the host hands over the device's own Wi-Fi secret,
// encrypted with the agreed key. The host commits to its key and nonce before
// it sees the device's nonce, so a device in the middle gets one guess in a
// million. Host is the host's side (the Android app's CodePairing.Host);
// Viewer the side of a device that pairs with a host (CodePairing.Viewer),
// which a computer takes when it shows another computer's screen.

#include <optional>
#include <string>
#include <string_view>

#include "core/link/net.hpp"
#include "core/security/crypto.hpp"

namespace spanly::pairing {

/// A device's first bytes when it asks to pair (then no encryption until the
/// secret).
constexpr std::string_view kMagic = "SPP1";

/// One side: its 16-byte ID and its name.
struct Peer {
  Bytes id;
  std::string name;
};

/// What both sides agreed on: the code to show, the key the secret goes under,
/// and who the device is.
struct Agreement {
  std::string code;
  crypto::Key key{};
  Peer peer;
};

/// SHA-256 of "spanly commit", the host's public key and its nonce.
crypto::Digest Commitment(ByteView public_key, ByteView nonce);

/// Six digits from the whole exchange; both sides get the same only if nobody
/// changed a byte.
std::string Code(ByteView viewer_key, ByteView host_key, ByteView viewer_nonce,
                 ByteView host_nonce, const Peer& viewer, const Peer& host);

/// The host's side on a connection whose "SPP1" has been read. Blocking; the
/// socket's receive timeout bounds each wait.
class Host {
 public:
  Host(const net::Socket& socket, Peer self);

  /// Keys, nonces and names both ways. None if the device left or sent
  /// something that isn't a pairing request.
  std::optional<Agreement> Start();
  /// Waits for the device's user: true if they saw the same code and agreed.
  bool ViewerAnswer() const;
  /// Tell the device: none (declined), or its secret, sealed with the agreed
  /// key.
  bool Finish(const std::optional<Bytes>& secret) const;

 private:
  const net::Socket& socket_;
  Peer self_;
  crypto::EcKey key_;
  std::optional<crypto::Key> agreed_;
};

/// The viewer's side: it connects to the host's port 27184 and sends "SPP1"
/// itself. Blocking; the socket's receive timeout bounds each wait.
class Viewer {
 public:
  Viewer(const net::Socket& socket, Peer self);

  /// Keys, nonces and names both ways, the code to show and who the host is.
  /// None if the host left, sent something else, or broke its commitment.
  std::optional<Agreement> Start();
  /// Give the user's answer (true: the codes match and they agreed); the
  /// host's own secret for this device once both agreed, else none.
  std::optional<Bytes> Finish(bool accept) const;

 private:
  const net::Socket& socket_;
  Peer self_;
  crypto::EcKey key_;
  std::optional<crypto::Key> agreed_;
};

}  // namespace spanly::pairing

#endif  // CORE_SECURITY_CODE_PAIRING_HPP_
