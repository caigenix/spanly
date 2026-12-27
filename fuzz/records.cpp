// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Encrypted Wi-Fi records, the first thing that reads bytes from another device
// on the network. Mode 0: the input as the raw stream (lengths, truncation,
// authentication failures). Mode 1: the input cut into messages that are
// properly sealed, then split again as a network would, so what's inside the
// records reaches the Reader and the message handlers too.
#include "core/security/records.hpp"

#include <algorithm>
#include <memory>

#include "fuzz/fuzz_link.hpp"

namespace spanly
{

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  // One per process: libFuzzer calls this again for every input.
  static auto link = std::make_shared<fuzz::FuzzLink>();
  if (size < 2)
  {
    return 0;
  }
  const crypto::Key key{1, 2, 3};
  bool sealed = (data[0] & 1U) != 0;
  size_t step = static_cast<size_t>(data[1]) + 1;
  ByteView input(data + 2, size - 2);

  Bytes stream;
  if (!sealed)
  {
    stream.assign(input.begin(), input.end());
  }
  else
  {
    RecordSealer sealer(key);
    // Each message: a length byte, then that many bytes (or whatever is left).
    for (size_t off = 0; off < input.size();)
    {
      size_t len = std::min<size_t>(input[off], input.size() - off - 1);
      Bytes record = sealer.Seal(input.subspan(off + 1, len));
      stream.insert(stream.end(), record.begin(), record.end());
      off += 1 + len;
    }
  }

  RecordOpener opener(key);
  Reader reader;
  Bytes raw;
  for (size_t off = 0; off < stream.size(); off += step)
  {
    size_t n = std::min(step, stream.size() - off);
    raw.insert(raw.end(), stream.begin() + static_cast<ptrdiff_t>(off),
               stream.begin() + static_cast<ptrdiff_t>(off + n));
    bool ok = opener.Open(raw, reader);
    // Records we sealed ourselves must open.
    if (sealed && !ok)
    {
      __builtin_trap();
    }
    link->DrainAll(reader);
    if (!ok)
    {
      break;
    }
  }
  return 0;
}

}  // namespace spanly
