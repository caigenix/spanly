// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_REMOTE_KEY_HPP_
#define CORE_PROTOCOL_REMOTE_KEY_HPP_
// REMOTE_KEY payloads (PROTOCOL.md): what the keyboard and the buttons of the
// window showing the device's screen do there.

#include <algorithm>
#include <cstdint>
#include <string_view>

#include "core/protocol/payload.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly::remote_key
{

// Android's KeyEvent.KEYCODE_*.
constexpr uint16_t kUp = 19;
constexpr uint16_t kDown = 20;
constexpr uint16_t kLeft = 21;
constexpr uint16_t kRight = 22;
constexpr uint16_t kTab = 61;
constexpr uint16_t kEnter = 66;
constexpr uint16_t kBackspace = 67;
constexpr uint16_t kForwardDelete = 112;
/// What Android does wherever it is (its global actions).
enum class Action : uint8_t
{
  kBack = 1,
  kHome = 2,
  kRecents = 3
};
constexpr bool Known(Action a)
{
  switch (a)
  {
    case Action::kBack:
    case Action::kHome:
    case Action::kRecents:
      return true;
  }
  return false;
}

inline FixedBytes<3> AndroidKey(uint16_t code)
{
  return FixedBytes<3>().U8(KeyEvent::Kind::kAndroidKey).U16(code);
}

inline FixedBytes<2> Global(Action action)
{
  return FixedBytes<2>().U8(KeyEvent::Kind::kGlobal).U8(action);
}

/// UTF-8 to type: a key's characters, of which there are few.
inline FixedBytes<kMaxInputLength> Text(std::string_view utf8)
{
  FixedBytes<kMaxInputLength> payload;
  payload.U8(KeyEvent::Kind::kText);
  for (char c : utf8.substr(0, kMaxText))
  {
    payload.U8(static_cast<uint8_t>(c));
  }
  return payload;
}

/// Characters that a key press gives but nobody types: control characters
/// (Return, Tab and Escape are keys of their own) and DEL.
constexpr bool IsControl(uint32_t c)
{
  constexpr uint32_t kDel = 127;
  return c < ' ' || c == kDel;
}

}  // namespace spanly::remote_key

#endif  // CORE_PROTOCOL_REMOTE_KEY_HPP_
