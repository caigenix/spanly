// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// usbmuxd's messages (core/link/usbmux.hpp): the header and the plists, as
// Apple's daemon writes and reads them.
#include "core/link/usbmux.hpp"

#include <gtest/gtest.h>

#include <string>

namespace spanly {
namespace {

TEST(UsbMuxTest, PacketHeaderIsLittleEndian) {
  Bytes p = usbmux::Packet("<x/>", 7);
  ASSERT_EQ(p.size(), 20U);
  EXPECT_EQ(p[0], 20);  // whole length, header included
  EXPECT_EQ(p[4], 1);   // version: plist
  EXPECT_EQ(p[8], 8);   // message: plist
  EXPECT_EQ(p[12], 7);  // tag
  EXPECT_EQ(p[16], '<');
}

TEST(UsbMuxTest, WritesAndReadsPlists) {
  std::string plist = usbmux::Plist({{"MessageType", "Connect"}},
                                    {{"DeviceID", 42}, {"PortNumber", 12906}});
  EXPECT_NE(plist.find("<key>MessageType</key><string>Connect</string>"),
            std::string::npos);
  EXPECT_EQ(usbmux::String(plist, "MessageType"), "Connect");
  EXPECT_EQ(usbmux::Integer(plist, "PortNumber"), 12906);
  EXPECT_FALSE(usbmux::Integer(plist, "MessageType").has_value());
  EXPECT_FALSE(usbmux::String(plist, "Missing").has_value());
  EXPECT_EQ(usbmux::String(usbmux::Plist({{"Name", "a<b&c"}}, {}), "Name"),
            "a&lt;b&amp;c");  // kept escaped, as written
}

TEST(UsbMuxTest, ReadsAnAttachedEvent) {
  // As usbmuxd sends it: the device's properties nested in a dictionary.
  std::string event =
      "<plist version=\"1.0\"><dict><key>DeviceID</key><integer>3</integer>"
      "<key>MessageType</key><string>Attached</string><key>Properties</key>"
      "<dict><key>ConnectionType</key><string>USB</string>"
      "<key>DeviceID</key><integer>3</integer><key>SerialNumber</key>"
      "<string>00008110-001A2B3C4D5E6F70</string></dict></dict></plist>";
  EXPECT_EQ(usbmux::String(event, "MessageType"), "Attached");
  EXPECT_EQ(usbmux::Integer(event, "DeviceID"), 3);
  EXPECT_EQ(usbmux::String(event, "ConnectionType"), "USB");
  EXPECT_EQ(usbmux::String(event, "SerialNumber"), "00008110-001A2B3C4D5E6F70");
}

}  // namespace
}  // namespace spanly
