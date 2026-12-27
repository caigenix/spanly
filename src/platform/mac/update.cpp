// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Updates on macOS (app/updater.hpp): downloads through NSURLSession (the
// system's proxies and certificates), and Spanly-mac.dmg installed over this
// copy. The new Spanly.app must be validly signed, and by this copy's team when
// it has one: then macOS keeps Screen Recording, Accessibility and the login
// item allowed for it. It takes this copy's place (with the administrator
// password where this user can't write there), and opens once this copy has
// quit: through the login item's launchd agent when it is on, so it is again
// reopened after a crash.
#include <Security/Security.h>
#include <dispatch/dispatch.h>
#include <sys/mount.h>
#include <unistd.h>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

#include "core/env.hpp"
#include "core/log.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

using mac::BlockObject;
using mac::Cls;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::ToString;

namespace
{

constexpr const char* kDownload = "Spanly-mac.dmg";
constexpr const char* kBundleId = "com.caigenix.spanly";
constexpr const char* kAgent = "com.caigenix.spanly.agent";

std::string AppBundle()
{
  Pool pool;
  return ToString(Send(Send(Cls("NSBundle"), "mainBundle"), "bundlePath"));
}

std::string FromCf(CFStringRef s)
{
  if (!s)
  {
    return {};
  }
  constexpr size_t kLongest = 256;  // of a name in a signature
  std::array<char, kLongest> buf{};
  return CFStringGetCString(s, buf.data(), buf.size(), kCFStringEncodingUTF8)
             ? buf.data()
             : "";
}

/// The team ID this copy is signed by, or empty (ad-hoc or self-signed).
std::string OwnTeam()
{
  SecCodeRef self = nullptr;
  SecStaticCodeRef code = nullptr;
  CFDictionaryRef info = nullptr;
  std::string team;
  if (SecCodeCopySelf(kSecCSDefaultFlags, &self) == errSecSuccess &&
      SecCodeCopyStaticCode(self, kSecCSDefaultFlags, &code) == errSecSuccess &&
      SecCodeCopySigningInformation(code, kSecCSSigningInformation, &info) ==
          errSecSuccess)
  {
    team = FromCf(static_cast<CFStringRef>(
        CFDictionaryGetValue(info, kSecCodeInfoTeamIdentifier)));
  }
  if (info)
  {
    CFRelease(info);
  }
  if (code)
  {
    CFRelease(code);
  }
  if (self)
  {
    CFRelease(self);
  }
  return team;
}

/// Whether the app at `path` is Spanly, validly signed (everything in it too),
/// by this copy's team when it has one.
bool SignedLikeThisCopy(const std::string& path)
{
  std::string team = OwnTeam();
  CFURLRef url = CFURLCreateFromFileSystemRepresentation(
      nullptr, reinterpret_cast<const UInt8*>(path.c_str()),
      static_cast<CFIndex>(path.size()), true);
  SecStaticCodeRef code = nullptr;
  OSStatus status = SecStaticCodeCreateWithPath(url, kSecCSDefaultFlags, &code);
  CFRelease(url);
  if (status != errSecSuccess)
  {
    Log("updates: {} has no signature ({})", path, status);
    return false;
  }
  std::string text = std::string("identifier \"") + kBundleId + "\"";
  if (!team.empty())
  {
    text += " and anchor apple generic and certificate leaf[subject.OU] = \"" +
            team + "\"";
  }
  CFStringRef wanted =
      CFStringCreateWithCString(nullptr, text.c_str(), kCFStringEncodingUTF8);
  SecRequirementRef requirement = nullptr;
  SecRequirementCreateWithString(wanted, kSecCSDefaultFlags, &requirement);
  CFRelease(wanted);
  status = SecStaticCodeCheckValidity(code,
                                      kSecCSCheckAllArchitectures |
                                          kSecCSStrictValidate |
                                          kSecCSCheckNestedCode,
                                      requirement);
  if (requirement)
  {
    CFRelease(requirement);
  }
  CFRelease(code);
  if (status != errSecSuccess)
  {
    Log("updates: the new app's signature isn't {} ({})", text, status);
  }
  return status == errSecSuccess;
}

/// POSIX shell quoting.
std::string Quote(const std::string& s)
{
  std::string q = "'";
  for (char c : s)
  {
    q += c == '\'' ? std::string("'\\''") : std::string(1, c);
  }
  return q + "'";
}

/// Puts the new app ($1) in this one's place ($2), keeping this one if that
/// fails half-way. No single quotes: it is quoted again for AppleScript.
constexpr const char* kReplace =
    R"(set -e; new="$1"; app="$2"; rm -rf "$app.update" "$app.old"; )"
    R"(/usr/bin/ditto "$new" "$app.update"; mv "$app" "$app.old"; )"
    R"(mv "$app.update" "$app" || { mv "$app.old" "$app"; exit 1; }; )"
    R"(rm -rf "$app.old")";

/// kReplace with the administrator password (main thread): false if it
/// failed, `cancelled` if the user didn't give the password.
bool ReplaceAsAdministrator(const std::string& new_app, const std::string& app,
                            bool* cancelled)
{
  Pool pool;
  std::string command = "/bin/sh -c " + Quote(kReplace) + " sh " +
                        Quote(new_app) + " " + Quote(app);
  std::string escaped;
  for (char c : command)
  {
    if (c == '\\' || c == '"')
    {
      escaped += '\\';
    }
    escaped += c;
  }
  Ref script(Send(Send(Cls("NSAppleScript"), "alloc"), "initWithSource:",
                  NsString("do shell script \"" + escaped +
                           "\" with administrator privileges")));
  Obj error = nullptr;
  Send(script.get(), "executeAndReturnError:", &error);
  if (!error)
  {
    return true;
  }
  Obj number =
      Send(error, "objectForKey:", NsString("NSAppleScriptErrorNumber"));
  auto code = number ? Send<int64_t>(number, "longValue") : 0;
  constexpr int64_t kUserCancelled = -128;  // userCanceledErr
  *cancelled = code == kUserCancelled;
  Log("updates: replacing {} as administrator failed: {}", app,
      ToString(Send(error, "description")));
  return false;
}

void Detach(const std::string& mount)
{
  RunProcess("/usr/bin/hdiutil", {"detach", mount, "-force"});
  rmdir(mount.c_str());
}

/// Opens the new version once this one has quit (two can't run at once), then
/// quits. Started by the login item's agent (launchd names the job in
/// XPC_SERVICE_NAME), the agent starts it again, so launchd goes on reopening
/// it after a crash; otherwise it opens as an app does.
void Relaunch(const std::string& app)
{
  // $0: this process; $1: "agent" or "app"; $2, $3: the agent's domain and
  // name; $4: the app.
  constexpr const char* kOpen =
      R"(while kill -0 "$0" 2>/dev/null; do sleep 0.2; done; )"
      R"(if [ "$1" = agent ] && /bin/launchctl kickstart "gui/$2/$3"; )"
      R"(then exit 0; fi; exec /usr/bin/open "$4")";
  bool agent = Env("XPC_SERVICE_NAME") == kAgent;
  bool started =
      SpawnDetached("/bin/sh", {"-c", kOpen, std::to_string(getpid()),
                                agent ? "agent" : "app",
                                std::to_string(getuid()), kAgent, app});
  if (!started)
  {
    Log("updates: could not arrange for {} to open", app);
  }
  Log("updates: installed; quitting for the new version");
  Quit();
}

}  // namespace

