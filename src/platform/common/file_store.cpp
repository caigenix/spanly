// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Settings in a small text file (Windows and Linux): one "key=value" per line;
// data values are hex, and what would break a line is escaped. Kept in memory
// and written back on every change. It holds the pairing secrets, so only this
// user may read it: on Linux by its mode, on Windows by the profile folder it
// is in.
#include "platform/common/file_store.hpp"

#ifndef _WIN32
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "core/log.hpp"
#include "core/protocol/protocol.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

constexpr int kHexBase = 16;
#ifndef _WIN32
constexpr mode_t kOwnerOnly = S_IRUSR | S_IWUSR;  // 0600
#endif

std::optional<int> HexDigit(char c)
{
  constexpr int kA = 10;
  if (c >= '0' && c <= '9')
  {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f')
  {
    return c - 'a' + kA;
  }
  if (c >= 'A' && c <= 'F')
  {
    return c - 'A' + kA;
  }
  return std::nullopt;
}

/// The byte two hex digits at `i` stand for, or none.
std::optional<char> HexByte(std::string_view s, size_t i)
{
  if (i + 2 > s.size())
  {
    return std::nullopt;
  }
  auto high = HexDigit(s[i]);
  auto low = HexDigit(s[i + 1]);
  if (!high || !low)
  {
    return std::nullopt;
  }
  return static_cast<char>(*high * kHexBase + *low);
}

/// A value on one line, whatever is in it: control characters (line breaks
/// too) and backslashes become a backslash and two hex digits.
std::string Escape(std::string_view value)
{
  constexpr std::string_view kDigits = "0123456789abcdef";
  constexpr unsigned char kDelete = 0x7f;
  std::string out;
  out.reserve(value.size());
  for (char c : value)
  {
    auto byte = static_cast<unsigned char>(c);
    if (byte < ' ' || byte == kDelete || c == '\\')
    {
      out += '\\';
      out += kDigits[byte / kHexBase];
      out += kDigits[byte % kHexBase];
    }
    else
    {
      out += c;
    }
  }
  return out;
}

std::string Unescape(std::string_view line)
{
  std::string out;
  out.reserve(line.size());
  for (size_t i = 0; i < line.size(); ++i)
  {
    auto byte = line[i] == '\\' ? HexByte(line, i + 1) : std::nullopt;
    out += byte.value_or(line[i]);
    if (byte)
    {
      i += 2;
    }
  }
  return out;
}

class FileStore : public Store
{
 public:
  explicit FileStore(std::string path) : path_(std::move(path))
  {
    std::error_code ec;
    if (std::filesystem::exists(path_, ec))
    {
      KeepPrivate();
    }
    std::ifstream in(path_);
    for (std::string line; std::getline(in, line);)
    {
      auto eq = line.find('=');
      if (eq != std::string::npos)
      {
        values_[line.substr(0, eq)] = Unescape(line.substr(eq + 1));
      }
    }
  }

  std::optional<std::string> String(const std::string& key) override
  {
    return Get(key);
  }

  std::optional<Bytes> Data(const std::string& key) override
  {
    auto v = Get(key);
    if (!v || v->size() % 2 != 0)
    {
      return std::nullopt;
    }
    Bytes b;
    for (size_t i = 0; i < v->size(); i += 2)
    {
      auto byte = HexByte(*v, i);
      if (!byte)
      {
        return std::nullopt;  // the file was changed: as if unset
      }
      b.push_back(static_cast<uint8_t>(*byte));
    }
    return b;
  }

  std::optional<bool> Boolean(const std::string& key) override
  {
    auto v = Get(key);
    if (!v)
    {
      return std::nullopt;
    }
    return *v == "1" || *v == "true";
  }

  void Set(const std::string& key, const std::string& value) override
  {
    Put(key, value);
  }

  void Set(const std::string& key, const Bytes& value) override
  {
    Put(key, ToHex(value));
  }

  void Set(const std::string& key, bool value) override
  {
    Put(key, value ? "1" : "0");
  }

  void Remove(const std::string& key) override
  {
    std::scoped_lock l(m_);
    values_.erase(key);
    Save();
  }

 private:
  std::optional<std::string> Get(const std::string& key)
  {
    std::scoped_lock l(m_);
    auto it = values_.find(key);
    return it == values_.end() ? std::nullopt : std::optional(it->second);
  }

  void Put(const std::string& key, const std::string& value)
  {
    std::scoped_lock l(m_);
    values_[key] = value;
    Save();
  }

  /// The folder 0700 and the file 0600 (made empty if there is none), whatever
  /// the umask is and whatever they were.
  void KeepPrivate() const
  {
#ifndef _WIN32
    std::error_code ec;
    std::filesystem::permissions(std::filesystem::path(path_).parent_path(),
                                 std::filesystem::perms::owner_all, ec);
    int fd = ::open(path_.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, kOwnerOnly);
    if (fd < 0)
    {
      return;  // Save() says so
    }
    (void)::fchmod(fd, kOwnerOnly);
    (void)::close(fd);
#endif
  }

  void Save()
  {
    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(path_).parent_path(), ec);
    KeepPrivate();
    std::ofstream out(path_, std::ios::trunc);
    for (const auto& [k, v] : values_)
    {
      out << k << '=' << Escape(v) << '\n';
    }
    if (!out)
    {
      Log("could not save settings to {}", path_);
    }
  }

  std::string path_;
  std::mutex m_;
  std::map<std::string, std::string> values_;
};

}  // namespace

std::unique_ptr<Store> OpenFileStore(const std::string& path)
{
  return std::make_unique<FileStore>(path);
}

std::unique_ptr<Store> Store::Create()
{
  return OpenFileStore(ConfigDirectory() + "/settings");
}

}  // namespace spanly::platform
