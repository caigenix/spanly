// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/fec.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

// Parity is a multiply-add of whole shards by a constant: with c fixed, c * v
// = c * (v & 15) ^ c * (v >> 4 << 4), two lookups in 16-entry tables that
// PSHUFB (x86) and TBL (ARM) do for 16 or 32 bytes at once. The plain code
// does the same sums, for the last few bytes and CPUs without them.
#if defined(_M_X64) || defined(__x86_64__)
#include <immintrin.h>  // used only where the CPU has it (Detect)
#ifdef _MSC_VER
#include <intrin.h>  // __cpuid, _xgetbv
#endif
#define SPANLY_FEC_X86
#if defined(__GNUC__) || defined(__clang__)
#define SPANLY_TARGET_SSSE3 __attribute__((target("ssse3")))
#define SPANLY_TARGET_AVX2 __attribute__((target("avx2")))
#else
#define SPANLY_TARGET_SSSE3
#define SPANLY_TARGET_AVX2
#endif
#elif defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>  // every 64-bit ARM CPU has NEON
#define SPANLY_FEC_NEON
#endif

namespace spanly::fec
{
namespace
{

/// GF(2^8): its elements, the powers of 2 that run through all but 0, and the
/// polynomial it is reduced by.
constexpr size_t kElements = 256;
constexpr size_t kPowers = kElements - 1;
constexpr unsigned kPolynomial = 0x11D;
/// The values of half a byte, and the bits that hold its low half.
constexpr unsigned kHalves = 16;
constexpr uint8_t kLowHalf = kHalves - 1;

struct Tables
{
  /// Twice over, so that the sum of two logs is a place in it.
  std::array<uint8_t, 2 * kElements> exp{};
  std::array<uint8_t, kElements> log{};
  /// mul[a][b] = a * b: one lookup per byte when making parity.
  std::array<std::array<uint8_t, kElements>, kElements> mul{};
  /// c * v for v's low and high half: low[c][v & 15] ^ high[c][v >> 4].
  std::array<std::array<uint8_t, kHalves>, kElements> low{};
  std::array<std::array<uint8_t, kHalves>, kElements> high{};
  Tables()
  {
    unsigned x = 1;
    for (unsigned i = 0; i < kPowers; ++i)
    {
      exp[i] = static_cast<uint8_t>(x);
      exp[i + kPowers] = static_cast<uint8_t>(x);
      log[x] = static_cast<uint8_t>(i);
      x <<= 1U;
      if (x >= kElements)
      {
        x ^= kPolynomial;
      }
    }
    for (unsigned a = 1; a < kElements; ++a)
    {
      for (unsigned b = 1; b < kElements; ++b)
      {
        mul[a][b] = exp[log[a] + log[b]];
      }
    }
    for (size_t c = 0; c < kElements; ++c)
    {
      for (size_t v = 0; v < kHalves; ++v)
      {
        low[c][v] = mul[c][v];
        high[c][v] = mul[c][v * kHalves];
      }
    }
  }
};

const Tables& T()
{
  static const Tables kTables;
  return kTables;
}

/// How many of the first bytes a vector kernel did; the plain code does the
/// rest.
using Region = size_t (*)(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c,
                          bool add);

size_t RegionNone(uint8_t* /*dst*/, const uint8_t* /*src*/, size_t /*n*/,
                  uint8_t /*c*/, bool /*add*/)
{
  return 0;
}

#ifdef SPANLY_FEC_X86
SPANLY_TARGET_SSSE3
size_t RegionSsse3(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c,
                   bool add)
{
  const Tables& t = T();
  const __m128i lo =
      _mm_loadu_si128(reinterpret_cast<const __m128i*>(t.low[c].data()));
  const __m128i hi =
      _mm_loadu_si128(reinterpret_cast<const __m128i*>(t.high[c].data()));
  const __m128i mask = _mm_set1_epi8(kLowHalf);
  size_t x = 0;
  for (; x + sizeof(__m128i) <= n; x += sizeof(__m128i))
  {
    const __m128i v =
        _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + x));
    __m128i p = _mm_xor_si128(
        _mm_shuffle_epi8(lo, _mm_and_si128(v, mask)),
        _mm_shuffle_epi8(hi, _mm_and_si128(_mm_srli_epi64(v, 4), mask)));
    auto* out = reinterpret_cast<__m128i*>(dst + x);
    if (add)
    {
      p = _mm_xor_si128(p, _mm_loadu_si128(out));
    }
    _mm_storeu_si128(out, p);
  }
  return x;
}

