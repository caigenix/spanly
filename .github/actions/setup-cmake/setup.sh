#!/usr/bin/env bash
# Copyright 2026 Prachya Saechua (Caigenix)
#
# Puts CMake and Ninja on the PATH (action.yml). Nothing is downloaded when the runner already has
# exactly these versions, or when an earlier job left them in a self-hosted runner's tool folder.
#
# There is no Actions cache on purpose: on GitHub's runners, restoring one took as long as this
# download, on every OS.
#
# To move to a newer release, change the versions and every SHA-256 below: Kitware publishes
# CMake's with each release (cmake-<version>-SHA-256.txt); Ninja's come from its release files.
set -euo pipefail

CMAKE_VERSION=4.4.6
NINJA_VERSION=1.13.2

case "$RUNNER_OS-$RUNNER_ARCH" in
  Linux-X64)
    cmake_file=linux-x86_64.tar.gz cmake_sha=6d70949b8a8c62c17cab98491393f25c416928ef55dabd200082a3a62714fe2c
    ninja_file=ninja-linux.zip ninja_sha=5749cbc4e668273514150a80e387a957f933c6ed3f5f11e03fb30955e2bbead6 ;;
  Linux-ARM64)
    cmake_file=linux-aarch64.tar.gz cmake_sha=ea5acf4417ff97ff7fc6f3428d7e0784818e60f27de644b48a65b569d072d4f1
    ninja_file=ninja-linux-aarch64.zip ninja_sha=fd2cacc8050a7f12a16a2e48f9e06fca5c14fc4c2bee2babb67b58be17a607fc ;;
  macOS-*)
    cmake_file=macos-universal.tar.gz cmake_sha=74b500ff75fee53923b87a83699b31a01dd9381893ad19a9c7efe053757169b1
    ninja_file=ninja-mac.zip ninja_sha=c99048673aa765960a99cf10c6ddb9f1fad506099ff0a0e137ad8960a88f321b ;;
  Windows-X64)
    cmake_file=windows-x86_64.zip cmake_sha=fb1f767933b9a3c4676599457844abbd8e02c2ad5d363adb60883257836d9938
    ninja_file=ninja-win.zip ninja_sha=07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65 ;;
  *) echo "::error::setup-cmake has no CMake and Ninja for a $RUNNER_OS $RUNNER_ARCH runner"; exit 1 ;;
esac
cmake_name="cmake-$CMAKE_VERSION-${cmake_file%%.*}"
cmake_bin="$cmake_name/bin"
[[ "$RUNNER_OS" == macOS ]] && cmake_bin="$cmake_name/CMake.app/Contents/bin"

unix_path() { if [[ "$RUNNER_OS" == Windows ]]; then cygpath -u "$1"; else echo "$1"; fi; }
native_path() { if [[ "$RUNNER_OS" == Windows ]]; then cygpath -w "$1"; else echo "$1"; fi; }

# A self-hosted runner keeps its tool folder between jobs. GitHub's runners start empty every time.
root="$RUNNER_TOOL_CACHE"
[[ "${RUNNER_ENVIRONMENT:-}" == github-hosted ]] && root="$RUNNER_TEMP"
dir="$(unix_path "$root")/setup-cmake/cmake-$CMAKE_VERSION-ninja-$NINJA_VERSION-$RUNNER_ARCH"

# Whether $1 on the PATH prints exactly version $2.
has() { command -v "$1" > /dev/null && [[ "$("$1" --version | head -n 1 | tr -d '\r')" == "$2" ]]; }

# Download $1 to $2 and stop unless its SHA-256 is $3.
fetch() {
  curl -fsSL --retry 3 -o "$2" "$1"
  local sum
  if command -v sha256sum > /dev/null; then sum=$(sha256sum < "$2"); else sum=$(shasum -a 256 < "$2"); fi
  if [[ "${sum%% *}" != "$3" ]]; then
    echo "::error::$1 has SHA-256 ${sum%% *}, not the expected $3"
    exit 1
  fi
}

# Unpack $1 into $2 without CMake's manual and its GUI, which take over half of the time and space.
# Windows' own tar (bsdtar) reads zip files too, much faster than PowerShell's Expand-Archive.
unpack() {
  local skip=(--exclude '*/doc/cmake*' --exclude '*/man/man*' --exclude '*/bin/cmake-gui*')
  case "$RUNNER_OS-$1" in
    Windows-*) "$(unix_path "$SYSTEMROOT")/System32/tar.exe" -xf "$(native_path "$1")" -C "$(native_path "$2")" "${skip[@]}" ;;
    *.zip) unzip -q -o "$1" -d "$2" ;;
    *) tar -xzf "$1" -C "$2" "${skip[@]}" ;;
  esac
}

# Download and unpack both into $dir. They are put together beside it and moved there whole, so that
# another job on the same machine never finds half of them.
install() {
  mkdir -p "$(dirname "$dir")"
  local cmake_job
  part=$(mktemp -d "$dir.XXXXXX")
  trap 'rm -rf "$part"' EXIT # what a failed download leaves; nothing once it is in place
  mkdir "$part/ninja"
  fetch "https://github.com/Kitware/CMake/releases/download/v$CMAKE_VERSION/cmake-$CMAKE_VERSION-$cmake_file" "$part/$cmake_file" "$cmake_sha" &
  cmake_job=$!
  fetch "https://github.com/ninja-build/ninja/releases/download/v$NINJA_VERSION/$ninja_file" "$part/$ninja_file" "$ninja_sha"
  wait "$cmake_job"
  unpack "$part/$cmake_file" "$part"
  unpack "$part/$ninja_file" "$part/ninja"
  rm "$part/$cmake_file" "$part/$ninja_file"
  touch "$part/complete"
  [[ -f "$dir/complete" ]] || mv "$part" "$dir"
}

if has cmake "cmake version $CMAKE_VERSION" && has ninja "$NINJA_VERSION"; then
  echo "The runner already has CMake $CMAKE_VERSION and Ninja $NINJA_VERSION"
  exit 0
fi
if [[ -f "$dir/complete" ]]; then
  echo "CMake $CMAKE_VERSION and Ninja $NINJA_VERSION are here from an earlier job"
else
  install
fi
native_path "$dir/$cmake_bin" >> "$GITHUB_PATH"
native_path "$dir/ninja" >> "$GITHUB_PATH"
PATH="$dir/$cmake_bin:$dir/ninja:$PATH"
if ! has cmake "cmake version $CMAKE_VERSION" || ! has ninja "$NINJA_VERSION"; then
  echo "::error::$dir doesn't hold a working CMake $CMAKE_VERSION and Ninja $NINJA_VERSION"
  exit 1
fi
echo "CMake $CMAKE_VERSION and Ninja $NINJA_VERSION are on the PATH"
