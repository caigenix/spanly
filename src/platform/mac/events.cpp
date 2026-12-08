// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// System events on macOS (sleep/wake, display changes, quitting), battery power
// and the login item.
#include <IOKit/ps/IOPSKeys.h>
#include <IOKit/ps/IOPowerSources.h>

#include <string>
#include <utility>

#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

using mac::BlockObject;
using mac::ClassBuilder;
using mac::Cls;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Sel;
using mac::Send;
using mac::ToString;

namespace {

// The block keeps a copy (a reference would dangle)
// NOLINTNEXTLINE(performance-unnecessary-value-param)
void Observe(Obj center, const char* name, std::function<void()> fn) {
  Obj queue = Send(Cls("NSOperationQueue"), "mainQueue");
  void (^block)(Obj) = ^(Obj) {
    fn();
  };  // NOLINT(readability/braces): ends a block literal
  Send(center, "addObserverForName:object:queue:usingBlock:", NsString(name),
       nullptr, queue, BlockObject(block));
}

}  // namespace

void WatchSystem(SystemEvents events) {
  Pool pool;
  static SystemEvents e;  // lives as long as the app
  e = std::move(events);
  Obj workspace =
      Send(Send(Cls("NSWorkspace"), "sharedWorkspace"), "notificationCenter");
  for (const char* n : {"NSWorkspaceScreensDidSleepNotification",
                        "NSWorkspaceWillSleepNotification"}) {
    Observe(workspace, n, [] {
      if (e.display_power) e.display_power(false);
    });
  }
  for (const char* n : {"NSWorkspaceScreensDidWakeNotification",
                        "NSWorkspaceDidWakeNotification"}) {
    Observe(workspace, n, [] {
      if (e.display_power) e.display_power(true);
    });
  }
  Obj center = Send(Cls("NSNotificationCenter"), "defaultCenter");
  Observe(center, "NSApplicationDidChangeScreenParametersNotification", [] {
    if (e.screens_changed) e.screens_changed();
  });
  Observe(center, "NSApplicationWillTerminateNotification", [] {
    if (e.will_quit) e.will_quit();
  });
}

/// macOS keeps one copy of the app and sends it the links (see OnOpenUrl).
bool HandOffToRunningApp(const std::string&) { return false; }

/// spanly:// links arrive as a "get URL" Apple event.
void OnOpenUrl(std::function<void(const std::string&)> handler) {
  static std::function<void(const std::string&)> h;
  h = std::move(handler);
  static Class c = ClassBuilder("SpanlyUrlHandler")
                       .AddMethod(
                           "handleURL:withReplyEvent:",
                           +[](Obj, SEL, Obj event, Obj) {
                             Obj param =
                                 Send(event, "paramDescriptorForKeyword:",
                                      static_cast<uint32_t>('----'));
                             if (h && param)
                               h(ToString(Send(param, "stringValue")));
                           },
                           "v@:@@")
                       .Build();
  static Obj target =
      Send(reinterpret_cast<Obj>(class_createInstance(c, 0)), "init");
  Obj manager = Send(Cls("NSAppleEventManager"), "sharedAppleEventManager");
  Send<void>(manager,
             "setEventHandler:andSelector:forEventClass:andEventID:", target,
             Sel("handleURL:withReplyEvent:"), static_cast<uint32_t>('GURL'),
             static_cast<uint32_t>('GURL'));
}

bool OnBattery() {
  CFTypeRef info = IOPSCopyPowerSourcesInfo();
  if (!info) return false;
  CFStringRef type = IOPSGetProvidingPowerSourceType(info);
  bool battery = type && CFStringCompare(type, CFSTR(kIOPSBatteryPowerValue),
                                         0) == kCFCompareEqualTo;
  CFRelease(info);
  return battery;
}

// The login item (SMAppService, macOS 13+): a launchd agent in the app
// (packaging/macos/com.caigenix.spanly.agent.plist), which also opens Spanly
// again if it crashes. Earlier versions registered the app itself
// (mainAppService); SetLoginItem moves that over. Status 1 = enabled, 2 =
// waiting for approval.
namespace {

Obj AgentService() {
  return Send(Cls("SMAppService"), "agentServiceWithPlistName:",
              NsString("com.caigenix.spanly.agent.plist"));
}

Obj AppService() { return Send(Cls("SMAppService"), "mainAppService"); }

bool On(Obj service) {
  auto status = Send<int64_t>(service, "status");
  return status == 1 || status == 2;
}

}  // namespace

bool LoginItemEnabled() {
  Pool pool;
  return On(AgentService()) || On(AppService());
}

std::optional<int> KeepRunning() { return std::nullopt; }  // launchd does

void SetLoginItem(bool enabled) {
  Pool pool;
  Obj error = nullptr;
  if (On(AppService())) {
    Send<BOOL>(AppService(), "unregisterAndReturnError:", &error);
  }
  Obj agent = AgentService();
  if (enabled == On(agent)) return;  // registering again would start a copy
  Send<BOOL>(agent,
             enabled ? "registerAndReturnError:" : "unregisterAndReturnError:",
             &error);
}

}  // namespace spanly::platform
