// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// Displays on macOS, and the virtual one sized to the tablet: the private
// CGVirtualDisplay API (macOS 11+, the same classes BetterDisplay and
// Chromium's test harness use).
#include <CoreGraphics/CoreGraphics.h>
#include <dispatch/dispatch.h>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

using mac::BlockObject;
using mac::Cls;
using mac::Make;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::ToString;

DisplayId MainDisplay() { return CGMainDisplayID(); }

std::optional<std::pair<int, int>> DisplayPixels(DisplayId id) {
  CGDisplayModeRef mode = CGDisplayCopyDisplayMode(id);
  if (!mode) return std::nullopt;
  std::pair<int, int> px{static_cast<int>(CGDisplayModeGetPixelWidth(mode)),
                         static_cast<int>(CGDisplayModeGetPixelHeight(mode))};
  CGDisplayModeRelease(mode);
  return px;
}

Rect DisplayBounds(DisplayId id) {
  CGRect b = CGDisplayBounds(id);
  return {b.origin.x, b.origin.y, b.size.width, b.size.height};
}

Point CursorLocation() {
  CGEventRef e = CGEventCreate(nullptr);
  CGPoint p = CGEventGetLocation(e);
  CFRelease(e);
  return {p.x, p.y};
}

std::optional<DisplayId> DisplayNamed(const std::string& fragment) {
  Pool pool;
  Obj screens = Send(Cls("NSScreen"), "screens");
  auto n = Send<uint64_t>(screens, "count");
  for (uint64_t i = 0; i < n; ++i) {
    Obj screen = Send(screens, "objectAtIndex:", i);
    std::string name = ToString(Send(screen, "localizedName"));
    std::string a = name, b = fragment;
    std::ranges::transform(a, a.begin(), ::tolower);
    std::ranges::transform(b, b.begin(), ::tolower);
    if (a.find(b) == std::string::npos) continue;
    Obj number = Send(Send(screen, "deviceDescription"),
                      "objectForKey:", NsString("NSScreenNumber"));
    return Send<unsigned>(number, "unsignedIntValue");
  }
  return std::nullopt;
}

namespace {

class MacVirtualDisplay : public VirtualDisplay {
 public:
  MacVirtualDisplay(Ref display, int w, int h, bool hi_dpi)
      : display_(std::move(display)), w_(w), h_(h), hi_dpi_(hi_dpi) {}

  DisplayId Id() const override {
    return Send<unsigned>(display_.get(), "displayID");
  }
  int TabletW() const override { return w_; }
  int TabletH() const override { return h_; }
  bool HiDpi() const override { return hi_dpi_; }

  /// The desktop "looks like" half the tablet's resolution either way; with
  /// hiDPI macOS renders it at 2x (the tablet's full resolution), which is just
  /// sharper.
  static bool Apply(Obj display, int w, int h, bool hi_dpi) {
    Pool pool;
    Ref settings(Make("CGVirtualDisplaySettings"));
    Send<void>(settings.get(), "setHiDPI:", hi_dpi ? 1U : 0U);
    Obj mode = Send(
        Send(Send(Cls("CGVirtualDisplayMode"), "alloc"),
             "initWithWidth:height:refreshRate:", static_cast<unsigned>(w / 2),
             static_cast<unsigned>(h / 2), 60.0),
        "autorelease");
    Send<void>(settings.get(),
               "setModes:", Send(Cls("NSArray"), "arrayWithObject:", mode));
    return Send<BOOL>(display, "applySettings:", settings.get());
  }

  bool Resize(int w, int h) override {
    if (!Apply(display_.get(), w, h, hi_dpi_)) return false;
    w_ = w;
    h_ = h;
    return true;
  }

