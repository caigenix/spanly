// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_BIG_ENDIAN_HPP_
#define CORE_BIG_ENDIAN_HPP_
// Numbers as they travel, most significant byte first, to and from memory.

#include <array>
#include <bit>
#include <concepts>
#include <cstdint>
#include <cstring>

namespace spanly
{

/// `v` with its bytes in network order; the same call turns it back.
template <std::unsigned_integral T>
constexpr T BigEndian(T v)
{
  if constexpr (std::endian::native == std::endian::little)
  {
    return std::byteswap(v);
  }
  else
  {
    return v;
  }
}

/// The number in p[0, sizeof(T)).
template <std::unsigned_integral T>
T LoadBig(const uint8_t* p)
{
  T v = 0;
  std::memcpy(&v, p, sizeof v);
  return BigEndian(v);
}

/// Writes `v` to p[0, sizeof(T)).
template <std::unsigned_integral T>
void StoreBig(uint8_t* p, T v)
{
  v = BigEndian(v);
  std::memcpy(p, &v, sizeof v);
}

/// The bytes of `v`, to put between others.
template <std::unsigned_integral T>
constexpr std::array<uint8_t, sizeof(T)> BigBytes(T v)
{
  return std::bit_cast<std::array<uint8_t, sizeof(T)>>(BigEndian(v));
}

}  // namespace spanly

#endif  // CORE_BIG_ENDIAN_HPP_
