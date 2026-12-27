// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Displays on macOS, and the virtual one sized to the device: the private
// CGVirtualDisplay API (macOS 11+, the same classes BetterDisplay and
// Chromium's test harness use).
#include <CoreGraphics/CoreGraphics.h>
#include <dispatch/dispatch.h>

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/mac/mac_desktop.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

using mac::BlockObject;
using mac::Cls;
using mac::Make;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::ToString;

std::unique_ptr<Desktop> Desktop::Create(Store&)
{
  return std::make_unique<MacDesktop>();
}

DisplayId MacDesktop::Main()
{
  return CGMainDisplayID();
}

std::optional<std::pair<int, int>> MacDesktop::Pixels(DisplayId id) const
{
  CGDisplayModeRef mode = CGDisplayCopyDisplayMode(id);
  if (!mode)
  {
    return std::nullopt;
  }
  std::pair<int, int> px{static_cast<int>(CGDisplayModeGetPixelWidth(mode)),
                         static_cast<int>(CGDisplayModeGetPixelHeight(mode))};
  CGDisplayModeRelease(mode);
  return px;
}

Rect MacDesktop::Bounds(DisplayId id) const
{
  CGRect b = CGDisplayBounds(id);
  return {b.origin.x, b.origin.y, b.size.width, b.size.height};
}

Point CursorLocation()
{
  CGEventRef e = CGEventCreate(nullptr);
  CGPoint p = CGEventGetLocation(e);
  CFRelease(e);
  return {p.x, p.y};
}

Point MacDesktop::Cursor() const
{
  return CursorLocation();
}

std::optional<DisplayId> MacDesktop::Named(const std::string& fragment) const
{
  Pool pool;
  Obj screens = Send(Cls("NSScreen"), "screens");
  auto n = Send<uint64_t>(screens, "count");
  for (uint64_t i = 0; i < n; ++i)
  {
    Obj screen = Send(screens, "objectAtIndex:", i);
    std::string name = ToString(Send(screen, "localizedName"));
    std::string a = name;
    std::string b = fragment;
    std::ranges::transform(a, a.begin(), ::tolower);
    std::ranges::transform(b, b.begin(), ::tolower);
    if (!a.contains(b))
    {
      continue;
    }
    Obj number = Send(Send(screen, "deviceDescription"),
                      "objectForKey:", NsString("NSScreenNumber"));
    return Send<unsigned>(number, "unsignedIntValue");
  }
  return std::nullopt;
}

namespace
{

/// Below this many dots per inch (a computer's monitor, not a device's
/// screen), the desktop is the screen's own size, one point per pixel.
constexpr int kLowDpi = 150;

class MacVirtualDisplay : public VirtualDisplay
{
 public:
  MacVirtualDisplay(Ref display, int w, int h, bool hi_dpi, int refresh,
                    int scale)
      : display_(std::move(display)),
        w_(w),
        h_(h),
        hi_dpi_(hi_dpi),
        refresh_(refresh),
        scale_(scale)
  {}

  /// Points per pixel of the device's screen, each way: 2 for a device (its
  /// screen is dense), 1 for a monitor.
  static int ScaleFor(int dpi) { return dpi > 0 && dpi < kLowDpi ? 1 : 2; }

  DisplayId Id() const override
  {
    return Send<unsigned>(display_.get(), "displayID");
  }
  int DeviceW() const override { return w_; }
  int DeviceH() const override { return h_; }
  bool HiDpi() const override { return hi_dpi_; }
  int Refresh() const override { return refresh_; }

  /// On a device the desktop "looks like" half its resolution either way; with
  /// hiDPI macOS renders it at 2x (the device's full resolution), which is just
  /// sharper. On a monitor (`scale` 1) it is the monitor's own size.
  static bool Apply(Obj display, int w, int h, bool hi_dpi, int refresh,
                    int scale)
  {
    Pool pool;
    Ref settings(Make("CGVirtualDisplaySettings"));
    Send<void>(settings.get(), "setHiDPI:", hi_dpi && scale == 2 ? 1U : 0U);
    Obj mode = Send(
        Send(Send(Cls("CGVirtualDisplayMode"), "alloc"),
             "initWithWidth:height:refreshRate:",
             static_cast<unsigned>(w / scale), static_cast<unsigned>(h / scale),
             static_cast<double>(refresh)),
        "autorelease");
    Send<void>(settings.get(),
               "setModes:", Send(Cls("NSArray"), "arrayWithObject:", mode));
    return Send<BOOL>(display, "applySettings:", settings.get());
  }

  bool Resize(int w, int h) override
  {
    if (!Apply(display_.get(), w, h, hi_dpi_, refresh_, scale_))
    {
      return false;
    }
    w_ = w;
    h_ = h;
    return true;
  }