SPANLY_TARGET_AVX2
size_t RegionAvx2(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c,
                  bool add)
{
  const Tables& t = T();
  // The same 16-entry table in both lanes: VPSHUFB looks up within a lane.
  const __m256i lo = _mm256_broadcastsi128_si256(
      _mm_loadu_si128(reinterpret_cast<const __m128i*>(t.low[c].data())));
  const __m256i hi = _mm256_broadcastsi128_si256(
      _mm_loadu_si128(reinterpret_cast<const __m128i*>(t.high[c].data())));
  const __m256i mask = _mm256_set1_epi8(kLowHalf);
  size_t x = 0;
  for (; x + sizeof(__m256i) <= n; x += sizeof(__m256i))
  {
    const __m256i v =
        _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + x));
    __m256i p = _mm256_xor_si256(
        _mm256_shuffle_epi8(lo, _mm256_and_si256(v, mask)),
        _mm256_shuffle_epi8(hi,
                            _mm256_and_si256(_mm256_srli_epi64(v, 4), mask)));
    auto* out = reinterpret_cast<__m256i*>(dst + x);
    if (add)
    {
      p = _mm256_xor_si256(p, _mm256_loadu_si256(out));
    }
    _mm256_storeu_si256(out, p);
  }
  return x;
}

bool HasSsse3()
{
#ifdef _MSC_VER
  std::array<int, 4> regs{};
  __cpuid(regs.data(), 1);
  return (regs[2] & (1 << 9)) != 0;  // ECX bit 9
#else
  return __builtin_cpu_supports("ssse3");
#endif
}

/// AVX2, and an OS that saves the YMM registers.
bool HasAvx2()
{
#ifdef _MSC_VER
  std::array<int, 4> regs{};
  __cpuid(regs.data(), 1);
  const int os_saves = (1 << 27) | (1 << 28);  // OSXSAVE, AVX
  if ((regs[2] & os_saves) != os_saves || (_xgetbv(0) & 6U) != 6U)
  {
    return false;
  }
  __cpuidex(regs.data(), 7, 0);
  return (regs[1] & (1 << 5)) != 0;  // EBX bit 5
#else
  return __builtin_cpu_supports("avx2");  // checks the OS as well
#endif
}
#endif

#ifdef SPANLY_FEC_NEON
size_t RegionNeon(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c,
                  bool add)
{
  const Tables& t = T();
  const uint8x16_t lo = vld1q_u8(t.low[c].data());
  const uint8x16_t hi = vld1q_u8(t.high[c].data());
  const uint8x16_t mask = vdupq_n_u8(kLowHalf);
  size_t x = 0;
  for (; x + sizeof(uint8x16_t) <= n; x += sizeof(uint8x16_t))
  {
    const uint8x16_t v = vld1q_u8(src + x);
    uint8x16_t p = veorq_u8(vqtbl1q_u8(lo, vandq_u8(v, mask)),
                            vqtbl1q_u8(hi, vshrq_n_u8(v, 4)));
    if (add)
    {
      p = veorq_u8(p, vld1q_u8(dst + x));
    }
    vst1q_u8(dst + x, p);
  }
  return x;
}
#endif

Simd Detect()
{
#ifdef SPANLY_FEC_X86
  if (HasAvx2())
  {
    return Simd::kAvx2;
  }
  if (HasSsse3())
  {
    return Simd::kSsse3;
  }
#endif
#ifdef SPANLY_FEC_NEON
  return Simd::kNeon;
#else
  return Simd::kNone;
#endif
}

Region RegionFor(Simd simd)
{
#ifdef SPANLY_FEC_X86
  if (simd == Simd::kAvx2)
  {
    return RegionAvx2;
  }
  if (simd == Simd::kSsse3)
  {
    return RegionSsse3;
  }
#endif
#ifdef SPANLY_FEC_NEON
  if (simd == Simd::kNeon)
  {
    return RegionNeon;
  }
#endif
  return RegionNone;
}

}  // namespace

Simd BestSimd()
{
  static const Simd kBest = Detect();
  return kBest;
}

bool Supported(Simd simd)
{
  Simd best = BestSimd();
  switch (simd)
  {
    case Simd::kNone:
      return true;
    case Simd::kSsse3:
      return best == Simd::kSsse3 || best == Simd::kAvx2;
    case Simd::kAvx2:
    case Simd::kNeon:
      return best == simd;
  }
  return false;
}

void MulRegion(Simd simd, uint8_t* dst, const uint8_t* src, size_t n, uint8_t c,
               bool add)
{
  if (c == 0)
  {
    if (!add)
    {
      std::fill_n(dst, n, uint8_t{0});
    }
    return;
  }
  size_t x = RegionFor(simd)(dst, src, n, c, add);
  const auto& row = T().mul[c];
  for (; x < n; ++x)
  {
    const uint8_t v = row[src[x]];
    dst[x] = add ? static_cast<uint8_t>(dst[x] ^ v) : v;
  }
}

uint8_t Mul(uint8_t a, uint8_t b)
{
  return T().mul[a][b];
}

uint8_t Inv(uint8_t a)
{
  const Tables& t = T();
  return t.exp[kPowers - t.log[a]];
}

