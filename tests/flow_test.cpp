// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/protocol/flow.hpp"

#include <gtest/gtest.h>

namespace spanly
{
namespace
{

TEST(FlowControlTest, LimitsFramesInFlightUntilAcked)
{
  FlowControl f;
  f.Reset(3);
  for (int i = 0; i < 3; ++i)
  {
    EXPECT_FALSE(f.TooManyInFlight());
    f.RegisterFrame(Clock::now());
  }
  EXPECT_TRUE(f.TooManyInFlight());
  EXPECT_TRUE(f.Acked(2).has_value());
  EXPECT_FALSE(f.TooManyInFlight());
  EXPECT_FALSE(f.Acked(1).has_value());  // older than the last ACK
}

TEST(FlowControlTest, AdaptsTheBitrate)
{
  FlowControl::Window bad{20, 120, 10};
  EXPECT_EQ(AdaptBitrate(20, 20, bad), 15.0);
  FlowControl::Window good{60, 30, 0};
  auto up = AdaptBitrate(10, 20, good);
  ASSERT_TRUE(up.has_value());
  EXPECT_NEAR(*up, 11.0, 0.01);
  // Already at the ceiling.
  EXPECT_FALSE(AdaptBitrate(20, 20, good).has_value());
}

}  // namespace
}  // namespace spanly
