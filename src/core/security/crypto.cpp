// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/crypto.hpp"

#include <mbedtls/ecdh.h>
#include <mbedtls/ecp.h>
#include <mbedtls/gcm.h>
#include <mbedtls/hkdf.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#include <windows.h>
// (after windows.h, which defines the types it uses)
#include <bcrypt.h>
#else
#include <unistd.h>
#ifdef __APPLE__
#include <sys/random.h>
#endif
#endif

namespace spanly::crypto {

void RandomBytes(uint8_t* out, size_t n) {
#ifdef _WIN32
  if (BCryptGenRandom(nullptr, out, static_cast<ULONG>(n),
                      BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
    throw std::runtime_error("BCryptGenRandom failed");
  }
#else
  while (n > 0) {
    size_t chunk = n < 256 ? n : 256;  // getentropy's limit
    if (getentropy(out, chunk) != 0)
      throw std::runtime_error("getentropy failed");
    out += chunk;
    n -= chunk;
  }
#endif
}

Bytes Random(size_t n) {
  Bytes b(n);
  RandomBytes(b.data(), n);
  return b;
}

Key Hkdf(ByteView secret, ByteView salt, std::string_view info) {
  Key k{};
  mbedtls_hkdf(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), salt.data(),
               salt.size(), secret.data(), secret.size(),
               reinterpret_cast<const unsigned char*>(info.data()), info.size(),
               k.data(), k.size());
  return k;
}

Keys ServerKeys(ByteView secret, ByteView client_nonce, ByteView server_nonce) {
  Bytes salt(client_nonce.begin(), client_nonce.end());
  salt.insert(salt.end(), server_nonce.begin(), server_nonce.end());
  return {Hkdf(secret, salt, "spanly s2c"), Hkdf(secret, salt, "spanly c2s")};
}

Keys ClientKeys(ByteView secret, ByteView client_nonce, ByteView server_nonce) {
  Keys k = ServerKeys(secret, client_nonce, server_nonce);
  return {k.receive, k.send};
}

Key UdpKey(ByteView secret, ByteView client_nonce, ByteView server_nonce) {
  Bytes salt(client_nonce.begin(), client_nonce.end());
  salt.insert(salt.end(), server_nonce.begin(), server_nonce.end());
  return Hkdf(secret, salt, "spanly udp s2c");
}

Key UdpInputKey(ByteView secret, ByteView client_nonce, ByteView server_nonce) {
  Bytes salt(client_nonce.begin(), client_nonce.end());
  salt.insert(salt.end(), server_nonce.begin(), server_nonce.end());
  return Hkdf(secret, salt, "spanly udp c2s");
}

namespace {

std::array<uint8_t, 12> Nonce(uint64_t counter) {
  std::array<uint8_t, 12> n{};
  for (unsigned i = 0; i < 8; ++i)
    n[4 + i] = static_cast<uint8_t>(counter >> (56U - 8U * i));
  return n;
}

struct Gcm {
  mbedtls_gcm_context ctx{};
  explicit Gcm(const Key& key) {
    mbedtls_gcm_init(&ctx);
    mbedtls_gcm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, key.data(), 256);
  }
  Gcm(const Gcm&) = delete;
  Gcm& operator=(const Gcm&) = delete;
  ~Gcm() { mbedtls_gcm_free(&ctx); }
};

}  // namespace

struct Aead::State {
  explicit State(const Key& key) : gcm(key) {}
  Gcm gcm;
};

Aead::Aead(const Key& key) : s_(std::make_unique<State>(key)) {}
Aead::Aead(Aead&&) noexcept = default;
Aead& Aead::operator=(Aead&&) noexcept = default;
Aead::~Aead() = default;

void Aead::Seal(const uint8_t* in, size_t n, uint8_t* out, uint64_t counter) {
  auto iv = Nonce(counter);
  mbedtls_gcm_crypt_and_tag(&s_->gcm.ctx, MBEDTLS_GCM_ENCRYPT, n, iv.data(),
                            iv.size(), nullptr, 0, in, out, kTagSize, out + n);
}

bool Aead::Open(const uint8_t* in, size_t n, uint8_t* out, uint64_t counter) {
  auto iv = Nonce(counter);
  return mbedtls_gcm_auth_decrypt(&s_->gcm.ctx, n, iv.data(), iv.size(),
                                  nullptr, 0, in + n, kTagSize, in, out) == 0;
}

Bytes Seal(ByteView plain, const Key& key, uint64_t counter) {
  Gcm g(key);
  auto iv = Nonce(counter);
  Bytes out(plain.size() + kTagSize);
  mbedtls_gcm_crypt_and_tag(&g.ctx, MBEDTLS_GCM_ENCRYPT, plain.size(),
                            iv.data(), iv.size(), nullptr, 0, plain.data(),
                            out.data(), kTagSize, out.data() + plain.size());
  return out;
}

std::optional<Bytes> Open(ByteView record, const Key& key, uint64_t counter) {
  if (record.size() < kTagSize) return std::nullopt;
  size_t n = record.size() - kTagSize;
  Gcm g(key);
  auto iv = Nonce(counter);
  Bytes out(n);
  if (mbedtls_gcm_auth_decrypt(&g.ctx, n, iv.data(), iv.size(), nullptr, 0,
                               record.data() + n, kTagSize, record.data(),
                               out.data()) != 0) {
    return std::nullopt;
  }
  return out;
}

