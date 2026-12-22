// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_HID_HPP_
#define CORE_PROTOCOL_HID_HPP_
// Keys as they travel (KEY kind 3, PROTOCOL.md "Input"): USB HID usages on the
// keyboard page (0x07), which name a key's place on the keyboard, not the
// character it types. The receiving computer applies its own layout, as it
// does for its own keyboard. This table maps them to and from each system's
// own key codes: macOS virtual key codes (kVK_*), Windows scan codes (set 1;
// 0xE0xx for extended keys) and Linux evdev codes (KEY_*).

#include <cstdint>
#include <optional>

namespace spanly::hid {

/// One key in every system's terms; 0xFFFF / 0 where a system has none.
struct Key {
  uint16_t usage;    // USB HID usage, keyboard page
  uint16_t mac;      // macOS virtual key code (kVK_*), 0xFFFF: none
  uint16_t windows;  // Windows scan code (0xE0xx extended), 0: none
  uint16_t evdev;    // Linux evdev code (KEY_*), 0: none
};

// Modifiers (left, then right): Control, Shift, Alt/Option, GUI (Command,
// Windows key, Meta).
constexpr uint16_t kLeftControl = 0xE0, kLeftShift = 0xE1, kLeftAlt = 0xE2,
                   kLeftGui = 0xE3, kRightControl = 0xE4, kRightShift = 0xE5,
                   kRightAlt = 0xE6, kRightGui = 0xE7;
constexpr bool IsModifier(uint16_t usage) {
  return usage >= kLeftControl && usage <= kRightGui;
}

std::optional<Key> ByUsage(uint16_t usage);
std::optional<Key> ByMac(uint16_t mac_key_code);
std::optional<Key> ByWindows(uint16_t scan_code);
std::optional<Key> ByEvdev(uint16_t code);

}  // namespace spanly::hid

#endif  // CORE_PROTOCOL_HID_HPP_
