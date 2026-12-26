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

namespace spanly::remote_key {

// Android's KeyEvent.KEYCODE_*.
constexpr uint16_t kUp = 19, kDown = 20, kLeft = 21, kRight = 22, kTab = 61,
                   kEnter = 66, kBackspace = 67, kForwardDelete = 112;
/// What Android does wherever it is (its global actions).
constexpr uint8_t kBack = 1, kHome = 2, kRecents = 3;

inline FixedBytes<3> AndroidKey(uint16_t code) {
  return FixedBytes<3>().U8(KeyEvent::kAndroidKey).U16(code);
}

inline FixedBytes<2> Global(uint8_t action) {
  return FixedBytes<2>().U8(KeyEvent::kGlobal).U8(action);
}

/// UTF-8 to type: a key's characters, of which there are few.
inline FixedBytes<kMaxInputLength> Text(std::string_view utf8) {
  FixedBytes<kMaxInputLength> payload;
  payload.U8(KeyEvent::kText);
  for (char c : utf8.substr(0, kMaxText)) payload.U8(static_cast<uint8_t>(c));
  return payload;
}

/// Characters that a key press gives but nobody types: control characters
/// (Return, Tab and Escape are keys of their own) and DEL.
constexpr bool IsControl(uint32_t c) {
  constexpr uint32_t kDel = 127;
  return c < ' ' || c == kDel;
}

}  // namespace spanly::remote_key

#endif  // CORE_PROTOCOL_REMOTE_KEY_HPP_
