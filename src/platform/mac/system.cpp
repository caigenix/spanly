// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The macOS run loop, main-thread scheduling, permissions and settings.
#include <ApplicationServices/ApplicationServices.h>
#include <CoreGraphics/CoreGraphics.h>
#include <SystemConfiguration/SystemConfiguration.h>
#include <dispatch/dispatch.h>

#include <array>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/env.hpp"
#include "platform/mac/app_sound.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

using mac::Cls;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Send;

bool Supports(Feature f)
{
  if (f == Feature::kTextSize)
  {
    return false;  // Retina or Standard instead
  }
  if (f == Feature::kEncoderChoice)
  {
    return false;  // VideoToolbox decides
  }
  if (f == Feature::kNativeTouch)
  {
    return false;  // macOS has no touch input
  }
  if (f == Feature::kHighFrameRate)
  {
    return true;  // up to 120 Hz
  }
  return f != Feature::kAppSound || AppSoundAvailable();
}

// MARK: Main thread

namespace
{

void RunFunction(void* context)
{
  std::unique_ptr<std::function<void()>> fn(
      static_cast<std::function<void()>*>(context));
  Pool pool;
  (*fn)();
}

}  // namespace

int RunApp(const std::function<void()>& start)
{
  Pool pool;
  Obj app = Send(Cls("NSApplication"), "sharedApplication");
  // Accessory: a menu bar app, no Dock icon.
  Send<void>(app, "setActivationPolicy:", 1L);
  RunOnMain(start);
  Send<void>(app, "run");
  return 0;
}

void Quit()
{
  RunOnMain([] {
    Send<void>(Send(Cls("NSApplication"), "sharedApplication"),
               "terminate:", nullptr);
  });
}

void RunOnMain(std::function<void()> fn)
{
  dispatch_async_f(dispatch_get_main_queue(),
                   new std::function<void()>(std::move(fn)), RunFunction);
}

void RunAfter(double seconds, std::function<void()> fn)
{
  dispatch_after_f(
      dispatch_time(
          DISPATCH_TIME_NOW,
          static_cast<int64_t>(seconds * static_cast<double>(NSEC_PER_SEC))),
      dispatch_get_main_queue(), new std::function<void()>(std::move(fn)),
      RunFunction);
}

// MARK: Permissions

bool ScreenRecordingAllowed()
{
  return CGPreflightScreenCaptureAccess();
}

void RequestScreenRecording()
{
  if (!CGRequestScreenCaptureAccess())
  {
    Pool pool;
    Obj url = Send(Cls("NSURL"), "URLWithString:",
                   NsString("x-apple.systempreferences:com.apple.preference."
                            "security?Privacy_ScreenCapture"));
    Send<BOOL>(Send(Cls("NSWorkspace"), "sharedWorkspace"), "openURL:", url);
  }
}

bool AccessibilityAllowed()
{
  return AXIsProcessTrusted();
}

void RequestAccessibility()
{
  std::array<const void*, 1> keys = {kAXTrustedCheckOptionPrompt};
  std::array<const void*, 1> values = {kCFBooleanTrue};
  CFDictionaryRef opts = CFDictionaryCreate(nullptr, keys.data(), values.data(),
                                            1, &kCFTypeDictionaryKeyCallBacks,
                                            &kCFTypeDictionaryValueCallBacks);
  AXIsProcessTrustedWithOptions(opts);
  CFRelease(opts);
}

// MARK: Names and paths

std::string ComputerName()
{
  CFStringRef name = SCDynamicStoreCopyComputerName(nullptr, nullptr);
  if (!name)
  {
    return "Mac";
  }
  constexpr size_t kLongestName = 256;
  std::array<char, kLongestName> buf{};
  CFStringGetCString(name, buf.data(), buf.size(), kCFStringEncodingUTF8);
  CFRelease(name);
  return buf.data();
}

