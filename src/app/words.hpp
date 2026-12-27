// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_WORDS_HPP_
#define APP_WORDS_HPP_
// The words for the choices that people make: how the settings keep them, and
// how the command line takes them. Text becomes an enum where it comes in
// (Settings, Options::Parse) and is one everywhere else.

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

#include "core/protocol/protocol.hpp"
#include "platform/platform.hpp"

namespace spanly
{

/// Where the computer's sound plays. kAuto: each app's sound where its
/// frontmost window is (on the computer, or on the device whose display it is
/// on).
enum class Sound : uint8_t
{
  kMac,
  kBoth,
  kDevice,
  kAuto
};

constexpr std::string_view Word(Mode m)
{
  switch (m)
  {
    case Mode::kExtend:
      return "extend";
    case Mode::kMirror:
      return "mirror";
  }
  return {};
}

constexpr std::string_view Word(Quality q)
{
  switch (q)
  {
    case Quality::kAuto:
      return "auto";
    case Quality::kRetina:
      return "retina";
    case Quality::kStandard:
      return "standard";
  }
  return {};
}

constexpr std::string_view Word(Sound s)
{
  switch (s)
  {
    case Sound::kMac:
      return "mac";
    case Sound::kBoth:
      return "both";
    case Sound::kDevice:
      return "device";
    case Sound::kAuto:
      return "auto";
  }
  return {};
}

constexpr std::string_view Word(platform::Placement p)
{
  switch (p)
  {
    case platform::Placement::kRight:
      return "right";
    case platform::Placement::kLeft:
      return "left";
    case platform::Placement::kAbove:
      return "above";
    case platform::Placement::kBelow:
      return "below";
    case platform::Placement::kKeep:
      return "keep";
  }
  return {};
}

constexpr std::string_view Word(platform::Codec c)
{
  switch (c)
  {
    case platform::Codec::kH264:
      return "h264";
    case platform::Codec::kHevc:
      return "hevc";
  }
  return {};
}

/// Every choice, counting from 0.
template <class E>
inline constexpr std::array<E, 0> kEvery{};
template <>
inline constexpr std::array kEvery<Mode>{Mode::kExtend, Mode::kMirror};
template <>
inline constexpr std::array kEvery<Quality>{Quality::kAuto, Quality::kRetina,
                                            Quality::kStandard};
template <>
inline constexpr std::array kEvery<Sound>{Sound::kMac, Sound::kBoth,
                                          Sound::kDevice, Sound::kAuto};
template <>
inline constexpr std::array kEvery<platform::Placement>{
    platform::Placement::kRight, platform::Placement::kLeft,
    platform::Placement::kAbove, platform::Placement::kBelow,
    platform::Placement::kKeep};
template <>
inline constexpr std::array kEvery<platform::Codec>{platform::Codec::kH264,
                                                    platform::Codec::kHevc};

/// The choice with this word; none if there isn't one.
template <class E>
constexpr std::optional<E> FromWord(std::string_view word)
{
  static_assert(Word(static_cast<E>(kEvery<E>.size())).empty(),
                "kEvery leaves out a choice");
  auto it = std::ranges::find(kEvery<E>, word, [](E e) { return Word(e); });
  return it == kEvery<E>.end() ? std::nullopt : std::optional(*it);
}

}  // namespace spanly

#endif  // APP_WORDS_HPP_
