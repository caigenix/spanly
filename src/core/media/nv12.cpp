// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// BGRA -> NV12, BT.601 limited range:
//   Y = (25 B + 129 G + 66 R + 128) >> 8 + 16
//   U = (112 B - 74 G - 38 R + 0x8080) >> 8
//   V = (-18 B - 94 G + 112 R + 0x8080) >> 8
// (U and V from the 2x2 block's average). Y's G weight doesn't fit a signed
// byte, so Y is multiplied in 16 bits (pmaddwd); U and V's weights do, so they
// use SSSE3's multiply-add of bytes. 16 pixels' Y and 8 blocks' U and V take a
// handful of instructions; the plain code computes exactly the same numbers,
// rounding included, for the edges and other CPUs.
#include "core/media/nv12.hpp"

#include <array>
#include <cstddef>
#include <cstring>
#include <vector>

#if defined(_M_X64) || defined(__x86_64__)
#include <tmmintrin.h>  // SSSE3, used only where the CPU has it (HasSsse3)
#ifdef _MSC_VER
#include <intrin.h>  // __cpuid
#endif
#define SPANLY_NV12_SSSE3
#if (defined(__GNUC__) || defined(__clang__)) && !defined(__SSSE3__)
#define SPANLY_TARGET_SSSE3 __attribute__((target("ssse3")))
#else
#define SPANLY_TARGET_SSSE3
#endif
#endif

