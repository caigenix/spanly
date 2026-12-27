// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Update files (core/security/update.hpp), which Spanly fetches from the
// internet: read without the signature, so the parser sees every shape a file
// can take, and with it (a key nobody has), which must refuse them all.
#include "core/security/update.hpp"

#include <string>
#include <string_view>

#include "core/security/crypto.hpp"

namespace spanly
{

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  static const crypto::PublicKeyBytes kKey = crypto::EcKey().PublicKey();
  std::string_view text(reinterpret_cast<const char*>(data), size);
  if (auto r = update::ParseUpdateFile(text))
  {
    if (r->version_text.empty() || r->page.empty())
    {
      __builtin_trap();
    }
    for (const auto& d : r->downloads)
    {
      if (d.name.empty() || d.size == 0 || d.sha256.size() != 32 ||
          d.name.find('/') != std::string::npos || r->Find(d.name) != &d)
      {
        __builtin_trap();
      }
    }
    // Its version was published, so it orders against itself.
    if (r->version.NewerThan(r->version))
    {
      __builtin_trap();
    }
  }
  if (update::ReadUpdateFile(text, kKey))
  {
    __builtin_trap();
  }
  update::Version::Parse(text);
  update::FromPem(text);
  return 0;
}

}  // namespace spanly
