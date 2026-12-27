// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The settings file on Linux, which holds the pairing secrets: only this user
// may read it, whatever the umask is; and what is saved is what is read back,
// whatever is in it.
#include "platform/common/file_store.hpp"

#include <gtest/gtest.h>
#include <sys/stat.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "core/security/paired.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

/// In place of the system's: a folder of the test's own, as it would be with
/// the settings in it readable by everyone.
std::string ConfigDirectory()
{
  static const std::string kDirectory = [] {
    std::string base =
        (std::filesystem::temp_directory_path() / "spanly-test-XXXXXX")
            .string();
    if (!mkdtemp(base.data()))
    {
      return base;
    }
    std::string config = base + "/spanly";
    std::filesystem::create_directory(config);
    std::ofstream(config + "/settings") << "wifi=1\n";
    (void)::chmod(config.c_str(), 0755);
    (void)::chmod((config + "/settings").c_str(), 0644);
    return config;
  }();
  return kDirectory;
}

namespace
{

unsigned Mode(const std::string& path)
{
  return static_cast<unsigned>(std::filesystem::status(path).permissions()) &
         0777U;
}

TEST(FileStoreTest, OnlyThisUserReadsTheSettings)
{
  std::string folder = ConfigDirectory();
  std::string file = folder + "/settings";
  ASSERT_EQ(Mode(folder), 0755U);
  ASSERT_EQ(Mode(file), 0644U);
  mode_t before = ::umask(0);  // the least private there is

  // Opening the settings closes a file that others could read.
  const auto store = Store::Create();
  EXPECT_EQ(Mode(folder), 0700U);
  EXPECT_EQ(Mode(file), 0600U);
  EXPECT_TRUE(store->Boolean("wifi").value_or(false));

  // So does making them anew.
  std::filesystem::remove_all(folder);
  store->Set("name", std::string("Studio"));
  EXPECT_EQ(Mode(folder), 0700U);
  EXPECT_EQ(Mode(file), 0600U);
  std::ifstream in(file);
  std::string all((std::istreambuf_iterator<char>(in)), {});
  EXPECT_EQ(all, "name=Studio\nwifi=1\n");

  (void)::umask(before);
  std::filesystem::remove_all(std::filesystem::path(folder).parent_path());
}

/// A settings file of a test's own, gone with it.
class SettingsFileTest : public ::testing::Test
{
 protected:
  void SetUp() override
  {
    std::string base =
        (std::filesystem::temp_directory_path() / "spanly-file-XXXXXX")
            .string();
    ASSERT_NE(mkdtemp(base.data()), nullptr);
    folder_ = base;
  }
  void TearDown() override { std::filesystem::remove_all(folder_); }

  std::string File() const { return folder_ + "/settings"; }
  void Write(const std::string& text) const
  {
    std::ofstream(File(), std::ios::binary) << text;
  }

 private:
  std::string folder_;
};

TEST_F(SettingsFileTest, EveryValueComesBackAsItWasAndTouchesNoOther)
{
  std::string all;  // every byte there is
  for (int c = 0; c < 256; ++c)
  {
    all += static_cast<char>(c);
  }
  const auto values =
      std::to_array<std::string>({all, "", "Tab\nwifi=0", "a\r\nb\n",
                                  "C:\\new\\0a", "\\", "a=b=c", "แท็บเล็ต"});
  for (const auto& value : values)
  {
    {
      auto store = OpenFileStore(File());
      store->Set("computerId", Bytes(16, 7));
      store->Set("deviceName", value);
      store->Set("wifi", true);
    }
    auto store = OpenFileStore(File());
    EXPECT_EQ(store->String("deviceName"), value);
    EXPECT_EQ(store->Data("computerId"), Bytes(16, 7));
    EXPECT_EQ(store->Boolean("wifi"), true);
  }
}

TEST_F(SettingsFileTest, EveryPairedDeviceIsThereAfterARestart)
{
  constexpr std::array kIds = {"0101010101010101010101010101010a",
                               "0202020202020202020202020202020b",
                               "0303030303030303030303030303030c"};
  std::vector<Bytes> secrets;
  {
    auto store = OpenFileStore(File());
    PairedDevices list(
        "", [&](const std::string& s) { store->Set("pairedDevices", s); });
    std::ranges::transform(
        kIds, std::back_inserter(secrets),
        [&](const char* id) { return list.Pair(id, "Tab", "SERIAL", false); });
  }
  for (int restart = 0; restart < 2; ++restart)
  {
    auto store = OpenFileStore(File());
    PairedDevices list(store->String("pairedDevices").value_or(""), {});
    ASSERT_EQ(list.List().size(), 3U);
    for (size_t i = 0; i < secrets.size(); ++i)
    {
      EXPECT_EQ(list.SecretFor(kIds[i]), secrets[i]);
    }
    store->Set("wifi", false);  // written again
  }
}

TEST_F(SettingsFileTest, DataThatIsNotHexIsAsIfUnset)
{
  Write("a=zz\nb=0g\nc=012\nd=+1\ne= 1\nf=0aFF\ng=\n");
  auto store = OpenFileStore(File());
  for (const char* key : {"a", "b", "c", "d", "e", "none"})
  {
    EXPECT_FALSE(store->Data(key).has_value()) << key;
  }
  EXPECT_EQ(store->Data("f"), (Bytes{0x0a, 0xff}));
  EXPECT_EQ(store->Data("g"), Bytes{});
}

TEST_F(SettingsFileTest, ReadsWhatEarlierVersionsWrote)
{
  Write("deviceName=Pixel Tablet\nposition=left\npath=C:\\x\\\nwifi=1\n");
  auto store = OpenFileStore(File());
  EXPECT_EQ(store->String("deviceName"), "Pixel Tablet");
  EXPECT_EQ(store->String("position"), "left");
  EXPECT_EQ(store->String("path"), "C:\\x\\");
  EXPECT_EQ(store->Boolean("wifi"), true);
}

}  // namespace
}  // namespace spanly::platform
