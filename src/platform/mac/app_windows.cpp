// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Which apps have their frontmost window on a display (macOS's window list),
// for "Automatic" sound (app_sound.cpp).
#include <ApplicationServices/ApplicationServices.h>
#include <unistd.h>

#include <set>
#include <string>
#include <vector>

#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

// Smaller windows (points) aren't an app's own.
constexpr double kSmallestWindow = 50;

std::string Text(CFStringRef s)
{
  const void* text = s;
  // Toll-free bridged: an NSString too.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
  return mac::ToString(static_cast<mac::Obj>(const_cast<void*>(text)));
}

int Int(CFDictionaryRef d, CFStringRef key)
{
  int v = -1;
  const auto* n = static_cast<CFNumberRef>(CFDictionaryGetValue(d, key));
  if (n)
  {
    CFNumberGetValue(n, kCFNumberIntType, &v);
  }
  return v;
}

}  // namespace

std::vector<App> AppsOnDisplay(DisplayId display)
{
  CGRect screen = CGDisplayBounds(display);
  std::vector<App> apps;
  CFArrayRef windows = CGWindowListCopyWindowInfo(
      kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements,
      kCGNullWindowID);
  if (!windows)
  {
    return apps;
  }
  std::set<int> seen;
  // Front to back: an app goes where its frontmost window is.
  for (CFIndex i = 0, n = CFArrayGetCount(windows); i < n; ++i)
  {
    const auto* w =
        static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(windows, i));
    int pid = Int(w, kCGWindowOwnerPID);
    CGRect r;
    const auto* bounds =
        static_cast<CFDictionaryRef>(CFDictionaryGetValue(w, kCGWindowBounds));
    // Normal windows only, and not the tiny or invisible ones some apps keep.
    double alpha = 1;
    if (const auto* a =
            static_cast<CFNumberRef>(CFDictionaryGetValue(w, kCGWindowAlpha)))
    {
      CFNumberGetValue(a, kCFNumberDoubleType, &alpha);
    }
    if (Int(w, kCGWindowLayer) != 0 || pid <= 0 || pid == getpid() ||
        alpha <= 0 || !bounds ||
        !CGRectMakeWithDictionaryRepresentation(bounds, &r) ||
        r.size.width < kSmallestWindow || r.size.height < kSmallestWindow ||
        !seen.insert(pid).second)
    {
      continue;
    }
    if (!CGRectContainsPoint(screen,
                             CGPointMake(CGRectGetMidX(r), CGRectGetMidY(r))))
    {
      continue;
    }
    const auto* owner =
        static_cast<CFStringRef>(CFDictionaryGetValue(w, kCGWindowOwnerName));
    apps.push_back({pid, Text(owner)});
  }
  CFRelease(windows);
  return apps;
}

}  // namespace spanly::platform