std::optional<std::string> Fetch(const std::string& url, size_t max_bytes)
{
  if (!url.starts_with("https://") && !url.starts_with("file://"))
  {
    return std::nullopt;
  }
  Pool pool;
  Obj address = Send(Cls("NSURL"), "URLWithString:", NsString(url));
  if (!address)
  {
    return std::nullopt;
  }
  // Always what is there now.
  constexpr uint64_t kReloadIgnoringLocalCache = 1;  // NSURLRequestCachePolicy
  constexpr double kTimeout = 60;                    // seconds
  Obj request = Send(Cls("NSURLRequest"),
                     "requestWithURL:cachePolicy:timeoutInterval:", address,
                     kReloadIgnoringLocalCache, kTimeout);
  // Filled in by the completion handler, on the session's queue.
  auto result = std::make_shared<std::optional<std::string>>();
  dispatch_semaphore_t done = dispatch_semaphore_create(0);
  void (^handler)(Obj, Obj, Obj) = ^(Obj data, Obj response, Obj error) {
    bool http =
        response &&
        Send<BOOL>(response, "isKindOfClass:", Cls("NSHTTPURLResponse"));
    auto status = http ? Send<int64_t>(response, "statusCode") : kHttpOk;
    auto size = data ? Send<uint64_t>(data, "length") : 0;
    if (error)
    {
      Log("updates: {}: {}", url,
          ToString(Send(error, "localizedDescription")));
    }
    else if (status != kHttpOk || size > max_bytes)
    {
      Log("updates: {}: HTTP {}, {} bytes", url, status, size);
    }
    else if (size == 0)
    {
      result->emplace();
    }
    else
    {
      result->emplace(
          static_cast<const char*>(Send<const void*>(data, "bytes")), size);
    }
    dispatch_semaphore_signal(done);
  };  // NOLINT(readability/braces): ends a block literal
  Obj task = Send(Send(Cls("NSURLSession"), "sharedSession"),
                  "dataTaskWithRequest:completionHandler:", request,
                  BlockObject(handler));
  Send<void>(task, "resume");
  dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
  dispatch_release(done);
  return *result;
}

