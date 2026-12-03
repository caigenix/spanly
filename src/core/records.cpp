// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/records.hpp"

namespace spanly {

Bytes RecordSealer::Seal(ByteView plain) {
  Bytes sealed = crypto::Seal(plain, key_, counter_++);
  Bytes record;
  record.reserve(4 + sealed.size());
  PutU32(record, static_cast<uint32_t>(sealed.size()));
  record.insert(record.end(), sealed.begin(), sealed.end());
  return record;
}

bool RecordOpener::Open(Bytes& raw, Reader& out) {
  size_t off = 0;
  bool ok = true;
  while (raw.size() - off >= 4) {
    size_t len = U32At(raw, off);
    if (len > kMaxRecord) {
      ok = false;
      break;
    }
    if (raw.size() - off - 4 < len) break;
    auto plain =
        crypto::Open(ByteView(raw.data() + off + 4, len), key_, counter_++);
    if (!plain) {
      ok = false;
      break;
    }
    out.Push(*plain);
    off += 4 + len;
  }
  raw.erase(raw.begin(), raw.begin() + static_cast<ptrdiff_t>(off));
  return ok;
}

}  // namespace spanly
