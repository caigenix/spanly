// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_SECURITY_PAIRED_HPP_
#define CORE_SECURITY_PAIRED_HPP_
// The devices this computer trusts, as Bluetooth keeps its paired devices: each
// with its own Wi-Fi secret, so one can be forgotten without the others, and
// none can pass for this computer to another. A device is paired once the user
// agrees on both sides (it was chosen in the menu and plugged in, or the codes
// matched), and is not asked about again. Thread-safe: links look secrets up
// from their own threads.

#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly {

struct PairedDevice {
  std::string id;  // hex of the device's 16-byte ID (as in its HELLO)
  std::string name;
  Bytes secret;            // 32 bytes: the key of its Wi-Fi sessions
  int64_t last_used = 0;   // seconds since 1970
  std::string usb_serial;  // when paired on the cable: its USB serial number
};

class PairedDevices {
 public:
  /// `encoded`: as saved before (Encode). `save` keeps every change.
  PairedDevices(const std::string& encoded,
                std::function<void(const std::string&)> save);

  /// Most recently used first.
  std::vector<PairedDevice> List() const;
  std::optional<PairedDevice> Find(const std::string& id) const;
  std::optional<Bytes> SecretFor(const std::string& id) const;

  /// The device `id` was paired on the cable, as the USB device `usb_serial`:
  /// only then is it known there, and not asked about again.
  bool PairedOnCable(const std::string& id,
                     const std::string& usb_serial) const;

  /// Pair the device `id`, or update its name and USB serial if it is paired.
  /// It keeps its secret only on the cable it was paired on (PairedOnCable);
  /// anywhere else, or with `renew` (pairing by code: its old one may be known
  /// elsewhere), it gets a new one. Returns its secret.
  Bytes Pair(const std::string& id, const std::string& name,
             const std::string& usb_serial, bool renew);
  /// It connected: now its last use (saved at most once a minute).
  void Used(const std::string& id, const std::string& name);
  std::optional<PairedDevice> Forget(const std::string& id);
  std::vector<PairedDevice> ForgetAll();

  /// One line per device: ID, secret (hex), last use, USB serial, name.
  static std::string Encode(const std::vector<PairedDevice>& list);
  /// Lines that don't parse are left out.
  static std::vector<PairedDevice> Decode(const std::string& text);

 private:
  void SaveLocked();

  mutable std::mutex m_;
  std::vector<PairedDevice> list_;
  std::function<void(const std::string&)> save_;
};

}  // namespace spanly

#endif  // CORE_SECURITY_PAIRED_HPP_
