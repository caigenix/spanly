// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// BGRA -> NV12 (core/media/nv12.hpp): the SIMD code against the plain one, byte
// for byte, and the colours themselves.
#include "core/media/nv12.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <random>
#include <vector>

namespace spanly
{
namespace
{

std::vector<uint8_t> Noise(int h, int pitch, uint32_t seed)
{
  std::vector<uint8_t> px(static_cast<size_t>(pitch) * static_cast<size_t>(h));
  std::mt19937 rng(seed);
  std::ranges::generate(px, [&] { return static_cast<uint8_t>(rng()); });
  return px;
}

struct Case
{
  int sw;
  int sh;
  int w;
  int h;
};

TEST(Nv12Test, SimdMatchesPlain)
{
  // Same size (widths with and without a 16-pixel tail), scaled down and up.
  const auto cases = std::to_array<Case>({{64, 32, 64, 32},
                                          {70, 18, 70, 18},
                                          {2, 2, 2, 2},
                                          {2560, 16, 2304, 16},
                                          {1920, 1080, 1280, 720},
                                          {100, 60, 160, 96}});
  uint32_t seed = 1;
  for (const auto& c : cases)
  {
    int pitch = c.sw * 4 + 12;  // rows padded, as GPU readbacks are
    auto src = Noise(c.sh, pitch, seed++);
    Bytes simd;
    Bytes plain;
    Nv12Rows rows;
    BgraToNv12(src.data(), c.sw, c.sh, pitch, c.w, c.h, rows, simd);
    BgraToNv12Plain(src.data(), c.sw, c.sh, pitch, c.w, c.h, rows, plain);
    ASSERT_EQ(simd.size(), static_cast<size_t>(c.w * c.h * 3 / 2));
    EXPECT_EQ(simd, plain) << c.sw << "x" << c.sh << " -> " << c.w << "x"
                           << c.h;
  }
}

TEST(Nv12Test, Colours)
{
  // BT.601 limited range: Y, U, V of solid colours (B, G, R, A).
  struct Colour
  {
    std::array<uint8_t, 4> bgra;
    uint8_t y;
    uint8_t u;
    uint8_t v;
  };
  const auto colours =
      std::to_array<Colour>({{{0, 0, 0, 255}, 16, 128, 128},
                             {{255, 255, 255, 255}, 235, 128, 128},
                             {{0, 0, 255, 255}, 82, 90, 240},
                             {{0, 255, 0, 255}, 144, 54, 34},
                             {{255, 0, 0, 255}, 41, 240, 110}});
  for (const auto& c : colours)
  {
    const int w = 32;
    const int h = 4;
    std::vector<uint8_t> src(static_cast<size_t>(w) * h * 4);
    for (size_t i = 0; i < src.size(); i += 4)
    {
      for (size_t k = 0; k < 4; ++k)
      {
        src[i + k] = c.bgra[k];
      }
    }
    Bytes out;
    Nv12Rows rows;
    BgraToNv12(src.data(), w, h, w * 4, w, h, rows, out);
    EXPECT_EQ(out[0], c.y);
    EXPECT_EQ(out[static_cast<size_t>(w) * h - 1], c.y);
    EXPECT_EQ(out[static_cast<size_t>(w) * h], c.u);
    EXPECT_EQ(out[static_cast<size_t>(w) * h + 1], c.v);
  }
}

}  // namespace
}  // namespace spanly
