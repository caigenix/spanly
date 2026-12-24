// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_SECURITY_RECORDS_HPP_
#define CORE_SECURITY_RECORDS_HPP_
// Encrypted Wi-Fi records (PROTOCOL.md, "Wi-Fi"): length u32 BE +
// AES-256-GCM(ciphertext || tag), with a per-direction counter as the nonce.
// Kept apart from the socket code so it can be tested and fuzzed on its own.

#include "core/security/crypto.hpp"

namespace spanly {

/// Seals messages into records, one direction.
class RecordSealer {
 public:
  explicit RecordSealer(const crypto::Key& key) : aead_(key) {}
  /// Appends `plain` to `out` as one record (`plain` must not be in `out`).
  void SealTo(Buffer& out, ByteView plain);
  /// Each message in `messages` (back to back, as EncodeTo writes them) as a
  /// record of its own, appended to `out`.
  void SealMessages(Buffer& out, ByteView messages);
  /// One record in new memory (the tests, playing the device).
  Bytes Seal(ByteView plain);

 private:
  crypto::Aead aead_;
  uint64_t counter_ = 0;
};

/// Opens records from a byte stream, one direction.
class RecordOpener {
 public:
  explicit RecordOpener(const crypto::Key& key) : aead_(key) {}
  /// Opens every complete record at the front of `raw` (and removes it),
  /// passing the plaintext to `out`. Each record is decrypted where it lies,
  /// with the key set up once, so this allocates nothing beyond what `out`
  /// takes. False if a record is too long or fails authentication: the
  /// connection is bad.
  bool Open(Bytes& raw, Reader& out);
  /// Whether a record has opened: the other end knows the secret.
  bool Proven() const { return counter_ > 0; }

 private:
  crypto::Aead aead_;
  uint64_t counter_ = 0;
};

}  // namespace spanly

#endif  // CORE_SECURITY_RECORDS_HPP_
