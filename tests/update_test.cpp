// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/security/update.hpp"

#include <gtest/gtest.h>

#include <string>

#include "core/security/crypto.hpp"

namespace spanly::update
{
namespace
{

// A key made for these tests only (openssl ecparam -name prime256v1), and an
// update file signed with it the way scripts/make-update-file.sh signs one.
constexpr const char* kTestKey =
    "-----BEGIN PUBLIC KEY-----\n"
    "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEifJkwfCOOB+8sVd1m1NcGmjqgniR\n"
    "A0GveEVsDUjG5GyaZj4f9r30nSKXsorveyBerOcqyKZOZk5KG8viAs886w==\n"
    "-----END PUBLIC KEY-----\n";

constexpr const char* kBody =
    "Spanly update 1\n"
    "version 1.3.0\n"
    "page https://example.com/releases/v1.3.0\n"
    "file Spanly-mac.dmg 5 "
    "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824 "
    "https://example.com/Spanly-mac.dmg\n";

constexpr const char* kSignature =
    "signature "
    "30440220022714b464840f6d455cef508108ad1a69145de1fbcd09adaafcfbe8fd79adf2"
    "022077645903ef25aa8c432a04adb01ebba23312f51578e3bed896eceb591a445d5d\n";

Bytes TestKey()
{
  return FromPem(kTestKey).value_or(Bytes{});
}

Version V(const char* text)
{
  return Version::Parse(text).value();
}

TEST(UpdateTest, ReadsVersions)
{
  Version release = V("1.2.3");
  EXPECT_EQ(release.major, 1);
  EXPECT_EQ(release.minor, 2);
  EXPECT_EQ(release.patch, 3);
  EXPECT_TRUE(release.pre.empty());
  EXPECT_TRUE(release.Published());

  Version beta = V("1.2.3-beta.1");
  EXPECT_EQ(beta.pre, (std::vector<std::string>{"beta", "1"}));
  EXPECT_TRUE(beta.Published());

  Version later = V("1.2.3-4-gabc1234");
  EXPECT_TRUE(later.later);
  EXPECT_TRUE(later.pre.empty());
  EXPECT_FALSE(later.Published());

  Version after_beta = V("1.2.3-rc.2-7-g0123abc-dirty");
  EXPECT_EQ(after_beta.pre, (std::vector<std::string>{"rc", "2"}));
  EXPECT_TRUE(after_beta.later);

  EXPECT_TRUE(V("1.2.3-dirty").later);
  EXPECT_FALSE(V("0.0.0-dev").Published());  // a build without git

  for (const char* bad : {"", "1.2", "1.2.3.4", "v1.2.3", "1.2.x", "1.2.3-",
                          "1.2.3-beta..1", "1.2.3-be ta", "1..3"})
  {
    EXPECT_FALSE(Version::Parse(bad)) << bad;
  }
}

TEST(UpdateTest, OrdersVersions)
{
  EXPECT_TRUE(V("1.2.4").NewerThan(V("1.2.3")));
  EXPECT_TRUE(V("1.10.0").NewerThan(V("1.9.9")));
  EXPECT_TRUE(V("2.0.0").NewerThan(V("1.99.99")));
  EXPECT_FALSE(V("1.2.3").NewerThan(V("1.2.3")));
  EXPECT_FALSE(V("1.2.2").NewerThan(V("1.2.3")));
  // Pre-releases come before their release, ordered as semver orders them.
  EXPECT_TRUE(V("1.2.3").NewerThan(V("1.2.3-rc.1")));
  EXPECT_TRUE(V("1.2.3-rc.1").NewerThan(V("1.2.3-beta.2")));
  EXPECT_TRUE(V("1.2.3-beta.10").NewerThan(V("1.2.3-beta.2")));
  EXPECT_TRUE(V("1.2.3-beta.2.1").NewerThan(V("1.2.3-beta.2")));
  EXPECT_TRUE(V("1.2.3-beta").NewerThan(V("1.2.3-2")));
  // A build after a release is newer than it, older than the next.
  EXPECT_TRUE(V("1.2.3-4-gabc1234").NewerThan(V("1.2.3")));
  EXPECT_FALSE(V("1.2.3").NewerThan(V("1.2.3-4-gabc1234")));
  EXPECT_TRUE(V("1.2.4").NewerThan(V("1.2.3-4-gabc1234")));
  EXPECT_TRUE(V("1.2.3").NewerThan(V("0.0.0-dev")));
}

TEST(UpdateTest, ReadsASignedUpdateFile)
{
  std::string text = std::string(kBody) + kSignature;
  auto r = ReadUpdateFile(text, TestKey());
  ASSERT_TRUE(r);
  EXPECT_EQ(r->version_text, "1.3.0");
  EXPECT_TRUE(r->version.NewerThan(V("1.2.9")));
  EXPECT_EQ(r->page, "https://example.com/releases/v1.3.0");
  ASSERT_EQ(r->downloads.size(), 1U);
  const Download* d = r->Find("Spanly-mac.dmg");
  ASSERT_NE(d, nullptr);
  EXPECT_EQ(d->size, 5U);
  EXPECT_EQ(d->url, "https://example.com/Spanly-mac.dmg");
  EXPECT_EQ(r->Find("spanly-windows-x86_64-setup.exe"), nullptr);

  std::string hello = "hello";
  std::string other = "hellO";
  EXPECT_TRUE(Matches(
      ByteView(reinterpret_cast<const uint8_t*>(hello.data()), hello.size()),
      *d));
  EXPECT_FALSE(Matches(
      ByteView(reinterpret_cast<const uint8_t*>(other.data()), other.size()),
      *d));
  EXPECT_FALSE(Matches(ByteView(reinterpret_cast<const uint8_t*>(hello.data()),
                                hello.size() - 1),
                       *d));
}

TEST(UpdateTest, RefusesAnUpdateFileNotSignedByTheKey)
{
  std::string text = std::string(kBody) + kSignature;
  // Changed after signing: the version, then one character of a hash.
  std::string newer = text;
  newer.replace(newer.find("1.3.0"), 5, "9.3.0");
  EXPECT_FALSE(ReadUpdateFile(newer, TestKey()));
  std::string hash = text;
  hash[hash.find("2cf24d")] = '3';
  EXPECT_FALSE(ReadUpdateFile(hash, TestKey()));
  // Another key.
  EXPECT_FALSE(ReadUpdateFile(text, crypto::EcKey().PublicKey()));
  // No signature, or a broken one.
  EXPECT_FALSE(ReadUpdateFile(kBody, TestKey()));
  EXPECT_FALSE(
      ReadUpdateFile(std::string(kBody) + "signature 3044\n", TestKey()));
  EXPECT_FALSE(
      ReadUpdateFile(std::string(kBody) + "signature zz\n", TestKey()));
  // Not a P-256 key at all.
  EXPECT_FALSE(ReadUpdateFile(text, Bytes{1, 2, 3}));
}

std::optional<Release> Parse(const std::string& body)
{
  return ParseUpdateFile(body + "signature 00\n");
}

TEST(UpdateTest, ParsesOnlyWellFormedUpdateFiles)
{
  const std::string head = "Spanly update 1\nversion 1.3.0\npage https://p\n";
  const std::string file =
      "file a.dmg 5 "
      "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824 "
      "https://u\n";
  EXPECT_TRUE(Parse(head));  // no downloads: only its page to offer
  EXPECT_TRUE(Parse(head + file));
  // Lines it doesn't know are for later versions.
  EXPECT_TRUE(Parse(head + "notes something new\n" + file));
  ASSERT_TRUE(Parse(head + file + "\n"));

  EXPECT_FALSE(Parse("Spanly update 2\nversion 1.3.0\npage https://p\n"));
  EXPECT_FALSE(Parse("Spanly update 1\npage https://p\n"));  // no version
  EXPECT_FALSE(Parse("Spanly update 1\nversion 1.3.0\n"));   // no page
  EXPECT_FALSE(Parse(head + "version 1.4.0\n"));             // twice
  EXPECT_FALSE(Parse(head + "page https://q\n"));            // twice
  EXPECT_FALSE(Parse(head + file + file));                   // same name
  EXPECT_FALSE(
      Parse("Spanly update 1\nversion 1.3.0-4-gabcdef\npage "
            "https://p\n"));  // not a published version
  EXPECT_FALSE(Parse(head + "file ../a.dmg 5 " + std::string(64, 'a') +
                     " https://u\n"));  // a name with a path
  EXPECT_FALSE(
      Parse(head + "file .a 5 " + std::string(64, 'a') + " https://u\n"));
  EXPECT_FALSE(Parse(head + "file a.dmg 0 " + std::string(64, 'a') +
                     " https://u\n"));  // empty
  EXPECT_FALSE(Parse(head + "file a.dmg 99999999999 " + std::string(64, 'a') +
                     " https://u\n"));  // too big
  EXPECT_FALSE(Parse(head + "file a.dmg 5 " + std::string(63, 'a') +
                     " https://u\n"));  // not a SHA-256
  EXPECT_FALSE(Parse(head + "file a.dmg 5 " + std::string(64, 'a') +
                     " http://u\n"));  // not https
  EXPECT_FALSE(Parse(head + "file a.dmg 5 " + std::string(64, 'a') + "\n"));
  EXPECT_FALSE(ParseUpdateFile(head + file));  // no signature line
  EXPECT_FALSE(ParseUpdateFile("signature 00\n"));
}

TEST(UpdateTest, ReadsPemKeys)
{
  Bytes key = TestKey();
  ASSERT_EQ(key.size(), 91U);  // P-256 SubjectPublicKeyInfo
  EXPECT_EQ(key[0], 0x30);
  EXPECT_EQ(key.back(), 0xeb);
  EXPECT_FALSE(FromPem(""));
  EXPECT_FALSE(
      FromPem("-----BEGIN PUBLIC KEY-----\nMFk*\n"
              "-----END PUBLIC KEY-----\n"));
  EXPECT_FALSE(
      FromPem("-----BEGIN PUBLIC KEY-----\nMF==kw\n"
              "-----END PUBLIC KEY-----\n"));
}

}  // namespace
}  // namespace spanly::update
