// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_MENU_CHOICES_HPP_
#define APP_MENU_CHOICES_HPP_
// Building blocks for the menu (menu.cpp, menu_display.cpp): a set of choices
// with the current one checked.

#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "platform/platform.hpp"

namespace spanly
{

/// (value, title) pairs, the titles in the user's language.
template <class T>
using ChoiceList = std::vector<std::pair<T, std::string>>;

/// One item per choice, the current one checked; picking one calls `choose`
/// with its value.
template <class T>
std::vector<platform::MenuItem> Choices(
    const ChoiceList<T>& options, std::type_identity_t<T> current,
    const std::type_identity_t<std::function<void(T)>>& choose)
{
  std::vector<platform::MenuItem> items;
  items.reserve(options.size());
  for (const auto& [value, title] : options)
  {
    // Std::function owns it (analyzer false positive)
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    std::function<void()> pick = [choose, value] { choose(value); };
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    items.push_back(
        platform::MenuItem::Item(title, std::move(pick), value == current));
  }
  return items;
}

}  // namespace spanly

#endif  // APP_MENU_CHOICES_HPP_