namespace spanly
{

namespace
{

inline uint8_t Avg(uint8_t a, uint8_t b)
{
  return static_cast<uint8_t>((a + b + 1) >> 1);  // as _mm_avg_epu8
}

/// Bytes in a BGRA pixel.
constexpr size_t kPixel = 4;

/// BT.601's weights for B, G and R, in 1/256ths, and what is added: half a
/// step to round, black at 16, and grey (no colour) at 128.
struct Weights
{
  int b;
  int g;
  int r;
};
constexpr Weights kY{25, 129, 66};
constexpr Weights kU{112, -74, -38};
constexpr Weights kV{-18, -94, 112};
constexpr int kWeightBits = 8;
constexpr int kHalf = 1 << (kWeightBits - 1);
constexpr int kBlack = 16;
constexpr int kGrey = (128 << kWeightBits) + kHalf;

constexpr int Sum(const Weights& w, const uint8_t* p)
{
  return w.b * p[0] + w.g * p[1] + w.r * p[2];
}

inline uint8_t LumaOf(const uint8_t* p)
{
  return static_cast<uint8_t>(((Sum(kY, p) + kHalf) >> kWeightBits) + kBlack);
}

/// U and V of the block whose top pixels start at `a` and bottom at `b`.
inline void ChromaOf(const uint8_t* a, const uint8_t* b, uint8_t* uv)
{
  std::array<uint8_t, 3> m{};
  for (size_t c = 0; c < m.size(); ++c)
  {
    m[c] = Avg(Avg(a[c], b[c]), Avg(a[kPixel + c], b[kPixel + c]));
  }
  uv[0] = static_cast<uint8_t>((Sum(kU, m.data()) + kGrey) >> kWeightBits);
  uv[1] = static_cast<uint8_t>((Sum(kV, m.data()) + kGrey) >> kWeightBits);
}

/// Pixels [x0, w) of a pair of rows.
void RowsPlain(const uint8_t* r0, const uint8_t* r1, int x0, int w, uint8_t* y0,
               uint8_t* y1, uint8_t* uv)
{
  for (int x = x0; x < w; ++x)
  {
    y0[x] = LumaOf(r0 + static_cast<size_t>(x) * kPixel);
    y1[x] = LumaOf(r1 + static_cast<size_t>(x) * kPixel);
  }
  for (int x = x0 & ~1; x + 1 < w; x += 2)
  {
    ChromaOf(r0 + static_cast<size_t>(x) * kPixel,
             r1 + static_cast<size_t>(x) * kPixel, uv + x);
  }
}

#ifdef SPANLY_NV12_SSSE3
// (Helpers are functions, not lambdas: a lambda doesn't take on its enclosing
// function's target("ssse3") with GCC and Clang.)
inline __m128i Load(const uint8_t* p)
{
  return _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
}

/// Pixels done at a time, each row's 4 registers.
constexpr int kStep = 16;
constexpr int kHalfStep = kStep / 2;
/// Bytes in a register: 4 pixels.
constexpr size_t kRegister = sizeof(__m128i);

/// A row of weights for `pmaddubsw`, one register: B, G, R and nothing for A.
SPANLY_TARGET_SSSE3 inline __m128i ByteWeights(const Weights& w)
{
  auto b = static_cast<char>(w.b);
  auto g = static_cast<char>(w.g);
  auto r = static_cast<char>(w.r);
  return _mm_setr_epi8(b, g, r, 0, b, g, r, 0, b, g, r, 0, b, g, r, 0);
}

/// 4 pixels -> their 4 sums (32 bits each, rounded and shifted).
SPANLY_TARGET_SSSE3 inline __m128i Luma4(const uint8_t* p)
{
  constexpr auto kB = static_cast<int16_t>(kY.b);
  constexpr auto kG = static_cast<int16_t>(kY.g);
  constexpr auto kR = static_cast<int16_t>(kY.r);
  const __m128i weights = _mm_setr_epi16(kB, kG, kR, 0, kB, kG, kR, 0);
  const __m128i zero = _mm_setzero_si128();
  __m128i px = Load(p);
  __m128i lo = _mm_madd_epi16(_mm_unpacklo_epi8(px, zero), weights);
  __m128i hi = _mm_madd_epi16(_mm_unpackhi_epi8(px, zero), weights);
  return _mm_srli_epi32(
      _mm_add_epi32(_mm_hadd_epi32(lo, hi), _mm_set1_epi32(kHalf)),
      kWeightBits);
}

/// Y of 16 pixels.
SPANLY_TARGET_SSSE3 inline void Luma16(const uint8_t* p, uint8_t* y)
{
  const __m128i offset = _mm_set1_epi16(kBlack);
  __m128i lo =
      _mm_add_epi16(_mm_packs_epi32(Luma4(p), Luma4(p + kRegister)), offset);
  __m128i hi = _mm_add_epi16(
      _mm_packs_epi32(Luma4(p + 2 * kRegister), Luma4(p + 3 * kRegister)),
      offset);
  _mm_storeu_si128(reinterpret_cast<__m128i*>(y), _mm_packus_epi16(lo, hi));
}

/// U and V of 4 blocks (8 pixels of each row), interleaved.
SPANLY_TARGET_SSSE3 inline void Chroma8(const uint8_t* a, const uint8_t* b,
                                        uint8_t* uv)
{
  __m128i m0 = _mm_avg_epu8(Load(a), Load(b));  // pixels 0-3
  __m128i m1 = _mm_avg_epu8(Load(a + kRegister), Load(b + kRegister));  // 4-7
  // Even and odd pixels side by side, then averaged: one per block.
  __m128 f0 = _mm_castsi128_ps(m0);
  __m128 f1 = _mm_castsi128_ps(m1);
  __m128i even =
      _mm_castps_si128(_mm_shuffle_ps(f0, f1, _MM_SHUFFLE(2, 0, 2, 0)));
  __m128i odd =
      _mm_castps_si128(_mm_shuffle_ps(f0, f1, _MM_SHUFFLE(3, 1, 3, 1)));
  __m128i block = _mm_avg_epu8(even, odd);
  __m128i sums = _mm_hadd_epi16(_mm_maddubs_epi16(block, ByteWeights(kU)),
                                _mm_maddubs_epi16(block, ByteWeights(kV)));
  // (sum + kGrey) >> 8 in unsigned 16 bits: U0-U3, V0-V3.
  const __m128i bias = _mm_set1_epi16(static_cast<int16_t>(kGrey));
  sums = _mm_srli_epi16(_mm_add_epi16(sums, bias), kWeightBits);
  __m128i bytes = _mm_packus_epi16(sums, sums);
  // U0, V0, U1, V1, ...: where each byte comes from (-1: nowhere).
  const __m128i interleave =
      _mm_setr_epi8(0, 4, 1, 5, 2, 6, 3, 7, -1, -1, -1, -1, -1, -1, -1, -1);
  _mm_storel_epi64(reinterpret_cast<__m128i*>(uv),
                   _mm_shuffle_epi8(bytes, interleave));
}

SPANLY_TARGET_SSSE3 void RowsSimd(const uint8_t* r0, const uint8_t* r1, int w,
                                  uint8_t* y0, uint8_t* y1, uint8_t* uv)
{
  int x = 0;
  for (; x + kStep <= w; x += kStep)
  {
    Luma16(r0 + static_cast<size_t>(x) * kPixel, y0 + x);
    Luma16(r1 + static_cast<size_t>(x) * kPixel, y1 + x);
    Chroma8(r0 + static_cast<size_t>(x) * kPixel,
            r1 + static_cast<size_t>(x) * kPixel, uv + x);
    Chroma8(r0 + static_cast<size_t>(x + kHalfStep) * kPixel,
            r1 + static_cast<size_t>(x + kHalfStep) * kPixel,
            uv + x + kHalfStep);
  }
  RowsPlain(r0, r1, x, w, y0, y1, uv);
}
#endif

using RowsFn = void (*)(const uint8_t*, const uint8_t*, int, uint8_t*, uint8_t*,
                        uint8_t*);

void RowsPlainAll(const uint8_t* r0, const uint8_t* r1, int w, uint8_t* y0,
                  uint8_t* y1, uint8_t* uv)
{
  RowsPlain(r0, r1, 0, w, y0, y1, uv);
}

void Convert(const uint8_t* src, int sw, int sh, int pitch, int w, int h,
             Nv12Rows& gathered, Bytes& out, RowsFn rows)
{
  out.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 3 / 2);
  if (w <= 0 || h <= 0 || sw <= 0 || sh <= 0)
  {
    return;
  }
  uint8_t* y_plane = out.data();
  uint8_t* uv_plane =
      out.data() + static_cast<size_t>(w) * static_cast<size_t>(h);
  // Scaled: each output row is gathered first (nearest neighbour), then
  // converted like an unscaled one.
  bool scaled = sw != w;
  std::vector<uint32_t>& xmap = gathered.columns;
  auto& [row0, row1] = gathered.pixels;
  if (scaled)
  {
    xmap.resize(static_cast<size_t>(w));
    for (int x = 0; x < w; ++x)
    {
      xmap[static_cast<size_t>(x)] =
          static_cast<uint32_t>(static_cast<int64_t>(x) * sw / w);
    }
    row0.resize(static_cast<size_t>(w));
    row1.resize(static_cast<size_t>(w));
  }
  auto source_row = [&](int y, std::vector<uint32_t>& buf) -> const uint8_t* {
    const uint8_t* r =
        src + static_cast<size_t>(static_cast<int64_t>(y) * sh / h) *
                  static_cast<size_t>(pitch);
    if (!scaled)
    {
      return r;
    }
    for (int x = 0; x < w; ++x)
    {
      std::memcpy(
          &buf[static_cast<size_t>(x)],
          r + static_cast<size_t>(xmap[static_cast<size_t>(x)]) * kPixel,
          kPixel);
    }
    return reinterpret_cast<const uint8_t*>(buf.data());
  };
  for (int y = 0; y + 1 < h; y += 2)
  {
    const uint8_t* r0 = source_row(y, row0);
    const uint8_t* r1 = source_row(y + 1, row1);
    rows(r0, r1, w, y_plane + static_cast<size_t>(y) * static_cast<size_t>(w),
         y_plane + static_cast<size_t>(y + 1) * static_cast<size_t>(w),
         uv_plane + static_cast<size_t>(y / 2) * static_cast<size_t>(w));
  }
}

#ifdef SPANLY_NV12_SSSE3
/// Some 64-bit CPUs Windows 10 runs on have no SSSE3 (AMD's Phenom II and
/// Athlon II): they get the plain code.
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
#endif

}  // namespace

// cppcheck-suppress unusedFunction ; Windows' capture calls it
bool BgraToNv12UsesSimd()
{
#ifdef SPANLY_NV12_SSSE3
  static const bool kHas = HasSsse3();
  return kHas;
#else
  return false;  // ARM64 and 32-bit x86: the plain code
#endif
}

void BgraToNv12(const uint8_t* src, int sw, int sh, int pitch, int w, int h,
                Nv12Rows& rows, Bytes& out)
{
#ifdef SPANLY_NV12_SSSE3
  if (BgraToNv12UsesSimd())
  {
    Convert(src, sw, sh, pitch, w, h, rows, out, RowsSimd);
    return;
  }
#endif
  Convert(src, sw, sh, pitch, w, h, rows, out, RowsPlainAll);
}

void BgraToNv12Plain(const uint8_t* src, int sw, int sh, int pitch, int w,
                     int h, Nv12Rows& rows, Bytes& out)
{
  Convert(src, sw, sh, pitch, w, h, rows, out, RowsPlainAll);
}

}  // namespace spanly
