// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_NAL_HPP_
#define CORE_PROTOCOL_NAL_HPP_
// The video inside CONFIG and FRAME: H.264 and HEVC in Annex B, which is NAL
// units with a start code in front of each. Read where they lie.

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>

#include "core/buffer.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly
{

/// The type in a NAL unit's header, and those that Spanly looks for.
unsigned NalType(ByteView nal, bool hevc);
namespace h264
{
constexpr unsigned kSlice = 1;
constexpr unsigned kIdrSlice = 5;
constexpr unsigned kSps = 7;
constexpr unsigned kPps = 8;
constexpr unsigned kDelimiter = 9;
}  // namespace h264
namespace hevc
{
constexpr unsigned kVps = 32;
constexpr unsigned kSps = 33;
constexpr unsigned kPps = 34;
constexpr unsigned kDelimiter = 35;
}  // namespace hevc
constexpr bool IsParameterSet(unsigned type, bool hevc)
{
  return hevc ? type >= hevc::kVps && type <= hevc::kPps
              : type == h264::kSps || type == h264::kPps;
}
/// What marks where an access unit starts: no part of the picture.
constexpr bool IsDelimiter(unsigned type, bool hevc)
{
  return type == (hevc ? hevc::kDelimiter : h264::kDelimiter);
}

/// The NAL units of an Annex-B stream (without start codes), found one at a
/// time as a range-for asks for them, so it needs no list of them.
class NalUnits
{
 public:
  class Iterator
  {
   public:
    using value_type = ByteView;
    using difference_type = std::ptrdiff_t;
    Iterator() = default;
    explicit Iterator(ByteView stream);
    ByteView operator*() const { return nal_; }
    Iterator& operator++();
    void operator++(int) { ++*this; }
    bool operator==(std::default_sentinel_t /*end*/) const { return done_; }

   private:
    ByteView left_;  // from the next unit's first byte, if there is one
    bool more_ = false;
    ByteView nal_;
    bool done_ = true;
  };

  explicit NalUnits(ByteView stream) : stream_(stream) {}
  Iterator begin() const { return Iterator(stream_); }
  static std::default_sentinel_t end() { return {}; }

 private:
  ByteView stream_;
};

/// An H.264 or HEVC access unit with its parameter sets (SPS, PPS, and HEVC's
/// VPS) moved out, for encoders that put them inline: CONFIG carries them,
/// FRAME only the picture. Both stay Annex-B. An encoder keeps one and splits
/// every picture into it: its memory is used again.
struct SplitAccessUnit
{
  Buffer picture;
  Buffer config;  // empty but on keyframes

  void Split(ByteView annex_b, bool hevc = false);
};

/// H.264: where the first and the last picture slice in an Annex-B stream
/// start (first_mb_in_slice, a macroblock); none without a slice. Where an
/// encoder hands a picture over slice by slice, it shows which part of the
/// picture they are.
struct SliceStarts
{
  uint32_t first = 0;
  uint32_t last = 0;
};
std::optional<SliceStarts> H264SliceStarts(ByteView annex_b);

}  // namespace spanly

#endif  // CORE_PROTOCOL_NAL_HPP_
