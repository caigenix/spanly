// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_SECURITY_UPDATE_HPP_
#define CORE_SECURITY_UPDATE_HPP_
// New versions of Spanly (docs/usage.md, "Updates"). Each release has an update
// file, spanly-update.txt, made and signed by the release workflow
// (scripts/make-update-file.sh) with a P-256 key whose public half is built
// into the app (packaging/update-key.pem). It is text, one field per line:
//
//   Spanly update 1
//   version 1.3.0
//   page https://github.com/caigenix/spanly/releases/tag/v1.3.0
//   file Spanly-mac.dmg 4194304 <SHA-256, hex> https://.../Spanly-mac.dmg
//   file ...
//   signature <ECDSA P-256 signature of every byte above this line, DER, hex>
//
// Spanly installs a download only if the file is signed by that key, its
// version is newer than Spanly's own, and the download has the size and
// SHA-256 the file gives. Lines it doesn't know are skipped, so later versions
// can add some.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly::update
{

/// A version as Spanly writes them (cmake/Version.cmake): a release 1.2.3, a
/// pre-release 1.2.3-beta.1, or a build of later code: 1.2.3-4-gabc1234 (git
/// describe: 4 commits after v1.2.3), maybe ending -dirty (changed files).
struct Version
{
  int major = 0;
  int minor = 0;
  int patch = 0;
  /// A pre-release's dot-separated parts ("beta", "1"); none for a release.
  std::vector<std::string> pre;
  /// Built from code after this version: newer than it, older than the next.
  bool later = false;

  static std::optional<Version> Parse(std::string_view text);
  /// A release or pre-release as published, not a build of other code (nor
  /// 0.0.0-dev, a build without git).
  bool Published() const;
  /// Ordered as semver orders them, with a later build after its version.
  bool NewerThan(const Version& other) const;
};

/// One download of a release.
struct Download
{
  std::string name;  // e.g. Spanly-mac.dmg: letters, digits, '.', '-', '_'
  uint64_t size = 0;
  Bytes sha256;
  std::string url;  // https:// (or file://, to try an update locally)
};

/// What an update file says about a release.
struct Release
{
  Version version;
  std::string version_text;  // as written, e.g. 1.3.0
  std::string page;          // its release notes and downloads
  std::vector<Download> downloads;

  const Download* Find(std::string_view name) const;
};

/// The release an update file describes, if the file is well formed and
/// signed with `public_key` (X.509 SubjectPublicKeyInfo).
std::optional<Release> ReadUpdateFile(std::string_view text,
                                      ByteView public_key);
/// The same without checking the signature (tests, fuzzing).
std::optional<Release> ParseUpdateFile(std::string_view text);

/// The DER bytes of a PEM public key ("-----BEGIN PUBLIC KEY-----" ...).
std::optional<Bytes> FromPem(std::string_view pem);

/// Whether `data` is the download: its size and SHA-256.
bool Matches(ByteView data, const Download& d);

}  // namespace spanly::update

#endif  // CORE_SECURITY_UPDATE_HPP_
