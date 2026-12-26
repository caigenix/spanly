// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/log.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <mutex>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/stat.h>

#include <string>
#endif

namespace spanly {
namespace {

/// Never destroyed: threads that outlive main (the links, the UDP receiver)
/// may log while exit() runs the static destructors, and on macOS locking a
/// destroyed mutex throws.
struct Sink {
  std::mutex lock;
  FILE* file = nullptr;
  bool to_stderr = true;
};

Sink& Out() {
  static auto& sink = *new Sink;
  return sink;
}

}  // namespace

void SetLogFile(const std::string& path) {
  Sink& out = Out();
  std::scoped_lock l(out.lock);
  if (out.file) (void)std::fclose(out.file);
#ifdef _WIN32
  if (fopen_s(&out.file, path.c_str(), "a") != 0) out.file = nullptr;
#else
  // Only this user may read it (it names devices and networks).
  constexpr mode_t kOnlyOwner = S_IRUSR | S_IWUSR;
  int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC,
                  kOnlyOwner);
  out.file = fd >= 0 ? fdopen(fd, "a") : nullptr;
#endif
}

// cppcheck-suppress unusedFunction ; the fuzz targets call it
void SetLogToStderr(bool on) {
  Sink& out = Out();
  std::scoped_lock l(out.lock);
  out.to_stderr = on;
}

void LogLine(const std::string& message) {
  std::time_t now =
      std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
  std::tm t{};
#ifdef _WIN32
  localtime_s(&t, &now);
#else
  localtime_r(&now, &t);
#endif
  char stamp[sizeof "HH:MM:SS"];
  (void)std::strftime(stamp, sizeof stamp, "%H:%M:%S", &t);
  Sink& out = Out();
  std::scoped_lock l(out.lock);
  if (out.to_stderr)
    (void)std::fprintf(stderr, "[%s] %s\n", stamp, message.c_str());
  if (out.file) {
    (void)std::fprintf(out.file, "[%s] %s\n", stamp, message.c_str());
    (void)std::fflush(out.file);
  }
}

}  // namespace spanly