uint8_t Coefficient(size_t k, size_t j, size_t i)
{
  return Inv(static_cast<uint8_t>(i ^ (k + j)));
}

void MulAdd(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c)
{
  MulRegion(BestSimd(), dst, src, n, c, true);
}

void MulTo(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c)
{
  MulRegion(BestSimd(), dst, src, n, c, false);
}

Layout::Layout(size_t frame_length, size_t shard_length)
    : length(frame_length),
      shard(shard_length),
      shards(std::max<size_t>(1, (length + shard - 1) / shard)),
      blocks((shards + kMaxBlockData - 1) / kMaxBlockData)
{}

size_t Layout::BlockStart(size_t b) const
{
  size_t base = shards / blocks;
  size_t extra = shards % blocks;
  return (b * base) + std::min(b, extra);
}

size_t Layout::BlockData(size_t b) const
{
  size_t base = shards / blocks;
  size_t extra = shards % blocks;
  return base + (b < extra ? 1 : 0);
}

size_t Layout::ShardLength(size_t g) const
{
  size_t off = g * shard;
  return off >= length ? 0 : std::min(shard, length - off);
}

size_t ParityCount(size_t k, double overhead)
{
  // Keeps 20 * 0.15 at 3, not 4 from rounding.
  constexpr double kRounding = 1e-9;
  auto m = static_cast<size_t>(
      std::ceil((static_cast<double>(k) * overhead) - kRounding));
  return std::clamp<size_t>(m, 1, std::min(kMaxParity, kElements - k));
}

bool Recover(std::span<uint8_t* const> shards, std::span<const bool> present,
             size_t k, size_t length)
{
  size_t m = shards.size() - k;
  std::array<uint8_t, kMaxBlockData> lost{};
  std::array<uint8_t, kMaxBlockData> used{};
  size_t e = 0;
  for (size_t i = 0; i < k; ++i)
  {
    if (!present[i])
    {
      lost[e++] = static_cast<uint8_t>(i);
    }
  }
  if (e == 0)
  {
    return true;
  }
  size_t found = 0;
  for (size_t j = 0; j < m && found < e; ++j)
  {
    if (present[k + j])
    {
      used[found++] = static_cast<uint8_t>(j);
    }
  }
  if (found < e)
  {
    return false;
  }

  // What each parity used holds of the lost shards alone: take out the rest.
  for (size_t r = 0; r < e; ++r)
  {
    uint8_t* s = shards[k + used[r]];
    for (size_t i = 0; i < k; ++i)
    {
      if (present[i])
      {
        MulAdd(s, shards[i], length, Coefficient(k, used[r], i));
      }
    }
  }

  // Invert the e x e part of the matrix that maps lost shards to those sums.
  std::array<std::array<uint8_t, 2 * kMaxBlockData>, kMaxBlockData> a{};
  for (size_t r = 0; r < e; ++r)
  {
    for (size_t c = 0; c < e; ++c)
    {
      a[r][c] = Coefficient(k, used[r], lost[c]);
      a[r][e + c] = r == c ? 1 : 0;
    }
  }
  for (size_t c = 0; c < e; ++c)
  {
    size_t p = c;
    while (p < e && a[p][c] == 0)
    {
      ++p;
    }
    if (p == e)
    {
      return false;  // can't happen: Cauchy parts invert
    }
    if (p != c)
    {
      for (size_t x = 0; x < 2 * e; ++x)
      {
        std::swap(a[p][x], a[c][x]);
      }
    }
    uint8_t inv = Inv(a[c][c]);
    for (size_t x = 0; x < 2 * e; ++x)
    {
      a[c][x] = Mul(a[c][x], inv);
    }
    for (size_t r = 0; r < e; ++r)
    {
      uint8_t f = a[r][c];
      if (r == c || f == 0)
      {
        continue;
      }
      for (size_t x = 0; x < 2 * e; ++x)
      {
        a[r][x] ^= Mul(f, a[c][x]);
      }
    }
  }

  for (size_t r = 0; r < e; ++r)
  {
    uint8_t* d = shards[lost[r]];
    std::fill_n(d, length, uint8_t{0});
    for (size_t c = 0; c < e; ++c)
    {
      MulAdd(d, shards[k + used[c]], length, a[r][e + c]);
    }
  }
  return true;
}

void FecOverhead::OnLoss(Clock::time_point now)
{
  Current(now);
  overhead_ = std::min(kMaxOverhead, overhead_ + kLossStep);
  since_ = now;
}

double FecOverhead::Current(Clock::time_point now)
{
  if (overhead_ <= kBaseOverhead)
  {
    since_ = now;
    return overhead_;
  }
  auto steps = (now - since_) / kCalmStep;
  if (steps > 0)
  {
    overhead_ = std::max(kBaseOverhead,
                         overhead_ - (kCalmDrop * static_cast<double>(steps)));
    since_ += steps * kCalmStep;
  }
  return overhead_;
}

}  // namespace spanly::fec
