// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The settings file on Linux, which holds the pairing secrets: only this user
// may read it, whatever the umask is.
#include <gtest/gtest.h>
#include <sys/stat.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "platform/platform.hpp"

namespace spanly::platform {

/// In place of the system's: a folder of the test's own, as it would be with
/// the settings in it readable by everyone.
std::string ConfigDirectory() {
  static const std::string kDirectory = [] {
    std::string base =
        (std::filesystem::temp_directory_path() / "spanly-test-XXXXXX")
            .string();
    if (!mkdtemp(base.data())) return base;
    std::string config = base + "/spanly";
    std::filesystem::create_directory(config);
    std::ofstream(config + "/settings") << "wifi=1\n";
    (void)::chmod(config.c_str(), 0755);
    (void)::chmod((config + "/settings").c_str(), 0644);
    return config;
  }();
  return kDirectory;
}

namespace {

unsigned Mode(const std::string& path) {
  return static_cast<unsigned>(std::filesystem::status(path).permissions()) &
         0777U;
}

TEST(FileStoreTest, OnlyThisUserReadsTheSettings) {
  std::string folder = ConfigDirectory(), file = folder + "/settings";
  ASSERT_EQ(Mode(folder), 0755U);
  ASSERT_EQ(Mode(file), 0644U);
  mode_t before = ::umask(0);  // the least private there is

  // Opening the settings closes a file that others could read.
  Store& store = Store::Shared();
  EXPECT_EQ(Mode(folder), 0700U);
  EXPECT_EQ(Mode(file), 0600U);
  EXPECT_TRUE(store.Boolean("wifi").value_or(false));

  // So does making them anew.
  std::filesystem::remove_all(folder);
  store.Set("name", std::string("Studio"));
  EXPECT_EQ(Mode(folder), 0700U);
  EXPECT_EQ(Mode(file), 0600U);
  std::ifstream in(file);
  std::string all((std::istreambuf_iterator<char>(in)), {});
  EXPECT_EQ(all, "name=Studio\nwifi=1\n");

  (void)::umask(before);
  std::filesystem::remove_all(std::filesystem::path(folder).parent_path());
}

}  // namespace
}  // namespace spanly::platform
