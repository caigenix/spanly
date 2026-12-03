// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_LOG_HPP_
#define SRC_CORE_LOG_HPP_
#include <format>
#include <string>
#include <utility>

namespace spanly {

/// Write "[HH:MM:SS] message" to stderr and the log file (see SetLogFile).
void LogLine(const std::string& message);

template <class... Args>
void Log(std::format_string<Args...> fmt, Args&&... args) {
  LogLine(std::format(fmt, std::forward<Args>(args)...));
}

/// Also append log lines to this file (e.g. ~/Library/Logs/Spanly.log).
void SetLogFile(const std::string& path);

/// Off: nothing goes to stderr (the fuzzers, which log millions of lines
/// otherwise).
void SetLogToStderr(bool on);

}  // namespace spanly

#endif  // SRC_CORE_LOG_HPP_
