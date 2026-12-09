// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_APP_MENU_CHOICES_HPP_
#define SRC_APP_MENU_CHOICES_HPP_
// Building blocks for the menu (menu.cpp, menu_display.cpp): a set of choices
// with the current one checked.

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "app/i18n.hpp"
#include "platform/platform.hpp"

namespace spanly {

/// (value, title) pairs.
using ChoiceList = std::vector<std::pair<std::string, std::string>>;

/// The titles in the user's language.
inline ChoiceList Translated(ChoiceList choices) {
  for (auto& [value, title] : choices) title = Tr(title);
  return choices;
}

/// One item per choice, the current one checked; picking one calls `choose`
/// with its value.
inline std::vector<platform::MenuItem> Choices(
    const ChoiceList& options, const std::string& current,
    const std::function<void(const std::string&)>& choose) {
  std::vector<platform::MenuItem> items;
  items.reserve(options.size());
  for (const auto& [value, title] : options) {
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

#endif  // SRC_APP_MENU_CHOICES_HPP_
