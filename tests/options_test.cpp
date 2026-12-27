// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The command line, and the words for the choices it and the settings take.
#include "app/options.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "app/words.hpp"

namespace spanly
{
namespace
{

struct Parsed
{
  std::optional<Options> options;
  int exit_code = -1;  // not set
};

Parsed Parse(std::initializer_list<std::string> args)
{
  std::vector<std::string> all{"spanly"};
  all.insert(all.end(), args);
  std::vector<char*> argv;
  argv.reserve(all.size());
  std::ranges::transform(
      all, std::back_inserter(argv),
      // cppcheck-suppress constParameterReference ; argv is char*, as main's
      [](std::string& a) { return a.data(); });
  Parsed p;
  p.options =
      Options::Parse(static_cast<int>(argv.size()), argv.data(), p.exit_code);
  return p;
}

TEST(OptionsTest, TakesTheWordsForItsChoices)
{
  auto none = Parse({});
  ASSERT_TRUE(none.options.has_value());
  EXPECT_EQ(none.options->codec, platform::Codec::kHevc);
  EXPECT_FALSE(none.options->position.has_value());
  auto both = Parse({"--position", "left", "--codec", "h264", "--stats"});
  ASSERT_TRUE(both.options.has_value());
  EXPECT_EQ(both.options->position, platform::Placement::kLeft);
  EXPECT_EQ(both.options->codec, platform::Codec::kH264);
  EXPECT_TRUE(both.options->stats);
}

TEST(OptionsTest, SaysSoWhenAWordIsNoneOfThem)
{
  auto position = Parse({"--position", "lfet"});
  EXPECT_FALSE(position.options.has_value());
  EXPECT_EQ(position.exit_code, 2);
  auto codec = Parse({"--codec", "av1"});
  EXPECT_FALSE(codec.options.has_value());
  EXPECT_EQ(codec.exit_code, 2);
}

TEST(OptionsTest, SaysWhichOptionLacksItsValue)
{
  testing::internal::CaptureStderr();
  auto fps = Parse({"--fps"});
  std::string said = testing::internal::GetCapturedStderr();
  EXPECT_FALSE(fps.options.has_value());
  EXPECT_EQ(fps.exit_code, 2);
  EXPECT_NE(said.find("--fps needs a value"), std::string::npos) << said;
  EXPECT_EQ(said.find("unknown option"), std::string::npos) << said;
}

TEST(OptionsTest, PointsToHelpForAnUnknownOption)
{
  testing::internal::CaptureStderr();
  auto typo = Parse({"--sttas"});
  std::string said = testing::internal::GetCapturedStderr();
  EXPECT_FALSE(typo.options.has_value());
  EXPECT_EQ(typo.exit_code, 2);
  EXPECT_NE(said.find("unknown option --sttas"), std::string::npos) << said;
  EXPECT_NE(said.find("--help"), std::string::npos) << said;
}

template <class E>
void ExpectEveryWordReadsBack()
{
  for (E choice : kEvery<E>)
  {
    EXPECT_EQ(FromWord<E>(Word(choice)), choice);
  }
  EXPECT_FALSE(FromWord<E>("").has_value());
  EXPECT_FALSE(FromWord<E>("none of them").has_value());
}

TEST(WordsTest, EveryChoiceReadsBack)
{
  ExpectEveryWordReadsBack<Mode>();
  ExpectEveryWordReadsBack<Quality>();
  ExpectEveryWordReadsBack<Sound>();
  ExpectEveryWordReadsBack<platform::Placement>();
  ExpectEveryWordReadsBack<platform::Codec>();
}

}  // namespace
}  // namespace spanly