  void SelectMode() override {
    // Points.
    auto w = static_cast<size_t>(w_ / 2), h = static_cast<size_t>(h_ / 2);
    size_t pw = hi_dpi_ ? static_cast<size_t>(w_) : w,
           ph = hi_dpi_ ? static_cast<size_t>(h_) : h;  // pixels
    const void* keys[] = {kCGDisplayShowDuplicateLowResolutionModes};
    const void* values[] = {kCFBooleanTrue};
    CFDictionaryRef opts = CFDictionaryCreate(nullptr, keys, values, 1,
                                              &kCFTypeDictionaryKeyCallBacks,
                                              &kCFTypeDictionaryValueCallBacks);
    CFArrayRef modes = CGDisplayCopyAllDisplayModes(Id(), opts);
    CFRelease(opts);
    bool found = false;
    for (CFIndex i = 0; modes && i < CFArrayGetCount(modes) && !found; ++i) {
      auto mode = static_cast<CGDisplayModeRef>(
          const_cast<void*>(CFArrayGetValueAtIndex(modes, i)));
      if (CGDisplayModeGetWidth(mode) == w &&
          CGDisplayModeGetHeight(mode) == h &&
          CGDisplayModeGetPixelWidth(mode) == pw &&
          CGDisplayModeGetPixelHeight(mode) == ph) {
        CGDisplaySetDisplayMode(Id(), mode, nullptr);
        found = true;
      }
    }
    if (modes) CFRelease(modes);
    if (!found) {
      Log("no {}x{} mode ({}x{} pixels) found for the virtual display", w, h,
          pw, ph);
    }
  }

  void Place(const std::string& position,
             const std::vector<DisplayId>& others) override {
    if (position == "keep") return;
    CGRect main = CGDisplayBounds(CGMainDisplayID());
    CGRect taken = main;
    for (DisplayId o : others) {
      if (o != Id()) taken = CGRectUnion(taken, CGDisplayBounds(o));
    }
    CGRect me = CGDisplayBounds(Id());
    CGPoint origin;
    if (position == "left") {
      origin = {taken.origin.x - me.size.width, main.origin.y};
    } else if (position == "above") {
      origin = {CGRectGetMidX(main) - me.size.width / 2,
                taken.origin.y - me.size.height};
    } else if (position == "below") {
      origin = {CGRectGetMidX(main) - me.size.width / 2, CGRectGetMaxY(taken)};
    } else {
      origin = {CGRectGetMaxX(taken), main.origin.y};
    }
    if (CGPointEqualToPoint(me.origin, origin)) return;
    CGDisplayConfigRef config = nullptr;
    if (CGBeginDisplayConfiguration(&config) != kCGErrorSuccess) return;
    CGConfigureDisplayOrigin(config, Id(), static_cast<int32_t>(origin.x),
                             static_cast<int32_t>(origin.y));
    if (CGCompleteDisplayConfiguration(config, kCGConfigurePermanently) !=
        kCGErrorSuccess) {
      Log("could not move the virtual display");
    }
  }

 private:
  Ref display_;
  int w_, h_;
  bool hi_dpi_;
};

}  // namespace

std::unique_ptr<VirtualDisplay> VirtualDisplay::Create(int w, int h, int dpi,
                                                       bool hi_dpi,
                                                       uint32_t serial) {
  Pool pool;
  Ref d(Make("CGVirtualDisplayDescriptor"));
  if (!d) return nullptr;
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
    return static_cast<double>(px) / static_cast<double>(std::max(dpi, 1)) *
           25.4;
  };
  Send<void>(d.get(), "setSizeInMillimeters:", CGSizeMake(mm(w), mm(h)));
  Send<void>(d.get(), "setVendorID:", 0x5344U);  // "SD"
  Send<void>(d.get(), "setProductID:", 0x0001U);
  Send<void>(d.get(), "setSerialNum:", serial);
  void (^terminated)(Obj, Obj) = ^(Obj, Obj) {
    Log("virtual display terminated");
  };  // NOLINT(readability/braces): ends a block literal
  Send<void>(d.get(), "setTerminationHandler:", BlockObject(terminated));
  Ref display(Send(Send(Cls("CGVirtualDisplay"), "alloc"),
                   "initWithDescriptor:", d.get()));
  if (!display || !MacVirtualDisplay::Apply(display.get(), w, h, hi_dpi))
    return nullptr;
  return std::make_unique<MacVirtualDisplay>(std::move(display), w, h, hi_dpi);
}

}  // namespace spanly::platform
