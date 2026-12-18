// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Displays on Linux. On Wayland they come from the desktop portal: the virtual
// monitor (extend) or the main one (mirror), each a PipeWire stream, its node
// the display id. On X11 there is the main monitor alone (mirror; x11.hpp).
// 0 is "the main screen", opened on first use.
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/linux/portal.hpp"
#include "platform/linux/screen.hpp"
#include "platform/linux/x11.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

using portal::PortalSession;

namespace {

// The main screen's session (mirror mode), main thread.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
std::unique_ptr<screen::Session> g_main;

class PortalDisplay : public VirtualDisplay {
 public:
  PortalDisplay(std::unique_ptr<PortalSession> s, int w, int h)
      : s_(std::move(s)), w_(w), h_(h) {}
  DisplayId Id() const override { return s_->Id(); }
  int TabletW() const override { return w_; }
  int TabletH() const override { return h_; }
  bool HiDpi() const override { return false; }
  /// The virtual monitor takes the size the capture asks for (see capture.cpp).
  bool Resize(int w, int h) override {
    w_ = w;
    h_ = h;
    return true;
  }
  void SelectMode() override {}
  void Place(const std::string&, const std::vector<DisplayId>&) override {
  }  // the desktop's settings decide

 private:
  std::unique_ptr<PortalSession> s_;
  int w_, h_;
};

}  // namespace

/// Never asked on X11 (Supports(Feature::kExtend) is false there).
std::unique_ptr<VirtualDisplay> VirtualDisplay::Create(int tablet_w,
                                                       int tablet_h, int, bool,
                                                       uint32_t, int) {
  if (screen::OnX11()) return nullptr;
  auto s = PortalSession::Open(true);
  if (!s) return nullptr;
  return std::make_unique<PortalDisplay>(std::move(s), tablet_w, tablet_h);
}

/// Each capture starts here, so on X11 it follows the main monitor's changes.
DisplayId MainDisplay() {
  if (!g_main) {
    if (screen::OnX11()) {
      g_main = x11::OpenMain();
    } else {
      g_main = PortalSession::Open(false);
    }
  }
  if (!g_main) return 0;
  g_main->Update();
  return g_main->Id();
}

std::optional<std::pair<int, int>> DisplayPixels(DisplayId id) {
  if (const auto* s = screen::SessionFor(id))
    return std::pair{s->Width(), s->Height()};
  return std::nullopt;
}

/// On Wayland pointer positions go to the stream itself, so each display is
/// its own coordinate space; on X11 it is the monitor's place on the screen.
Rect DisplayBounds(DisplayId id) {
  const auto* s = screen::SessionFor(id);
  return s ? s->Bounds() : Rect{};
}

std::optional<DisplayId> DisplayNamed(const std::string&) {
  return std::nullopt;  // the portal chooses (in mirror mode, the user does)
}

/// Unknown under Wayland, where the portal draws the cursor into the stream.
Point CursorLocation() {
  if (g_main) {
    if (auto p = g_main->CursorPosition()) return *p;
  }
  return {-1, -1};
}

}  // namespace spanly::platform
