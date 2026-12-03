// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/log.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <mutex>

#ifndef _WIN32
#include <fcntl.h>

#include <string>
#endif

namespace spanly {
namespace {
std::mutex g_lock;
FILE* g_file = nullptr;
bool g_stderr = true;
}  // namespace

void SetLogFile(const std::string& path) {
  std::scoped_lock l(g_lock);
  if (g_file) (void)std::fclose(g_file);
#ifdef _WIN32
  if (fopen_s(&g_file, path.c_str(), "a") != 0) g_file = nullptr;
#else
  // Only this user may read it (it names devices and networks).
  int fd =
      ::open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
  g_file = fd >= 0 ? fdopen(fd, "a") : nullptr;
#endif
}

void SetLogToStderr(bool on) {
  std::scoped_lock l(g_lock);
  g_stderr = on;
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
  char stamp[16];
  (void)std::strftime(stamp, sizeof stamp, "%H:%M:%S", &t);
  std::scoped_lock l(g_lock);
  if (g_stderr) (void)std::fprintf(stderr, "[%s] %s\n", stamp, message.c_str());
  if (g_file) {
    (void)std::fprintf(g_file, "[%s] %s\n", stamp, message.c_str());
    (void)std::fflush(g_file);
  }
}

}  // namespace spanly
