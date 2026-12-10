// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// System events on macOS (sleep/wake, display changes, quitting), battery
// power, one running copy and the login item.
#include <IOKit/ps/IOPSKeys.h>
#include <IOKit/ps/IOPowerSources.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>

#include <cerrno>
#include <string>
#include <utility>

#include "core/env.hpp"
#include "core/log.hpp"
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

/// A second copy passes its spanly:// link to the first one with this
/// distributed notification, the link as its object.
constexpr const char* kOpenUrlNotification = "com.caigenix.spanly.open-url";

// Held until the process ends; not inherited by the programs it starts.
int g_lock = -1;

Obj DistributedCenter() {
  return Send(Cls("NSDistributedNotificationCenter"), "defaultCenter");
}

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

/// The first copy locks a file in Application Support until it exits (the
/// system lets go of it even after a crash). macOS sends a second launch from
/// Finder, and spanly:// links, to the running copy itself, but not a copy
/// that launchd starts for the login item (registering it starts one at once)
/// or one run from a terminal: that copy passes its link on and exits.
bool HandOffToRunningApp(const std::string& url) {
  std::string dir =
      Env("HOME").value_or("/tmp") + "/Library/Application Support/Spanly";
  mkdir(dir.c_str(), 0700);  // there already after the first run
  g_lock =
      open((dir + "/running.lock").c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
  if (g_lock < 0 || flock(g_lock, LOCK_EX | LOCK_NB) == 0 ||
      errno != EWOULDBLOCK) {
    return false;  // ours (or no lock to be had: run anyway)
  }
  if (!url.empty()) {
    Pool pool;
    Send<void>(DistributedCenter(),
               "postNotificationName:object:userInfo:deliverImmediately:",
               NsString(kOpenUrlNotification), NsString(url), nullptr, YES);
  }
  Log("Spanly is already running{}", url.empty() ? "" : "; passed it " + url);
  return true;
}

/// spanly:// links arrive as a "get URL" Apple event, or from a second copy
/// (see HandOffToRunningApp).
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
  void (^from_copy)(Obj) = ^(Obj note) {
    if (h) h(ToString(Send(note, "object")));
  };  // NOLINT(readability/braces): ends a block literal
  Send(DistributedCenter(), "addObserverForName:object:queue:usingBlock:",
       NsString(kOpenUrlNotification), nullptr,
       Send(Cls("NSOperationQueue"), "mainQueue"), BlockObject(from_copy));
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
// (mainAppService); SetLoginItem moves that over. Registering starts the agent
// at once: that copy finds this one running and exits successfully, so
// launchd leaves it until the next login. Status 1 = enabled, 2 = waiting for
// approval.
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
