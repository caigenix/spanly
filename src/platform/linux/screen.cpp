// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/linux/screen.hpp"

#include <map>
#include <mutex>

#include "core/env.hpp"

namespace spanly::platform::screen {

namespace {

/// The sessions open now, by display id. Never destroyed: the main screen's
/// session (display.cpp) unregisters itself while exit() runs the static
/// destructors, in an order C++ leaves open, and this would otherwise be gone
/// by then.
struct Registry {
  std::mutex lock;
  std::map<uint32_t, Session*> sessions;
};

Registry& Sessions() {
  static auto& registry = *new Registry;
  return registry;
}

}  // namespace

/// A Wayland session has the portal, even with an X server beside it
/// (Xwayland), which sees only X apps; an X server alone is X11, whatever
/// logind calls the session (startx from a console is "tty").
bool OnX11() {
  static const bool kX11 = !Env("WAYLAND_DISPLAY") &&
                           Env("XDG_SESSION_TYPE") != "wayland" &&
                           Env("DISPLAY").has_value();
  return kX11;
}

Session* SessionFor(uint32_t display_id) {
  Registry& r = Sessions();
  std::scoped_lock l(r.lock);
  auto it = r.sessions.find(display_id);
  return it == r.sessions.end() ? nullptr : it->second;
}

void RegisterSession(Session* s) {
  Registry& r = Sessions();
  std::scoped_lock l(r.lock);
  r.sessions[s->Id()] = s;
}

void UnregisterSession(Session* s) {
  Registry& r = Sessions();
  std::scoped_lock l(r.lock);
  std::erase_if(r.sessions, [s](const auto& e) { return e.second == s; });
}

}  // namespace spanly::platform::screen