void OpenLink(const std::string& url)
{
  Pool pool;
  Obj address = Send(Cls("NSURL"), "URLWithString:", NsString(url));
  if (address)
  {
    Send<BOOL>(Send(Cls("NSWorkspace"), "sharedWorkspace"),
               "openURL:", address);
  }
}

std::string UpdateDirectory()
{
  std::string dir = HomeDirectory() + "/Library/Caches/Spanly/Updates";
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  return dir;
}

/// Not where macOS runs a copy it hasn't let move yet (App Translocation), nor
/// on a read-only disk (the disk image itself), nor outside an app bundle.
std::string UpdateDownload()
{
  std::string app = AppBundle();
  struct statfs volume
  {};
  if (!app.ends_with(".app") || app.contains("/AppTranslocation/") ||
      statfs(app.c_str(), &volume) != 0 || (volume.f_flags & MNT_RDONLY) != 0)
  {
    return {};
  }
  return kDownload;
}

void InstallUpdate(const std::string& path,
                   std::function<void(bool cancelled)> failed)
{
  std::string app = AppBundle();
  // Mounting and checking take a few seconds: on a thread of their own.
  std::thread([path, app, failed = std::move(failed)] {
    auto fail = [&failed](bool cancelled) {
      RunOnMain([failed, cancelled] { failed(cancelled); });
    };
    std::string mount = std::filesystem::temp_directory_path().string() +
                        "/spanly-update.XXXXXX";
    if (!mkdtemp(mount.data()))
    {
      return fail(false);
    }
    int status = -1;
    std::string out = RunProcess("/usr/bin/hdiutil",
                                 {"attach", path, "-nobrowse", "-noautoopen",
                                  "-readonly", "-mountpoint", mount},
                                 &status);
    if (status != 0)
    {
      Log("updates: could not open {}: {}", path, out);
      rmdir(mount.c_str());
      return fail(false);
    }
    std::string new_app = mount + "/Spanly.app";
    if (!SignedLikeThisCopy(new_app))
    {
      Detach(mount);
      return fail(false);
    }
    std::string parent = std::filesystem::path(app).parent_path().string();
    if (access(parent.c_str(), W_OK) == 0 && access(app.c_str(), W_OK) == 0)
    {
      out =
          RunProcess("/bin/sh", {"-c", kReplace, "sh", new_app, app}, &status);
      Detach(mount);
      if (status != 0)
      {
        Log("updates: could not replace {}: {}", app, out);
        return fail(false);
      }
      RunOnMain([app] { Relaunch(app); });
      return;
    }
    // The password dialog belongs on the main thread.
    RunOnMain([new_app, app, mount, failed] {
      bool cancelled = false;
      bool replaced = ReplaceAsAdministrator(new_app, app, &cancelled);
      Detach(mount);
      if (replaced)
      {
        Relaunch(app);
      }
      else
      {
        failed(cancelled);
      }
    });
  }).detach();
}

}  // namespace spanly::platform
