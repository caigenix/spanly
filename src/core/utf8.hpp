// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_UTF8_HPP_
#define CORE_UTF8_HPP_
// UTF-8 text, a character at a time.

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace spanly
{

/// Takes the next character (its code point) off the front of `text`, which
/// must not be empty. A character that is cut short ends with the text.
constexpr uint32_t NextCodePoint(std::string_view& text)
{
  // The first byte says how many follow, each with 6 bits more.
  constexpr unsigned kTwo = 0xC0;
  constexpr unsigned kThree = 0xE0;
  constexpr unsigned kFour = 0xF0;
  constexpr unsigned kAscii = 0x80;
  constexpr unsigned kNextBits = 6;
  constexpr unsigned kNextMask = (1U << kNextBits) - 1;
  constexpr unsigned kByte = 0xFF;
  auto byte = [&text](size_t i) { return static_cast<uint8_t>(text[i]); };
  unsigned first = byte(0);
  size_t length = 1;
  if (first >= kTwo)
  {
    length = first >= kFour ? 4 : first >= kThree ? 3 : 2;
  }
  uint32_t c =
      first < kAscii || length == 1 ? first : first & (kByte >> (length + 1));
  for (size_t i = 1; i < length && i < text.size(); ++i)
  {
    c = c << kNextBits | (byte(i) & kNextMask);
  }
  text.remove_prefix(length < text.size() ? length : text.size());
  return c;
}

}  // namespace spanly

#endif  // CORE_UTF8_HPP_
