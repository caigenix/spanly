// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Bytes from a device (USB, or decrypted Wi-Fi records) through the Reader
// and every message handler. The first byte picks how the rest is split into
// pushes, as a network would split it.
#include <algorithm>
#include <memory>

#include "fuzz/fuzz_link.hpp"

namespace spanly
{

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  // One per process: libFuzzer calls this again for every input.
  static auto link = std::make_shared<fuzz::FuzzLink>();
  if (size == 0)
  {
    return 0;
  }
  size_t step = static_cast<size_t>(data[0]) + 1;
  Reader reader;
  for (size_t off = 1; off < size; off += step)
  {
    reader.Push(ByteView(data + off, std::min(step, size - off)));
    link->DrainAll(reader);
  }
  return 0;
}

}  // namespace spanly
