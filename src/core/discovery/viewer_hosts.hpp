// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_DISCOVERY_VIEWER_HOSTS_HPP_
#define CORE_DISCOVERY_VIEWER_HOSTS_HPP_
// The computers this one may show the screen of (PROTOCOL.md, "A computer as
// the viewer"): each paired by code, with the secret it handed over, kept by
// its ID as a tablet keeps its hosts. Separate from the devices this computer
// is the host for (PairedDevices): the two directions are paired on their
// own. The 8 most recently used are kept. Thread-safe: a connection looks its
// host's secret up from its own thread.

#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly {

struct ViewerHost {
  std::string id;  // hex of the host's 16-byte ID
  std::string name;
  Bytes secret;           // 32 bytes, from pairing by code
  int64_t last_used = 0;  // seconds since 1970
  std::string address;    // entered by the user (host[:port]); "" if none
};

class ViewerHosts {
 public:
  static constexpr size_t kMax = 8;

  /// `encoded`: as saved before (Encode). `save` keeps every change.
  ViewerHosts(const std::string& encoded,
              std::function<void(const std::string&)> save);

  /// Most recently used first.
  std::vector<ViewerHost> List() const;
  std::optional<ViewerHost> Find(const std::string& id) const;
  std::optional<Bytes> SecretFor(const std::string& id) const;

  /// Paired by code: a new secret for `id` (it keeps a remembered address).
  void Pair(const std::string& id, const std::string& name,
            const Bytes& secret);
  /// Shown now: its last use, and its name as it says it now.
  void Used(const std::string& id, const std::string& name);
  /// The address it was reached at, to try when it isn't found nearby.
  void Remember(const std::string& id, const std::string& address);
  void Forget(const std::string& id);

  /// One line per host: ID, secret, last use, name and address (both hex).
  static std::string Encode(const std::vector<ViewerHost>& list);
  /// Lines that don't parse are left out.
  static std::vector<ViewerHost> Decode(const std::string& text);

 private:
  void SaveLocked();

  mutable std::mutex m_;
  std::vector<ViewerHost> list_;
  std::function<void(const std::string&)> save_;
};

}  // namespace spanly

#endif  // CORE_DISCOVERY_VIEWER_HOSTS_HPP_
