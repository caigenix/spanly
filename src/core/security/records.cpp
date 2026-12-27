// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/records.hpp"

#include <algorithm>

namespace spanly
{

void RecordSealer::SealTo(Buffer& out, ByteView plain)
{
  size_t sealed = plain.size() + crypto::kTagSize;
  uint8_t* p = out.Extend(4 + sealed);
  PutU32(p, static_cast<uint32_t>(sealed));
  aead_.Seal(plain.data(), plain.size(), p + 4, counter_++);
}

void RecordSealer::SealMessages(Buffer& out, ByteView messages)
{
  for (size_t off = 0; messages.size() - off >= kHeader;)
  {
    size_t n = std::min<size_t>(kHeader + U32At(messages, off + 2),
                                messages.size() - off);
    SealTo(out, messages.subspan(off, n));
    off += n;
  }
}

Bytes RecordSealer::Seal(ByteView plain)
{
  Buffer record;
  SealTo(record, plain);
  ByteView sealed = record;
  return {sealed.begin(), sealed.end()};
}

bool RecordOpener::Open(Bytes& raw, Reader& out)
{
  size_t off = 0;
  bool ok = true;
  while (raw.size() - off >= 4)
  {
    size_t len = U32At(raw, off);
    if (len > kMaxRecord)
    {
      ok = false;
      break;
    }
    if (raw.size() - off - 4 < len)
    {
      break;
    }
    uint8_t* record = raw.data() + off + 4;
    if (len < crypto::kTagSize ||
        !aead_.Open(record, len - crypto::kTagSize, record, counter_++))
    {
      ok = false;
      break;
    }
    out.Push(ByteView(record, len - crypto::kTagSize));
    off += 4 + len;
  }
  raw.erase(raw.begin(), raw.begin() + static_cast<ptrdiff_t>(off));
  return ok;
}

}  // namespace spanly
