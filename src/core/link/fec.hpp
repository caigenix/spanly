// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_FEC_HPP_
#define CORE_LINK_FEC_HPP_
// Forward error correction for video over UDP (PROTOCOL.md, "Error
// correction"): with each block of a message's datagrams the host sends parity
// datagrams, so the device rebuilds lost ones without asking for anything.
//
// The code is a systematic Reed-Solomon erasure code over GF(2^8) (polynomial
// 0x11D) with a Cauchy matrix: parity j of a block with k data shards is
// the sum over i of Coefficient(k, j, i) * shard i, with Coefficient(k, j, i)
// = 1 / (i XOR (k + j)). Every square part of a Cauchy matrix can be inverted,
// so any k of a block's k + m shards give back its data. The Android and iOS
// apps carry the same code (Fec.kt, Fec.swift); tests check all three against
// the same bytes.

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>

namespace spanly::fec
{

/// Most data shards in one block: a block's parity is reckoned against every
/// one of its data shards, so smaller blocks cost less to encode.
constexpr size_t kMaxBlockData = 64;
/// Parity shards per data shard when the link loses little, and the most
/// they rise to while it loses more (FecOverhead).
constexpr double kBaseOverhead = 0.15;
constexpr double kMaxOverhead = 0.5;
/// The most parity shards one block gets (kMaxBlockData at kMaxOverhead).
constexpr size_t kMaxParity = 32;
/// FecOverhead: up this much per lost frame, down kCalmDrop per kCalmStep
/// without one.
constexpr double kLossStep = 0.1;
constexpr double kCalmDrop = 0.025;
constexpr std::chrono::seconds kCalmStep{2};

uint8_t Mul(uint8_t a, uint8_t b);
/// `a` must not be 0.
uint8_t Inv(uint8_t a);
/// Parity `j`'s coefficient for data shard `i` of a block with `k` data
/// shards (k + j < 256).
uint8_t Coefficient(size_t k, size_t j, size_t i);
/// dst[n] ^= c * src[n], for every n.
void MulAdd(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c);
/// dst = c*src: starts a parity shard without clearing it first.
void MulTo(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c);

/// The vector instructions MulAdd and MulTo use: 16 or 32 bytes at a time,
/// each byte's two halves looked up in 16-entry tables (PSHUFB, TBL).
enum class Simd : uint8_t
{
  kNone,
  kSsse3,
  kAvx2,
  kNeon
};
/// The best this CPU has, found once.
Simd BestSimd();
/// Whether this CPU can run `simd` (kNone: always).
bool Supported(Simd simd);
/// MulAdd (`add`) or MulTo with the given instructions, which must be
/// Supported: for tests and benchmarks.
void MulRegion(Simd simd, uint8_t* dst, const uint8_t* src, size_t n, uint8_t c,
               bool add);

/// How a message of `length` bytes is cut into `shard`-byte data shards, and
/// those into blocks of at most kMaxBlockData, as even as they come.
struct Layout
{
  Layout(size_t frame_length, size_t shard_length);
  size_t length = 0;
  size_t shard = 0;
  size_t shards = 0;  // data shards in all
  size_t blocks = 0;
  /// The first data shard of block `b`, and how many it has.
  size_t BlockStart(size_t b) const;
  size_t BlockData(size_t b) const;
  /// Bytes of data shard `g` (the last one may be short).
  size_t ShardLength(size_t g) const;
  /// Bytes of each parity shard of block `b`: its longest data shard.
  size_t ParityLength(size_t b) const { return ShardLength(BlockStart(b)); }
};

/// Parity shards for a block of `k` data shards at `overhead`: at least one,
/// at most kMaxParity.
size_t ParityCount(size_t k, double overhead);

/// Rebuilds a block's lost data shards. `shards` holds the block's k data
/// shards then its m parity shards, each `length` bytes (short data shards
/// padded with zeros); `present` says which arrived. The lost data shards are
/// written in place; the parity shards used are overwritten. False if fewer
/// than k shards arrived.
bool Recover(std::span<uint8_t* const> shards, std::span<const bool> present,
             size_t k, size_t length);

/// How much parity to send: kBaseOverhead, raised each time the device says a
/// frame was lost anyway (KEYFRAME_REQUEST), and back down a step every 2
/// seconds without one. One thread at a time.
class FecOverhead
{
 public:
  using Clock = std::chrono::steady_clock;
  void OnLoss(Clock::time_point now);
  double Current(Clock::time_point now);

 private:
  double overhead_ = kBaseOverhead;
  Clock::time_point since_;
};

}  // namespace spanly::fec

#endif  // CORE_LINK_FEC_HPP_