Bytes LengthPrefixedSha256(std::initializer_list<ByteView> parts) {
  mbedtls_sha256_context c;
  mbedtls_sha256_init(&c);
  mbedtls_sha256_starts(&c, 0);
  for (ByteView p : parts) {
    const std::array<uint8_t, 2> length{static_cast<uint8_t>(p.size() >> 8U),
                                        static_cast<uint8_t>(p.size())};
    mbedtls_sha256_update(&c, length.data(), length.size());
    mbedtls_sha256_update(&c, p.data(), p.size());
  }
  Bytes out(32);
  mbedtls_sha256_finish(&c, out.data());
  mbedtls_sha256_free(&c);
  return out;
}

Bytes Sha256(ByteView data) {
  Bytes out(32);
  mbedtls_sha256(data.data(), data.size(), out.data(), 0);
  return out;
}

// MARK: P-256

namespace {

int Rng(void* /*unused*/, unsigned char* out, size_t n) {
  RandomBytes(out, n);
  return 0;
}

// X.509 SubjectPublicKeyInfo of a P-256 key (id-ecPublicKey, prime256v1, as
// Java names the curve) up to its 65-byte uncompressed point.
constexpr std::array<uint8_t, 26> kSpkiPrefix = {
    0x30, 0x59, 0x30, 0x13, 0x06, 0x07, 0x2a, 0x86, 0x48,
    0xce, 0x3d, 0x02, 0x01, 0x06, 0x08, 0x2a, 0x86, 0x48,
    0xce, 0x3d, 0x03, 0x01, 0x07, 0x03, 0x42, 0x00};
constexpr size_t kPointSize = 65;

}  // namespace

struct EcKey::State {
  mbedtls_ecp_group group{};
  mbedtls_mpi d{};
  mbedtls_ecp_point q{};
  State() {
    mbedtls_ecp_group_init(&group);
    mbedtls_mpi_init(&d);
    mbedtls_ecp_point_init(&q);
    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1) != 0)
      throw std::runtime_error("P-256 unavailable");
  }
  ~State() {
    mbedtls_ecp_point_free(&q);
    mbedtls_mpi_free(&d);
    mbedtls_ecp_group_free(&group);
  }
  State(const State&) = delete;
  State& operator=(const State&) = delete;
};

EcKey::EcKey() : s_(std::make_unique<State>()) {
  if (mbedtls_ecp_gen_keypair(&s_->group, &s_->d, &s_->q, Rng, nullptr) != 0)
    throw std::runtime_error("could not make a P-256 key");
}
EcKey::EcKey(std::unique_ptr<State> s) : s_(std::move(s)) {}
EcKey::~EcKey() = default;
EcKey::EcKey(EcKey&&) noexcept = default;
EcKey& EcKey::operator=(EcKey&&) noexcept = default;

std::optional<EcKey> EcKey::FromPrivate(ByteView scalar) {
  auto s = std::make_unique<State>();
  if (mbedtls_mpi_read_binary(&s->d, scalar.data(), scalar.size()) != 0 ||
      mbedtls_ecp_check_privkey(&s->group, &s->d) != 0 ||
      mbedtls_ecp_mul(&s->group, &s->q, &s->d, &s->group.G, Rng, nullptr) !=
          0) {
    return std::nullopt;
  }
  return EcKey(std::move(s));
}

Bytes EcKey::PublicKey() const {
  Bytes out(kSpkiPrefix.begin(), kSpkiPrefix.end());
  std::array<uint8_t, kPointSize> point{};
  size_t n = 0;
  mbedtls_ecp_point_write_binary(&s_->group, &s_->q,
                                 MBEDTLS_ECP_PF_UNCOMPRESSED, &n, point.data(),
                                 point.size());
  out.insert(out.end(), point.begin(), point.begin() + n);
  return out;
}

std::optional<Bytes> EcKey::Agree(ByteView peer) const {
  if (peer.size() != kSpkiPrefix.size() + kPointSize ||
      !std::equal(kSpkiPrefix.begin(), kSpkiPrefix.end(), peer.begin())) {
    return std::nullopt;
  }
  mbedtls_ecp_point q;
  mbedtls_mpi z;
  mbedtls_ecp_point_init(&q);
  mbedtls_mpi_init(&z);
  std::optional<Bytes> out;
  if (mbedtls_ecp_point_read_binary(
          &s_->group, &q, peer.data() + kSpkiPrefix.size(), kPointSize) == 0 &&
      mbedtls_ecp_check_pubkey(&s_->group, &q) == 0 &&
      mbedtls_ecdh_compute_shared(&s_->group, &z, &q, &s_->d, Rng, nullptr) ==
          0) {
    Bytes shared(32);
    if (mbedtls_mpi_write_binary(&z, shared.data(), shared.size()) == 0)
      out = std::move(shared);
  }
  mbedtls_mpi_free(&z);
  mbedtls_ecp_point_free(&q);
  return out;
}

bool VerifySignature(ByteView public_key, ByteView message,
                     ByteView signature) {
  // Only P-256 (the prefix names the curve), as `openssl ec -pubout` writes it.
  if (public_key.size() != kSpkiPrefix.size() + kPointSize ||
      !std::equal(kSpkiPrefix.begin(), kSpkiPrefix.end(), public_key.begin())) {
    return false;
  }
  Bytes hash = Sha256(message);
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  int parsed =
      mbedtls_pk_parse_public_key(&pk, public_key.data(), public_key.size());
  bool good =
      parsed == 0 &&
      mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash.data(), hash.size(),
                        signature.data(), signature.size()) == 0;
  mbedtls_pk_free(&pk);
  return good;
}

}  // namespace spanly::crypto
