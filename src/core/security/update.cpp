// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/update.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "core/security/crypto.hpp"

namespace spanly::update
{

namespace
{

constexpr std::string_view kHeader = "Spanly update 1";
constexpr std::string_view kSignature = "signature ";
// Far beyond any of Spanly's downloads: a size above it is a mistake.
constexpr uint64_t kMaxDownload = uint64_t{1} << 30U;

std::vector<std::string_view> Split(std::string_view s, char separator)
{
  std::vector<std::string_view> out;
  for (size_t at = 0;;)
  {
    size_t end = s.find(separator, at);
    if (end == std::string_view::npos)
    {
      out.push_back(s.substr(at));
      return out;
    }
    out.push_back(s.substr(at, end - at));
    at = end + 1;
  }
}

bool IsDigit(char c)
{
  return c >= '0' && c <= '9';
}

bool AllDigits(std::string_view s)
{
  return !s.empty() && std::ranges::all_of(s, IsDigit);
}

bool AllHex(std::string_view s)
{
  return !s.empty() && std::ranges::all_of(s, [](char c) {
    return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
  });
}

/// A decimal number of at most `digits` digits.
std::optional<uint64_t> Number(std::string_view s, size_t digits)
{
  uint64_t n = 0;
  if (!AllDigits(s) || s.size() > digits ||
      std::from_chars(s.data(), s.data() + s.size(), n).ec != std::errc())
  {
    return std::nullopt;
  }
  return n;
}

bool IsIdentifierChar(char c)
{
  return IsDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         c == '-';
}

/// Two pre-releases' parts, as semver orders them: > 0 if `a` is newer. A
/// release (no parts) is newer than its pre-releases.
int ComparePre(const std::vector<std::string>& a,
               const std::vector<std::string>& b)
{
  if (a.empty() != b.empty())
  {
    return a.empty() ? 1 : -1;
  }
  for (size_t i = 0; i < a.size() && i < b.size(); ++i)
  {
    bool na = AllDigits(a[i]);
    bool nb = AllDigits(b[i]);
    if (na != nb)
    {
      return na ? -1 : 1;  // numbers before words
    }
    if (na && a[i].size() != b[i].size())
    {
      return a[i].size() < b[i].size() ? -1 : 1;
    }
    int c = a[i].compare(b[i]);
    if (c != 0)
    {
      return c < 0 ? -1 : 1;
    }
  }
  if (a.size() == b.size())
  {
    return 0;
  }
  return a.size() > b.size() ? 1 : -1;
}

bool ValidName(std::string_view name)
{
  constexpr size_t kMaxName = 100;
  return !name.empty() && name.size() <= kMaxName && name[0] != '.' &&
         std::ranges::all_of(name, [](char c) {
           return IsIdentifierChar(c) || c == '.' || c == '_';
         });
}

bool ValidUrl(std::string_view url)
{
  constexpr size_t kMaxUrl = 2048;
  return (url.starts_with("https://") || url.starts_with("file://")) &&
         url.size() <= kMaxUrl && std::ranges::all_of(url, [](char c) {
           // No spaces or control characters.
           return static_cast<unsigned char>(c) > ' ' && c != '\x7F';
         });
}

/// The update file's lines above its signature, and the signature's hex.
struct Signed
{
  std::string_view body;
  std::string_view signature;
};

std::optional<Signed> SplitSignature(std::string_view text)
{
  std::string_view lines = text;
  if (lines.ends_with('\n'))
  {
    lines.remove_suffix(1);
  }
  size_t last = lines.rfind('\n');
  if (last == std::string_view::npos)
  {
    return std::nullopt;
  }
  std::string_view line = lines.substr(last + 1);
  if (!line.starts_with(kSignature))
  {
    return std::nullopt;
  }
  return Signed{text.substr(0, last + 1), line.substr(kSignature.size())};
}

std::optional<Release> ParseBody(std::string_view body)
{
  std::vector<std::string_view> lines = Split(body, '\n');
  lines.pop_back();  // after the body's last '\n'
  if (lines.empty() || lines[0] != kHeader)
  {
    return std::nullopt;
  }
  Release r;
  bool has_version = false;
  for (size_t i = 1; i < lines.size(); ++i)
  {
    std::vector<std::string_view> f = Split(lines[i], ' ');
    if (f[0] == "version")
    {
      if (has_version || f.size() != 2)
      {
        return std::nullopt;
      }
      auto v = Version::Parse(f[1]);
      if (!v || !v->Published())
      {
        return std::nullopt;
      }
      r.version = *v;
      r.version_text = f[1];
      has_version = true;
    }
    else if (f[0] == "page")
    {
      if (!r.page.empty() || f.size() != 2 || !ValidUrl(f[1]))
      {
        return std::nullopt;
      }
      r.page = f[1];
    }
    else if (f[0] == "file")
    {
      // "file", its name, its size, its SHA-256 and its URL.
      constexpr size_t kFields = 5;
      if (f.size() != kFields || !ValidName(f[1]) || r.Find(f[1]) ||
          !ValidUrl(f[4]))
      {
        return std::nullopt;
      }
      constexpr size_t kMaxSizeDigits = 12;
      auto size = Number(f[2], kMaxSizeDigits);
      auto sha = FromHex(f[3]);
      if (!size || *size == 0 || *size > kMaxDownload || !sha ||
          sha->size() != std::tuple_size_v<crypto::Digest>)
      {
        return std::nullopt;
      }
      r.downloads.push_back(
          {std::string(f[1]), *size, std::move(*sha), std::string(f[4])});
    }
  }
  if (!has_version || r.page.empty())
  {
    return std::nullopt;
  }
  return r;
}

/// What the character stands for: its place in base 64's alphabet.
std::optional<uint32_t> Base64Value(char c)
{
  constexpr std::string_view kAlphabet =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t at = kAlphabet.find(c);
  if (at == std::string_view::npos)
  {
    return std::nullopt;
  }
  return static_cast<uint32_t>(at);
}

}  // namespace

std::optional<Version> Version::Parse(std::string_view text)
{
  size_t dash = text.find('-');
  std::vector<std::string_view> numbers = Split(text.substr(0, dash), '.');
  if (numbers.size() != 3)
  {
    return std::nullopt;
  }
  Version v;
  std::array fields = {&v.major, &v.minor, &v.patch};
  constexpr size_t kMaxDigits = 9;  // fits an int
  for (size_t i = 0; i < fields.size(); ++i)
  {
    auto n = Number(numbers[i], kMaxDigits);
    if (!n)
    {
      return std::nullopt;
    }
    *fields[i] = static_cast<int>(*n);
  }
  if (dash == std::string_view::npos)
  {
    return v;
  }
  std::string_view rest = text.substr(dash + 1);
  constexpr std::string_view kDirty = "-dirty";
  if (rest == kDirty.substr(1))
  {
    v.later = true;
    return v;
  }
  if (rest.ends_with(kDirty))
  {
    v.later = true;
    rest.remove_suffix(kDirty.size());
  }
  // git describe's "<commits>-g<hash>" at the end, maybe after a
  // pre-release's parts.
  if (size_t hash = rest.rfind('-'); hash != std::string_view::npos)
  {
    std::string_view head = rest.substr(0, hash);
    std::string_view id = rest.substr(hash + 1);
    size_t count = head.rfind('-');
    std::string_view commits =
        count == std::string_view::npos ? head : head.substr(count + 1);
    if (id.size() > 1 && id[0] == 'g' && AllHex(id.substr(1)) &&
        AllDigits(commits))
    {
      v.later = true;
      rest = count == std::string_view::npos ? std::string_view()
                                             : head.substr(0, count);
    }
  }
  if (rest.empty())
  {
    return v.later ? std::optional(v) : std::nullopt;
  }
  for (std::string_view part : Split(rest, '.'))
  {
    if (part.empty() || !std::ranges::all_of(part, IsIdentifierChar))
    {
      return std::nullopt;
    }
    v.pre.emplace_back(part);
  }
  return v;
}

bool Version::Published() const
{
  return !later && (pre.size() != 1 || pre[0] != "dev");
}

bool Version::NewerThan(const Version& other) const
{
  auto mine = std::tie(major, minor, patch);
  auto theirs = std::tie(other.major, other.minor, other.patch);
  if (mine != theirs)
  {
    return mine > theirs;
  }
  if (int pre_order = ComparePre(pre, other.pre); pre_order != 0)
  {
    return pre_order > 0;
  }
  return later && !other.later;
}

const Download* Release::Find(std::string_view name) const
{
  auto it = std::ranges::find(downloads, name, &Download::name);
  return it == downloads.end() ? nullptr : &*it;
}

std::optional<Release> ReadUpdateFile(std::string_view text,
                                      ByteView public_key)
{
  auto s = SplitSignature(text);
  if (!s)
  {
    return std::nullopt;
  }
  auto signature = FromHex(s->signature);
  ByteView body(reinterpret_cast<const uint8_t*>(s->body.data()),
                s->body.size());
  if (!signature || !crypto::VerifySignature(public_key, body, *signature))
  {
    return std::nullopt;
  }
  return ParseBody(s->body);
}

std::optional<Release> ParseUpdateFile(std::string_view text)
{
  auto s = SplitSignature(text);
  if (!s)
  {
    return std::nullopt;
  }
  return ParseBody(s->body);
}

std::optional<Bytes> FromPem(std::string_view pem)
{
  constexpr std::string_view kBegin = "-----BEGIN PUBLIC KEY-----";
  constexpr std::string_view kEnd = "-----END PUBLIC KEY-----";
  size_t begin = pem.find(kBegin);
  if (begin == std::string_view::npos)
  {
    return std::nullopt;
  }
  begin += kBegin.size();
  size_t end = pem.find(kEnd, begin);
  if (end == std::string_view::npos)
  {
    return std::nullopt;
  }
  // Each character brings 6 bits; a byte goes out whenever 8 are there.
  constexpr unsigned kCharBits = 6;
  constexpr unsigned kByteBits = 8;
  Bytes out;
  uint32_t bits = 0;
  unsigned count = 0;
  int padding = 0;
  for (char c : pem.substr(begin, end - begin))
  {
    if (c == '\n' || c == '\r' || c == ' ' || c == '\t')
    {
      continue;
    }
    if (c == '=')
    {
      ++padding;
      continue;
    }
    auto value = Base64Value(c);
    if (!value || padding > 0)
    {
      return std::nullopt;
    }
    bits = (bits << kCharBits) | *value;
    count += kCharBits;
    if (count >= kByteBits)
    {
      count -= kByteBits;
      out.push_back(static_cast<uint8_t>(bits >> count));
      bits &= (1U << count) - 1;
    }
  }
  if (padding > 2 || out.empty())
  {
    return std::nullopt;
  }
  return out;
}

bool Matches(ByteView data, const Download& d)
{
  return data.size() == d.size &&
         std::ranges::equal(crypto::Sha256(data), d.sha256);
}

}  // namespace spanly::update
