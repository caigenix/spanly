// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Settings in a small text file (Windows and Linux): one "key=value" per line;
// data values are hex. Kept in memory and written back on every change. It
// holds the pairing secrets, so only this user may read it: on Linux by its
// mode, on Windows by the profile folder it is in.
#ifndef _WIN32
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>

#include "core/log.hpp"
#include "core/protocol/protocol.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

namespace {

class FileStore : public Store {
 public:
  FileStore() : path_(ConfigDirectory() + "/settings") {
    std::error_code ec;
    if (std::filesystem::exists(path_, ec)) KeepPrivate();
    std::ifstream in(path_);
    for (std::string line; std::getline(in, line);) {
      auto eq = line.find('=');
      if (eq != std::string::npos)
        values_[line.substr(0, eq)] = line.substr(eq + 1);
    }
  }

  std::optional<std::string> String(const std::string& key) override {
    return Get(key);
  }

  std::optional<Bytes> Data(const std::string& key) override {
    auto v = Get(key);
    if (!v || v->size() % 2) return std::nullopt;
    Bytes b;
    for (size_t i = 0; i < v->size(); i += 2) {
      b.push_back(
          static_cast<uint8_t>(std::stoi(v->substr(i, 2), nullptr, 16)));
    }
    return b;
  }

  std::optional<bool> Boolean(const std::string& key) override {
    auto v = Get(key);
    if (!v) return std::nullopt;
    return *v == "1" || *v == "true";
  }

  void Set(const std::string& key, const std::string& value) override {
    Put(key, value);
  }

  void Set(const std::string& key, const Bytes& value) override {
    Put(key, ToHex(value));
  }

  void Set(const std::string& key, bool value) override {
    Put(key, value ? "1" : "0");
  }

  void Remove(const std::string& key) override {
    std::scoped_lock l(m_);
    values_.erase(key);
    Save();
  }

 private:
  std::optional<std::string> Get(const std::string& key) {
    std::scoped_lock l(m_);
    auto it = values_.find(key);
    return it == values_.end() ? std::nullopt : std::optional(it->second);
  }

  void Put(const std::string& key, const std::string& value) {
    std::scoped_lock l(m_);
    values_[key] = value;
    Save();
  }

  /// The folder 0700 and the file 0600 (made empty if there is none), whatever
  /// the umask is and whatever they were.
  void KeepPrivate() const {
#ifndef _WIN32
    std::error_code ec;
    std::filesystem::permissions(std::filesystem::path(path_).parent_path(),
                                 std::filesystem::perms::owner_all, ec);
    int fd = ::open(path_.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0) return;  // Save() says so
    (void)::fchmod(fd, 0600);
    (void)::close(fd);
#endif
  }

  void Save() {
    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(path_).parent_path(), ec);
    KeepPrivate();
    std::ofstream out(path_, std::ios::trunc);
    for (const auto& [k, v] : values_) out << k << '=' << v << '\n';
    if (!out) Log("could not save settings to {}", path_);
  }

  std::string path_;
  std::mutex m_;
  std::map<std::string, std::string> values_;
};

}  // namespace

Store& Store::Shared() {
  static FileStore store;
  return store;
}

}  // namespace spanly::platform
