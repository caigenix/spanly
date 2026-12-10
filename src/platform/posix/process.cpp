// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Running helper programs on macOS and Linux (e.g. wpctl and pactl for the
// speakers on Linux, or the one that opens Spanly again after an update).
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iterator>
#include <string>
#include <vector>

#include "core/env.hpp"
#include "platform/platform.hpp"

// Not declared by every libc.
// NOLINTNEXTLINE(readability-redundant-declaration)
extern char** environ;

namespace spanly::platform {

namespace {

/// argv for posix_spawn: `path`, then `args`, then null. The pointers are into
/// the strings, which outlive the call.
std::vector<char*> Argv(const std::string& path,
                        const std::vector<std::string>& args) {
  std::vector<char*> argv;
  argv.push_back(const_cast<char*>(path.c_str()));
  std::ranges::transform(
      args, std::back_inserter(argv),
      [](const std::string& a) { return const_cast<char*>(a.c_str()); });
  argv.push_back(nullptr);
  return argv;
}

}  // namespace

std::string RunProcess(const std::string& path,
                       const std::vector<std::string>& args, int* status) {
  if (status) *status = -1;
  std::array<int, 2> out{};
  if (pipe(out.data()) != 0) return {};
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_adddup2(&actions, out[1], 1);
  posix_spawn_file_actions_adddup2(&actions, out[1], 2);
  posix_spawn_file_actions_addclose(&actions, out[0]);
  std::vector<char*> argv = Argv(path, args);
  pid_t pid = 0;
  int err =
      posix_spawn(&pid, path.c_str(), &actions, nullptr, argv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  close(out[1]);
  std::string output;
  if (err == 0) {
    std::array<char, 4096> buf{};
    ssize_t n = 0;
    while ((n = read(out[0], buf.data(), buf.size())) > 0)
      output.append(buf.data(), static_cast<size_t>(n));
    int code = 0;
    if (waitpid(pid, &code, 0) == pid && WIFEXITED(code) && status)
      *status = WEXITSTATUS(code);
  }
  close(out[0]);
  return output;
}

bool SpawnDetached(const std::string& path,
                   const std::vector<std::string>& args) {
  posix_spawnattr_t attr;
  posix_spawnattr_init(&attr);
  // Its own session: launchd ends an agent's whole process group with it.
  posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSID);
  std::vector<char*> argv = Argv(path, args);
  pid_t pid = 0;
  int err =
      posix_spawn(&pid, path.c_str(), nullptr, &attr, argv.data(), environ);
  posix_spawnattr_destroy(&attr);
  return err == 0;
}

std::string HomeDirectory() { return Env("HOME").value_or("/"); }

}  // namespace spanly::platform
