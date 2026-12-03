// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_CRYPTO_HPP_
#define SRC_CORE_CRYPTO_HPP_
// Encryption for the Wi-Fi link (PROTOCOL.md, "Wi-Fi"). The tablet receives a
// 32-byte pairing secret over USB. Each Wi-Fi session starts with both sides
// exchanging a random 16-byte nonce; HKDF-SHA256 turns secret + nonces into one
// key per direction. Every record is AES-256-GCM with a per-direction counter
// as the nonce (4 zero bytes + big-endian u64).

#include <array>
#include <optional>
#include <string_view>

#include "core/protocol.hpp"

namespace spanly::crypto {

using Key = std::array<uint8_t, 32>;

// The tablet's first bytes on a Wi-Fi connection.
constexpr std::string_view kMagic = "SPW1";
constexpr size_t kNonceSize = 16;
constexpr size_t kTagSize = 16;

struct Keys {
  Key send;
  Key receive;
};

void RandomBytes(uint8_t* out, size_t n);
Bytes Random(size_t n);

Key Hkdf(ByteView secret, ByteView salt, std::string_view info);

/// Session keys for the host (server) side.
Keys ServerKeys(ByteView secret, ByteView client_nonce, ByteView server_nonce);

/// The key for video datagrams (host to tablet) of one Wi-Fi session.
Key UdpKey(ByteView secret, ByteView client_nonce, ByteView server_nonce);

/// ciphertext || tag
Bytes Seal(ByteView plain, const Key& key, uint64_t counter);
std::optional<Bytes> Open(ByteView record, const Key& key, uint64_t counter);

}  // namespace spanly::crypto

#endif  // SRC_CORE_CRYPTO_HPP_
