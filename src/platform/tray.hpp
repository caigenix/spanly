// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_TRAY_HPP_
#define PLATFORM_TRAY_HPP_
// The menu bar or tray icon and its menu, as each operating system provides
// them (platform.hpp).

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace spanly::platform
{

/// One entry in the menu, rebuilt each time it opens (the platform draws it).
// NOLINTNEXTLINE(misc-no-recursion): copying a menu copies its submenus
struct MenuItem
{
  enum class Kind
  {
    kAction,
    kLabel,
    kSeparator,
    kSubmenu
  };
  Kind kind = Kind::kAction;
  std::string title;
  bool checked = false;
  bool enabled = true;
  bool bold = false;
  std::string key;  // keyboard shortcut, e.g. "q"
  std::function<void()> action;
  std::vector<MenuItem> children;

  static MenuItem Item(std::string title, std::function<void()> action,
                       bool checked = false, bool enabled = true)
  {
    return {Kind::kAction,
            std::move(title),
            checked,
            enabled,
            false,
            {},
            std::move(action),
            {}};
  }
  static MenuItem Label(std::string title, bool bold = false)
  {
    return {Kind::kLabel, std::move(title), false, false, bold, {}, {}, {}};
  }
  static MenuItem Separator()
  {
    return {Kind::kSeparator, {}, false, true, false, {}, {}, {}};
  }
  static MenuItem Submenu(std::string title, std::vector<MenuItem> children)
  {
    return {Kind::kSubmenu,     std::move(title), false, true, false, {}, {},
            std::move(children)};
  }
};

enum class TrayState
{
  kIdle,
  kStreaming,
  kWarning
};

class Tray
{
 public:
  /// `build` makes the menu each time it opens (main thread).
  static std::unique_ptr<Tray> Create(
      std::function<std::vector<MenuItem>()> build);
  virtual ~Tray() = default;
  /// `tip` is what the menu's first line says (“Streaming to …”), in the
  /// user's language: the icon's tooltip, and what screen readers read for it
  /// after “Spanly”.
  virtual void SetState(TrayState state, const std::string& tip) = 0;
};

}  // namespace spanly::platform

#endif  // PLATFORM_TRAY_HPP_