  void SelectMode() override
  {
    // Points.
    auto w = static_cast<size_t>(w_ / scale_);
    auto h = static_cast<size_t>(h_ / scale_);
    bool retina = hi_dpi_ && scale_ == 2;
    // pixels
    size_t pw = retina ? static_cast<size_t>(w_) : w;
    size_t ph = retina ? static_cast<size_t>(h_) : h;
    std::array<const void*, 1> keys = {
        kCGDisplayShowDuplicateLowResolutionModes};
    std::array<const void*, 1> values = {kCFBooleanTrue};
    CFDictionaryRef opts = CFDictionaryCreate(
        nullptr, keys.data(), values.data(), 1, &kCFTypeDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks);
    CFArrayRef modes = CGDisplayCopyAllDisplayModes(Id(), opts);
    CFRelease(opts);
    bool found = false;
    for (CFIndex i = 0; modes && i < CFArrayGetCount(modes) && !found; ++i)
    {
      // CFArray hands out const pointers to the objects it holds.
      const void* value = CFArrayGetValueAtIndex(modes, i);
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
      auto* mode = static_cast<CGDisplayModeRef>(const_cast<void*>(value));
      if (CGDisplayModeGetWidth(mode) == w &&
          CGDisplayModeGetHeight(mode) == h &&
          CGDisplayModeGetPixelWidth(mode) == pw &&
          CGDisplayModeGetPixelHeight(mode) == ph)
      {
        CGDisplaySetDisplayMode(Id(), mode, nullptr);
        found = true;
      }
    }
    if (modes)
    {
      CFRelease(modes);
    }
    if (!found)
    {
      Log("no {}x{} mode ({}x{} pixels) found for the virtual display", w, h,
          pw, ph);
    }
  }

  void Place(Placement position, const std::vector<DisplayId>& others) override
  {
    CGRect main = CGDisplayBounds(CGMainDisplayID());
    CGRect taken = main;
    for (DisplayId o : others)
    {
      if (o != Id())
      {
        taken = CGRectUnion(taken, CGDisplayBounds(o));
      }
    }
    CGRect me = CGDisplayBounds(Id());
    CGPoint origin{};
    switch (position)
    {
      case Placement::kRight:
        origin = {CGRectGetMaxX(taken), main.origin.y};
        break;
      case Placement::kLeft:
        origin = {taken.origin.x - me.size.width, main.origin.y};
        break;
      case Placement::kAbove:
        origin = {CGRectGetMidX(main) - me.size.width / 2,
                  taken.origin.y - me.size.height};
        break;
      case Placement::kBelow:
        origin = {CGRectGetMidX(main) - me.size.width / 2,
                  CGRectGetMaxY(taken)};
        break;
      case Placement::kKeep:
        return;
    }
    if (CGPointEqualToPoint(me.origin, origin))
    {
      return;
    }
    CGDisplayConfigRef config = nullptr;
    if (CGBeginDisplayConfiguration(&config) != kCGErrorSuccess)
    {
      return;
    }
    CGConfigureDisplayOrigin(config, Id(), static_cast<int32_t>(origin.x),
                             static_cast<int32_t>(origin.y));
    if (CGCompleteDisplayConfiguration(config, kCGConfigurePermanently) !=
        kCGErrorSuccess)
    {
      Log("could not move the virtual display");
    }
  }

 private:
  Ref display_;
  int w_;
  int h_;
  bool hi_dpi_;  // as asked for (a monitor gets 1x either way)
  int refresh_;  // Hz
  int scale_;
};

}  // namespace

std::unique_ptr<VirtualDisplay> MacDesktop::MakeDisplay(int w, int h, int dpi,
                                                        bool hi_dpi,
                                                        uint32_t serial,
                                                        int refresh)
{
  Pool pool;
  Ref d(Make("CGVirtualDisplayDescriptor"));
  if (!d)
  {
    return nullptr;
  }
  Send<void>(d.get(),
             "setQueue:", reinterpret_cast<Obj>(dispatch_get_main_queue()));
  Send<void>(d.get(), "setName:", NsString("Spanly"));
  // HiDPI twins of a mode are only offered when the backing store may be 2x the
  // mode; the long side in both directions lets the same display turn portrait
  // later.
  auto long_side = static_cast<unsigned>(std::max(w, h) * 2);
  Send<void>(d.get(), "setMaxPixelsWide:", long_side);
  Send<void>(d.get(), "setMaxPixelsHigh:", long_side);
  auto mm = [dpi](int px) {
    constexpr double kMillimetersPerInch = 25.4;
    return static_cast<double>(px) / static_cast<double>(std::max(dpi, 1)) *
           kMillimetersPerInch;
  };
  Send<void>(d.get(), "setSizeInMillimeters:", CGSizeMake(mm(w), mm(h)));
  // "SD"
  constexpr unsigned kVendorId = 0x5344;
  constexpr unsigned kProductId = 1;
  Send<void>(d.get(), "setVendorID:", kVendorId);
  Send<void>(d.get(), "setProductID:", kProductId);
  Send<void>(d.get(), "setSerialNum:", serial);
  void (^terminated)(Obj, Obj) = ^(Obj, Obj) {
    Log("virtual display terminated");
  };  // NOLINT(readability/braces): ends a block literal
  Send<void>(d.get(), "setTerminationHandler:", BlockObject(terminated));
  Ref display(Send(Send(Cls("CGVirtualDisplay"), "alloc"),
                   "initWithDescriptor:", d.get()));
  if (!display)
  {
    return nullptr;
  }
  int scale = MacVirtualDisplay::ScaleFor(dpi);
  // A display faster than the standard where macOS takes it.
  if (refresh > kStandardRefresh &&
      !MacVirtualDisplay::Apply(display.get(), w, h, hi_dpi, refresh, scale))
  {
    refresh = kStandardRefresh;
  }
  if (refresh <= kStandardRefresh)
  {
    refresh = kStandardRefresh;
    if (!MacVirtualDisplay::Apply(display.get(), w, h, hi_dpi, refresh, scale))
    {
      return nullptr;
    }
  }
  return std::make_unique<MacVirtualDisplay>(std::move(display), w, h, hi_dpi,
                                             refresh, scale);
}

}  // namespace spanly::platform
