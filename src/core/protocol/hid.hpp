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

#include <bitset>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace spanly::hid
{

/// In Key, where a system has no such key: this on the Mac (0 is A there), 0
/// elsewhere.
constexpr uint16_t kNoMac = 0xFFFF;

/// One key in every system's terms.
struct Key
{
  uint16_t usage;    // USB HID usage, keyboard page
  uint16_t mac;      // macOS virtual key code (kVK_*), or kNoMac
  uint16_t windows;  // Windows scan code (0xE0xx extended), or 0
  uint16_t evdev;    // Linux evdev code (KEY_*), or 0
};

// Modifiers (left, then right): Control, Shift, Alt/Option, GUI (Command,
// Windows key, Meta).
constexpr uint16_t kLeftControl = 0xE0;
constexpr uint16_t kLeftShift = 0xE1;
constexpr uint16_t kLeftAlt = 0xE2;
constexpr uint16_t kLeftGui = 0xE3;
constexpr uint16_t kRightControl = 0xE4;
constexpr uint16_t kRightShift = 0xE5;
constexpr uint16_t kRightAlt = 0xE6;
constexpr uint16_t kRightGui = 0xE7;
constexpr bool IsModifier(uint16_t usage)
{
  return usage >= kLeftControl && usage <= kRightGui;
}

/// The keys down now, a bit each.
class KeySet
{
 public:
  /// Whether that changed anything.
  bool Add(uint16_t usage) { return Set(usage, true); }
  bool Remove(uint16_t usage) { return Set(usage, false); }
  bool Contains(uint16_t usage) const
  {
    return usage < kUsages && down_[usage];
  }
  /// Each one; `f` may remove them.
  template <class F>
  void ForEach(F f) const
  {
    for (size_t usage = 0; usage < kUsages; ++usage)
    {
      if (down_[usage])
      {
        f(static_cast<uint16_t>(usage));
      }
    }
  }

 private:
  static constexpr size_t kUsages = 256;  // the page has no keys past 0xE7

  bool Set(uint16_t usage, bool down)
  {
    if (usage >= kUsages || down_[usage] == down)
    {
      return false;
    }
    down_[usage] = down;
    return true;
  }
  std::bitset<kUsages> down_;
};

std::optional<Key> ByUsage(uint16_t usage);
std::optional<Key> ByMac(uint16_t mac_key_code);
std::optional<Key> ByWindows(uint16_t scan_code);
std::optional<Key> ByEvdev(uint16_t code);

}  // namespace spanly::hid

#endif  // CORE_PROTOCOL_HID_HPP_
