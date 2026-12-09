// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Displays on Linux come from the desktop portal: the virtual monitor (extend)
// or the main one (mirror), each a PipeWire stream. Display ids are PipeWire
// node ids; 0 is "the main screen", opened on first use.
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/linux/portal.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

using portal::PortalSession;

namespace {

// The main screen's session (mirror mode), main thread.
std::unique_ptr<PortalSession> g_main;

class PortalDisplay : public VirtualDisplay {
 public:
  PortalDisplay(std::unique_ptr<PortalSession> s, int w, int h)
      : s_(std::move(s)), w_(w), h_(h) {}
  DisplayId Id() const override { return s_->Node(); }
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

std::unique_ptr<VirtualDisplay> VirtualDisplay::Create(int w, int h, int, bool,
                                                       uint32_t, int) {
  auto s = PortalSession::Open(true);
  if (!s) return nullptr;
  return std::make_unique<PortalDisplay>(std::move(s), w, h);
}

DisplayId MainDisplay() {
  if (!g_main) g_main = PortalSession::Open(false);
  return g_main ? g_main->Node() : 0;
}

std::optional<std::pair<int, int>> DisplayPixels(DisplayId id) {
  if (const auto* s = portal::SessionFor(id))
    return std::pair{s->Width(), s->Height()};
  return std::nullopt;
}

/// Pointer positions go to the stream itself, so each display is its own
/// coordinate space.
Rect DisplayBounds(DisplayId id) {
  auto px = DisplayPixels(id);
  return px ? Rect{0, 0, static_cast<double>(px->first),
                   static_cast<double>(px->second)}
            : Rect{};
}

std::optional<DisplayId> DisplayNamed(const std::string&) {
  return std::nullopt;  // the portal chooses (in mirror mode, the user does)
}

Point CursorLocation() {
  // Unknown under Wayland; the cursor is drawn into the stream.
  return {-1, -1};
}

}  // namespace spanly::platform
