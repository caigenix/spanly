// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/linux/screen.hpp"

#include <map>
#include <mutex>

#include "core/env.hpp"

namespace spanly::platform::screen {

/// A Wayland session has the portal, even with an X server beside it
/// (Xwayland), which sees only X apps; an X server alone is X11, whatever
/// logind calls the session (startx from a console is "tty").
bool OnX11() {
  static const bool kX11 = !Env("WAYLAND_DISPLAY") &&
                           Env("XDG_SESSION_TYPE") != "wayland" &&
                           Env("DISPLAY").has_value();
  return kX11;
}

Session* Screens::Find(uint32_t display_id) const {
  std::scoped_lock l(m_);
  auto it = sessions_.find(display_id);
  return it == sessions_.end() ? nullptr : it->second;
}

void Screens::Add(Session& s) {
  std::scoped_lock l(m_);
  sessions_[s.Id()] = &s;
}

void Screens::Remove(const Session& s) {
  std::scoped_lock l(m_);
  std::erase_if(sessions_, [&s](const auto& e) { return e.second == &s; });
}

}  // namespace spanly::platform::screen
