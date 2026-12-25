// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/paired.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/security/crypto.hpp"

namespace spanly {

namespace {

int64_t Now() {
  return std::chrono::duration_cast<std::chrono::seconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

/// Tabs and line breaks separate the fields and the devices.
std::string Clean(std::string s) {
  std::ranges::replace_if(
      s, [](char c) { return c == '\t' || c == '\n' || c == '\r'; }, ' ');
  return s;
}

std::optional<Bytes> FromHex(std::string_view s, size_t bytes) {
  if (s.size() != bytes * 2) return std::nullopt;
  Bytes out(bytes);
  for (size_t i = 0; i < bytes; ++i) {
    auto [end, error] =
        std::from_chars(s.data() + i * 2, s.data() + i * 2 + 2, out[i], 16);
    if (error != std::errc() || end != s.data() + i * 2 + 2)
      return std::nullopt;
  }
  return out;
}

bool IsId(std::string_view s) {
  return s.size() == 32 && std::ranges::all_of(s, [](char c) {
           return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
         });
}

bool OnCable(const PairedDevice& d, const std::string& usb_serial) {
  return !d.usb_serial.empty() && d.usb_serial == Clean(usb_serial);
}

void Sort(std::vector<PairedDevice>& list) {
  std::ranges::stable_sort(list, std::greater{}, &PairedDevice::last_used);
}

}  // namespace

PairedDevices::PairedDevices(const std::string& encoded,
                             std::function<void(const std::string&)> save)
    : list_(Decode(encoded)), save_(std::move(save)) {}

std::vector<PairedDevice> PairedDevices::List() const {
  std::scoped_lock l(m_);
  return list_;
}

std::optional<PairedDevice> PairedDevices::Find(const std::string& id) const {
  std::scoped_lock l(m_);
  auto it = std::ranges::find(list_, id, &PairedDevice::id);
  if (it == list_.end()) return std::nullopt;
  return *it;
}

std::optional<Bytes> PairedDevices::SecretFor(const std::string& id) const {
  auto d = Find(id);
  if (!d) return std::nullopt;
  return d->secret;
}

bool PairedDevices::PairedOnCable(const std::string& id,
                                  const std::string& usb_serial) const {
  auto d = Find(id);
  return d && OnCable(*d, usb_serial);
}

Bytes PairedDevices::Pair(const std::string& id, const std::string& name,
                          const std::string& usb_serial, bool renew) {
  std::scoped_lock l(m_);
  auto it = std::ranges::find(list_, id, &PairedDevice::id);
  bool changed = it == list_.end();
  if (changed) {
    list_.push_back({id, Clean(name), {}, 0, {}});
    it = std::prev(list_.end());
  }
  if (renew || !OnCable(*it, usb_serial) || it->secret.size() != 32) {
    it->secret = crypto::Random(32);
    changed = true;
  }
  if (!name.empty() && Clean(name) != it->name) {
    it->name = Clean(name);
    changed = true;
  }
  if (!usb_serial.empty() && Clean(usb_serial) != it->usb_serial) {
    it->usb_serial = Clean(usb_serial);
    changed = true;
  }
  Bytes secret = it->secret;
  // A device says HELLO again each time it turns: save at most once a minute.
  int64_t now = Now();
  if (changed || now - it->last_used >= 60) {
    it->last_used = now;
    Sort(list_);
    SaveLocked();
  }
  return secret;
}

void PairedDevices::Used(const std::string& id, const std::string& name) {
  std::scoped_lock l(m_);
  auto it = std::ranges::find(list_, id, &PairedDevice::id);
  if (it == list_.end()) return;
  int64_t now = Now();
  bool renamed = !name.empty() && Clean(name) != it->name;
  if (!renamed && now - it->last_used < 60) return;
  if (renamed) it->name = Clean(name);
  it->last_used = now;
  Sort(list_);
  SaveLocked();
}

std::optional<PairedDevice> PairedDevices::Forget(const std::string& id) {
  std::scoped_lock l(m_);
  auto it = std::ranges::find(list_, id, &PairedDevice::id);
  if (it == list_.end()) return std::nullopt;
  PairedDevice gone = std::move(*it);
  list_.erase(it);
  SaveLocked();
  return gone;
}

std::vector<PairedDevice> PairedDevices::ForgetAll() {
  std::scoped_lock l(m_);
  std::vector<PairedDevice> gone;
  gone.swap(list_);
  SaveLocked();
  return gone;
}

void PairedDevices::SaveLocked() {
  if (save_) save_(Encode(list_));
}

std::string PairedDevices::Encode(const std::vector<PairedDevice>& list) {
  std::string out;
  for (const auto& d : list) {
    out += d.id + '\t' + ToHex(d.secret) + '\t' + std::to_string(d.last_used) +
           '\t' + Clean(d.usb_serial) + '\t' + Clean(d.name) + '\n';
  }
  return out;
}

std::vector<PairedDevice> PairedDevices::Decode(const std::string& text) {
  std::vector<PairedDevice> out;
  std::string_view rest = text;
  while (!rest.empty()) {
    size_t end = rest.find('\n');
    std::string_view line = rest.substr(0, end);
    rest = end == std::string_view::npos ? std::string_view{}
                                         : rest.substr(end + 1);
    // ID, secret, last use, USB serial; the name is the rest of the line.
    std::vector<std::string_view> fields;
    for (int i = 0; i < 4; ++i) {
      size_t tab = line.find('\t');
      if (tab == std::string_view::npos) break;
      fields.push_back(line.substr(0, tab));
      line.remove_prefix(tab + 1);
    }
    if (fields.size() != 4 || !IsId(fields[0])) continue;
    auto secret = FromHex(fields[1], 32);
    int64_t used = 0;
    auto [p, error] = std::from_chars(
        fields[2].data(), fields[2].data() + fields[2].size(), used);
    if (!secret || error != std::errc() ||
        p != fields[2].data() + fields[2].size() ||
        std::ranges::find(out, fields[0], &PairedDevice::id) != out.end()) {
      continue;
    }
    out.push_back({std::string(fields[0]), std::string(line),
                   std::move(*secret), used, std::string(fields[3])});
  }
  Sort(out);
  return out;
}

}  // namespace spanly
