// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_SECURITY_CRYPTO_HPP_
#define CORE_SECURITY_CRYPTO_HPP_
// Encryption for the Wi-Fi link (PROTOCOL.md, "Wi-Fi"). Each paired device has
// its own 32-byte secret, handed over on USB or when pairing by code. A Wi-Fi
// session starts with the device saying who it is (its 16-byte ID) and both
// sides exchanging a random 16-byte nonce; HKDF-SHA256 turns that device's
// secret + nonces into one key per direction. Every record is AES-256-GCM with
// a per-direction counter as the nonce (4 zero bytes + big-endian u64).

#include <array>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string_view>

#include "core/protocol/protocol.hpp"

namespace spanly::crypto {

constexpr size_t kKeySize = 32;
using Key = std::array<uint8_t, kKeySize>;
/// A SHA-256 hash.
constexpr size_t kDigestSize = 32;
using Digest = std::array<uint8_t, kDigestSize>;

// The device's first bytes on a Wi-Fi connection, followed by its ID and nonce;
// the host answers with its own ID and nonce.
constexpr std::string_view kMagic = "SPW3";
using spanly::kIdSize;
constexpr size_t kNonceSize = 16;
constexpr size_t kTagSize = 16;
/// Each side's random nonce in a handshake.
using SessionNonce = std::array<uint8_t, kNonceSize>;
using SessionNonceView = std::span<const uint8_t, kNonceSize>;
/// A P-256 public key as X.509 SubjectPublicKeyInfo, and an ECDH secret.
constexpr size_t kPublicKeySize = 91;
using PublicKeyBytes = std::array<uint8_t, kPublicKeySize>;
constexpr size_t kSharedSecretSize = 32;
using SharedSecret = std::array<uint8_t, kSharedSecretSize>;

struct Keys {
  Key send;
  Key receive;
};

void RandomBytes(uint8_t* out, size_t n);
/// `kSize` random bytes, on the stack: a nonce, a token.
template <size_t kSize>
std::array<uint8_t, kSize> Random() {
  std::array<uint8_t, kSize> bytes{};
  RandomBytes(bytes.data(), bytes.size());
  return bytes;
}

Key Hkdf(ByteView secret, ByteView salt, std::string_view info);

/// Session keys for the host (server) side.
Keys ServerKeys(ByteView secret, SessionNonceView client_nonce,
                SessionNonceView server_nonce);
/// The same session's keys for the viewer (client) side: send and receive
/// swapped.
Keys ClientKeys(ByteView secret, SessionNonceView client_nonce,
                SessionNonceView server_nonce);

/// The key for video datagrams (host to device) of one Wi-Fi session.
Key UdpKey(ByteView secret, SessionNonceView client_nonce,
           SessionNonceView server_nonce);
/// The key for input datagrams (device to host) of the same session.
Key UdpInputKey(ByteView secret, SessionNonceView client_nonce,
                SessionNonceView server_nonce);
/// The key two devices pairing by code agree on.
Key PairingKey(ByteView shared, SessionNonceView viewer_nonce,
               SessionNonceView host_nonce);

/// AES-256-GCM with one key, set up once: what the per-frame and per-record
/// paths use, since Seal and Open below set the key up again (mbedtls
/// allocates for it) and return new memory on every call. One thread at a
/// time.
class Aead {
 public:
  explicit Aead(const Key& key);
  Aead(const Aead&) = delete;
  Aead& operator=(const Aead&) = delete;
  Aead(Aead&&) noexcept;
  Aead& operator=(Aead&&) noexcept;
  ~Aead();

  /// Encrypts in[0, n) to out[0, n) (`out` may be `in`) and writes the tag
  /// after it, to out[n, n + kTagSize).
  void Seal(const uint8_t* in, size_t n, uint8_t* out, uint64_t counter);
  /// Decrypts in[0, n), whose tag follows it at in[n, n + kTagSize), to
  /// out[0, n) (`out` may be `in`). False, with out[0, n) wiped, if the tag
  /// doesn't match.
  [[nodiscard]] bool Open(const uint8_t* in, size_t n, uint8_t* out,
                          uint64_t counter);

 private:
  struct State;
  std::unique_ptr<State> s_;
};

/// ciphertext || tag
Bytes Seal(ByteView plain, const Key& key, uint64_t counter);
std::optional<Bytes> Open(ByteView record, const Key& key, uint64_t counter);

/// SHA-256 of `parts`, each preceded by its length as a big-endian u16, so the
/// parts can't run into each other (pairing by code).
Digest LengthPrefixedSha256(std::initializer_list<ByteView> parts);

Digest Sha256(ByteView data);

/// Whether `signature` (DER, as OpenSSL writes it) is an ECDSA signature of
/// `message`'s SHA-256 by the P-256 key `public_key` (X.509
/// SubjectPublicKeyInfo): how updates are checked (core/security/update.hpp).
bool VerifySignature(ByteView public_key, ByteView message, ByteView signature);

/// A P-256 key pair, for agreeing on a key with a device being paired by code.
class EcKey {
 public:
  /// A new random key pair.
  EcKey();
  EcKey(const EcKey&) = delete;
  EcKey& operator=(const EcKey&) = delete;
  ~EcKey();
  EcKey(EcKey&&) noexcept;
  EcKey& operator=(EcKey&&) noexcept;

  /// The key pair with this private scalar (32 bytes, big-endian); for tests.
  static std::optional<EcKey> FromPrivate(ByteView scalar);

  /// The public key as X.509 SubjectPublicKeyInfo, the form Java's
  /// PublicKey.getEncoded() gives and X509EncodedKeySpec reads.
  PublicKeyBytes PublicKey() const;
  /// ECDH with another P-256 public key in that form: the shared x-coordinate
  /// (32 bytes), as Java's KeyAgreement gives it. None if `peer` isn't a valid
  /// P-256 key.
  std::optional<SharedSecret> Agree(ByteView peer) const;

 private:
  struct State;
  explicit EcKey(std::unique_ptr<State> s);
  std::unique_ptr<State> s_;
};

}  // namespace spanly::crypto

#endif  // CORE_SECURITY_CRYPTO_HPP_
