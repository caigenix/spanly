// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/discovery/viewer_hosts.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace spanly
{

namespace
{

int64_t Now()
{
  return std::chrono::duration_cast<std::chrono::seconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

/// "-" for nothing, so every field has a word of its own.
std::string Hex(std::string_view s)
{
  if (s.empty())
  {
    return "-";
  }
  return ToHex(ByteView(reinterpret_cast<const uint8_t*>(s.data()), s.size()));
}

std::optional<Bytes> Unhex(std::string_view s)
{
  return s == "-" ? Bytes{} : FromHex(s);
}

void SortAndTrim(std::vector<ViewerHost>& list)
{
  std::ranges::stable_sort(list, std::greater{}, &ViewerHost::last_used);
  if (list.size() > ViewerHosts::kMax)
  {
    list.resize(ViewerHosts::kMax);
  }
}

}  // namespace

ViewerHosts::ViewerHosts(const std::string& encoded,
                         std::function<void(const std::string&)> save)
    : list_(Decode(encoded)), save_(std::move(save))
{}

std::vector<ViewerHost> ViewerHosts::List() const
{
  std::scoped_lock l(m_);
  return list_;
}

std::optional<ViewerHost> ViewerHosts::Find(const std::string& id) const
{
  std::scoped_lock l(m_);
  auto it = std::ranges::find(list_, id, &ViewerHost::id);
  if (it == list_.end())
  {
    return std::nullopt;
  }
  return *it;
}

std::optional<Bytes> ViewerHosts::SecretFor(const std::string& id) const
{
  auto h = Find(id);
  if (!h)
  {
    return std::nullopt;
  }
  return h->secret;
}

void ViewerHosts::Pair(const std::string& id, const std::string& name,
                       const Bytes& secret)
{
  std::scoped_lock l(m_);
  std::string address;
  if (auto it = std::ranges::find(list_, id, &ViewerHost::id);
      it != list_.end())
  {
    address = it->address;
    list_.erase(it);
  }
  // In front: of hosts used in the same second, the newest stays.
  list_.insert(list_.begin(), {id, name, secret, Now(), address});
  SortAndTrim(list_);
  SaveLocked();
}

void ViewerHosts::Used(const std::string& id, const std::string& name)
{
  std::scoped_lock l(m_);
  auto it = std::ranges::find(list_, id, &ViewerHost::id);
  if (it == list_.end())
  {
    return;
  }
  it->last_used = Now();
  if (!name.empty())
  {
    it->name = name;
  }
  std::rotate(list_.begin(), it, it + 1);
  SortAndTrim(list_);
  SaveLocked();
}

void ViewerHosts::Remember(const std::string& id, const std::string& address)
{
  std::scoped_lock l(m_);
  auto it = std::ranges::find(list_, id, &ViewerHost::id);
  if (it == list_.end() || it->address == address)
  {
    return;
  }
  it->address = address;
  SaveLocked();
}

void ViewerHosts::Forget(const std::string& id)
{
  std::scoped_lock l(m_);
  if (std::erase_if(list_, [&](const auto& h) { return h.id == id; }) > 0)
  {
    SaveLocked();
  }
}

void ViewerHosts::SaveLocked()
{
  if (save_)
  {
    save_(Encode(list_));
  }
}

std::string ViewerHosts::Encode(const std::vector<ViewerHost>& list)
{
  std::string out;
  for (const auto& h : list)
  {
    out += h.id + ' ' + ToHex(h.secret) + ' ' + std::to_string(h.last_used) +
           ' ' + Hex(h.name) + ' ' + Hex(h.address) + '\n';
  }
  return out;
}

std::vector<ViewerHost> ViewerHosts::Decode(const std::string& text)
{
  std::vector<ViewerHost> out;
  std::istringstream lines(text);
  std::string line;
  while (std::getline(lines, line))
  {
    std::istringstream fields(line);
    std::string id;
    std::string secret;
    std::string used;
    std::string name;
    std::string address;
    if (!(fields >> id >> secret >> used >> name >> address))
    {
      continue;
    }
    auto key = FromHex(secret);
    auto name_bytes = Unhex(name);
    auto address_bytes = Unhex(address);
    int64_t last = 0;
    auto [end, error] =
        std::from_chars(used.data(), used.data() + used.size(), last);
    if (!IsHexId(id) || !key || key->size() != kSecretSize || !name_bytes ||
        !address_bytes || error != std::errc() ||
        end != used.data() + used.size())
    {
      continue;
    }
    out.push_back({id, std::string(name_bytes->begin(), name_bytes->end()),
                   *key, last,
                   std::string(address_bytes->begin(), address_bytes->end())});
  }
  SortAndTrim(out);
  return out;
}

}  // namespace spanly