std::vector<std::string> PreferredLanguages()
{
  std::vector<std::string> out;
  CFArrayRef list = CFLocaleCopyPreferredLanguages();
  if (!list)
  {
    return out;
  }
  for (CFIndex i = 0; i < CFArrayGetCount(list); ++i)
  {
    const auto* tag = static_cast<CFStringRef>(CFArrayGetValueAtIndex(list, i));
    constexpr size_t kLongestTag = 64;
    std::array<char, kLongestTag> buf{};
    if (CFStringGetCString(tag, buf.data(), buf.size(), kCFStringEncodingUTF8))
    {
      out.emplace_back(buf.data());
    }
  }
  CFRelease(list);
  return out;
}

std::string LogFilePath()
{
  return Env("HOME").value_or("/tmp") + "/Library/Logs/Spanly.log";
}

// MARK: Settings

namespace
{

/// The app's preferences domain (the same one earlier versions of the app
/// used).
class MacStore : public Store
{
 public:
  std::optional<std::string> String(const std::string& key) override
  {
    CFTypeRef v = Copy(key);
    std::optional<std::string> out;
    if (v && CFGetTypeID(v) == CFStringGetTypeID())
    {
      constexpr size_t kLongestSetting = 1024;
      std::array<char, kLongestSetting> buf{};
      if (CFStringGetCString(static_cast<CFStringRef>(v), buf.data(),
                             buf.size(), kCFStringEncodingUTF8))
      {
        out = buf.data();
      }
    }
    if (v)
    {
      CFRelease(v);
    }
    return out;
  }

  std::optional<Bytes> Data(const std::string& key) override
  {
    CFTypeRef v = Copy(key);
    std::optional<Bytes> out;
    if (v && CFGetTypeID(v) == CFDataGetTypeID())
    {
      const auto* d = static_cast<CFDataRef>(v);
      out =
          Bytes(CFDataGetBytePtr(d), CFDataGetBytePtr(d) + CFDataGetLength(d));
    }
    if (v)
    {
      CFRelease(v);
    }
    return out;
  }

  std::optional<bool> Boolean(const std::string& key) override
  {
    CFTypeRef v = Copy(key);
    std::optional<bool> out;
    if (v && CFGetTypeID(v) == CFBooleanGetTypeID())
    {
      out = CFBooleanGetValue(static_cast<CFBooleanRef>(v));
    }
    if (v && CFGetTypeID(v) == CFNumberGetTypeID())
    {
      int n = 0;
      CFNumberGetValue(static_cast<CFNumberRef>(v), kCFNumberIntType, &n);
      out = n != 0;
    }
    if (v)
    {
      CFRelease(v);
    }
    return out;
  }

  void Set(const std::string& key, const std::string& value) override
  {
    CFStringRef v = CFStringCreateWithBytes(
        nullptr, reinterpret_cast<const UInt8*>(value.data()),
        static_cast<CFIndex>(value.size()), kCFStringEncodingUTF8, false);
    Put(key, v);
    CFRelease(v);
  }

  void Set(const std::string& key, const Bytes& value) override
  {
    CFDataRef v =
        CFDataCreate(nullptr, value.data(), static_cast<CFIndex>(value.size()));
    Put(key, v);
    CFRelease(v);
  }

  void Set(const std::string& key, bool value) override
  {
    Put(key, value ? kCFBooleanTrue : kCFBooleanFalse);
  }

  void Remove(const std::string& key) override { Put(key, nullptr); }

 private:
  static CFStringRef Domain() { return CFSTR("com.caigenix.spanly"); }

  static CFStringRef CfKey(const std::string& key)
  {
    return CFStringCreateWithCString(nullptr, key.c_str(),
                                     kCFStringEncodingUTF8);
  }

  static CFTypeRef Copy(const std::string& key)
  {
    CFStringRef k = CfKey(key);
    CFTypeRef v = CFPreferencesCopyAppValue(k, Domain());
    CFRelease(k);
    return v;
  }

  static void Put(const std::string& key, CFTypeRef value)
  {
    CFStringRef k = CfKey(key);
    CFPreferencesSetAppValue(k, value, Domain());
    CFPreferencesAppSynchronize(Domain());
    CFRelease(k);
  }
};

}  // namespace

std::unique_ptr<Store> Store::Create()
{
  return std::make_unique<MacStore>();
}

}  // namespace spanly::platform
