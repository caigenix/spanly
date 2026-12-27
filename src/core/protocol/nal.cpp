// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol/nal.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <limits>
#include <optional>

#include "core/big_endian.hpp"

namespace spanly
{

namespace
{

/// A start code (three bytes; four where another zero is in front).
constexpr std::array<uint8_t, 3> kStartCode{0, 0, 1};
constexpr std::array<uint8_t, 4> kLongStartCode{0, 0, 0, 1};

/// Where the first start code in `s` is; s.size() if there is none.
size_t FindStartCode(ByteView s)
{
  // memchr finds the 1s many bytes at a time; a picture has few.
  constexpr size_t kOneAt = kStartCode.size() - 1;
  const uint8_t* end = s.data() + s.size();
  for (size_t i = kOneAt; i < s.size();)
  {
    const void* one = std::memchr(s.data() + i, 1, s.size() - i);
    if (!one)
    {
      break;
    }
    const auto* p = static_cast<const uint8_t*>(one);
    if (p[-1] == 0 && p[-2] == 0)
    {
      return s.size() - static_cast<size_t>(end - p) - kOneAt;
    }
    i = s.size() - static_cast<size_t>(end - p) + 1;
  }
  return s.size();
}

/// first_mb_in_slice, Exp-Golomb, right after the slice's one-byte header.
std::optional<uint32_t> FirstMacroblock(ByteView slice)
{
  // Four bytes hold any value a picture this size has (no emulation bytes
  // there: those follow two zero bytes, 16 leading zeros).
  constexpr int kMaxZeros = 16;
  constexpr int kByteBits = 8;
  std::array<uint8_t, sizeof(uint32_t)> start{};
  size_t have = std::min(slice.size() - 1, start.size());
  std::copy_n(slice.begin() + 1, have, start.begin());
  auto bits = LoadBig<uint32_t>(start.data());
  int zeros = std::countl_zero(bits);
  int length = 2 * zeros + 1;
  if (zeros >= kMaxZeros || length > kByteBits * static_cast<int>(have))
  {
    return std::nullopt;
  }
  return (bits >> (std::numeric_limits<uint32_t>::digits - length)) - 1;
}

}  // namespace

/// The low 5 bits in H.264, bits 1-6 in HEVC.
unsigned NalType(ByteView nal, bool hevc)
{
  constexpr unsigned kH264Mask = 0x1F;
  constexpr unsigned kHevcMask = 0x3F;
  if (nal.empty())
  {
    return 0;
  }
  return hevc ? (nal[0] >> 1U) & kHevcMask : nal[0] & kH264Mask;
}

NalUnits::Iterator::Iterator(ByteView stream) : left_(stream), done_(false)
{
  size_t start = FindStartCode(left_);
  more_ = start < left_.size();
  if (more_)
  {
    left_ = left_.subspan(start + kStartCode.size());
  }
  ++*this;
}

NalUnits::Iterator& NalUnits::Iterator::operator++()
{
  if (!more_)
  {
    done_ = true;
    return *this;
  }
  size_t code = FindStartCode(left_);
  more_ = code < left_.size();
  // A fourth byte in front of the next start code is that code's, not data.
  size_t length = more_ && code > 0 && left_[code - 1] == 0 ? code - 1 : code;
  nal_ = left_.first(length);
  if (more_)
  {
    left_ = left_.subspan(code + kStartCode.size());
  }
  return *this;
}

void SplitAccessUnit::Split(ByteView annex_b, bool hevc)
{
  picture.Clear();
  config.Clear();
  for (ByteView nal : NalUnits(annex_b))
  {
    unsigned type = NalType(nal, hevc);
    if (IsDelimiter(type, hevc))
    {
      continue;
    }
    Buffer& to = IsParameterSet(type, hevc) ? config : picture;
    to.Append(kLongStartCode);
    to.Append(nal);
  }
}

std::optional<SliceStarts> H264SliceStarts(ByteView annex_b)
{
  std::optional<SliceStarts> found;
  for (ByteView nal : NalUnits(annex_b))
  {
    unsigned type = NalType(nal, false);
    if (type != h264::kSlice && type != h264::kIdrSlice)
    {
      continue;
    }
    auto start = FirstMacroblock(nal);
    if (!start)
    {
      continue;
    }
    if (!found)
    {
      found = {*start, *start};
    }
    found->last = *start;
  }
  return found;
}

}  // namespace spanly
