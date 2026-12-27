// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Displays on Linux. On Wayland they come from the desktop portal: the virtual
// monitor (extend) or the main one (mirror), each a PipeWire stream, its node
// the display id. On X11 there is the main monitor alone (mirror; x11.hpp).
// 0 is "the main screen", opened on first use.
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/linux/linux_desktop.hpp"
#include "platform/linux/portal.hpp"
#include "platform/linux/screen.hpp"
#include "platform/linux/x11.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

using portal::PortalSession;

namespace
{

class PortalDisplay : public VirtualDisplay
{
 public:
  PortalDisplay(std::unique_ptr<PortalSession> s, int w, int h)
      : s_(std::move(s)), w_(w), h_(h)
  {}
  DisplayId Id() const override { return s_->Id(); }
  int DeviceW() const override { return w_; }
  int DeviceH() const override { return h_; }
  bool HiDpi() const override { return false; }
  /// The virtual monitor takes the size the capture asks for (see capture.cpp).
  bool Resize(int w, int h) override
  {
    w_ = w;
    h_ = h;
    return true;
  }
  void SelectMode() override {}
  void Place(Placement, const std::vector<DisplayId>&) override {
  }  // the desktop's settings decide

 private:
  std::unique_ptr<PortalSession> s_;
  int w_;
  int h_;
};

}  // namespace

std::unique_ptr<Desktop> Desktop::Create(Store& store)
{
  return std::make_unique<LinuxDesktop>(store);
}

/// Never asked on X11 (Supports(Feature::kExtend) is false there).
std::unique_ptr<VirtualDisplay> LinuxDesktop::MakeDisplay(int device_w,
                                                          int device_h, int,
                                                          bool, uint32_t, int)
{
  if (screen::OnX11())
  {
    return nullptr;
  }
  auto s = PortalSession::Open(true, screens_, store_);
  if (!s)
  {
    return nullptr;
  }
  return std::make_unique<PortalDisplay>(std::move(s), device_w, device_h);
}

/// Each capture starts here, so on X11 it follows the main monitor's changes.
DisplayId LinuxDesktop::Main()
{
  if (!main_)
  {
    if (screen::OnX11())
    {
      main_ = x11::OpenMain(screens_);
    }
    else
    {
      main_ = PortalSession::Open(false, screens_, store_);
    }
  }
  if (!main_)
  {
    return 0;
  }
  main_->Update();
  return main_->Id();
}

std::optional<std::pair<int, int>> LinuxDesktop::Pixels(DisplayId id) const
{
  if (const auto* s = screens_->Find(id))
  {
    return std::pair{s->Width(), s->Height()};
  }
  return std::nullopt;
}

/// On Wayland pointer positions go to the stream itself, so each display is
/// its own coordinate space; on X11 it is the monitor's place on the screen.
Rect LinuxDesktop::Bounds(DisplayId id) const
{
  const auto* s = screens_->Find(id);
  return s ? s->Bounds() : Rect{};
}

std::optional<DisplayId> LinuxDesktop::Named(const std::string&) const
{
  return std::nullopt;  // the portal chooses (in mirror mode, the user does)
}

/// Unknown under Wayland, where the portal draws the cursor into the stream.
Point LinuxDesktop::Cursor() const
{
  if (main_)
  {
    if (auto p = main_->CursorPosition())
    {
      return *p;
    }
  }
  return {-1, -1};
}

}  // namespace spanly::platform
