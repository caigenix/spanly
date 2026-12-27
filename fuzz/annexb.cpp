// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// H.264 streams the device sends when it shares its screen (the Mac shows them
// with VideoToolbox after splitting them into NAL units), and the parameter-set
// split used on the encoders' output.
#include "core/protocol/nal.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly
{

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  ByteView s(data, size);
  size_t total = 0;
  for (ByteView nal : NalUnits(s))
  {
    if (nal.data() < data || nal.data() + nal.size() > data + size)
    {
      __builtin_trap();
    }
    total += nal.size();
  }
  if (total > size)
  {
    __builtin_trap();
  }
  // One per process: used again for every input, as the encoder uses its own.
  static SplitAccessUnit split;
  for (bool hevc : {false, true})
  {
    split.Split(s, hevc);
    // At most one start code byte more for each unit's three.
    if (split.picture.size() + split.config.size() > size + size / 3)
    {
      __builtin_trap();
    }
  }
  if (H264SliceStarts(s).has_value() && size < 4)
  {
    __builtin_trap();
  }
  return 0;
}

}  // namespace spanly
