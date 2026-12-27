// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_MEDIA_NV12_HPP_
#define CORE_MEDIA_NV12_HPP_
// A captured picture (BGRA) to what video encoders take (NV12), on the CPU:
// for software encoding, when the GPU doesn't do it (Windows' CPU path).

#include <array>
#include <cstdint>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly {

/// The rows a conversion that scales gathers its pixels in: its caller keeps
/// them for the next picture, whose conversion then allocates nothing.
struct Nv12Rows {
  std::vector<uint32_t> columns;  // each output pixel's in the picture
  std::array<std::vector<uint32_t>, 2> pixels;
};

/// BGRA (bytes B, G, R, A) of sw x sh, rows `pitch` bytes apart, to NV12 at
/// w x h (even; nearest-neighbour scaled): BT.601 limited range, the colour
/// of each 2x2 block averaged. SIMD (SSSE3) where the CPU has it.
void BgraToNv12(const uint8_t* src, int sw, int sh, int pitch, int w, int h,
                Nv12Rows& rows, Bytes& out);

/// Whether BgraToNv12 uses SIMD on this CPU (checked once).
bool BgraToNv12UsesSimd();

/// The same without SIMD: what BgraToNv12 must match byte for byte (tests).
void BgraToNv12Plain(const uint8_t* src, int sw, int sh, int pitch, int w,
                     int h, Nv12Rows& rows, Bytes& out);

}  // namespace spanly

#endif  // CORE_MEDIA_NV12_HPP_
