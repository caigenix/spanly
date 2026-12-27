// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Updates on Linux (app/updater.hpp). Downloads go through libcurl, loaded
// when needed (the .deb and the .rpm ask for it; nearly every desktop has it
// anyway). How the new version is installed follows how this copy was:
//   .deb (/usr/bin/spanly, dpkg's)  apt-get (or dpkg) through pkexec, which
//                                    asks for the administrator password
//   .rpm (/usr/bin/spanly, rpm's)   dnf, zypper or rpm through pkexec
//   .tar.gz (install-linux.sh puts it in ~/.local/bin, or run where it was
//     unpacked)                     its spanly takes this one's place
// Then the new version opens: through spanly.service when this copy is the
// one it started (Open at Login, with systemd), so systemd goes on restarting
// it after a crash; otherwise once this one has quit.
#include <dlfcn.h>
#include <gio/gio.h>
#include <sys/utsname.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "core/env.hpp"
#include "core/log.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace fs = std::filesystem;

namespace
{

// MARK: libcurl

// libcurl's ABI is stable (soname 4), so its numbers are written here rather
// than taken from curl.h, which building Spanly then doesn't need.
constexpr int kCurlWriteData = 10001;
constexpr int kCurlUrl = 10002;
constexpr int kCurlLowSpeedLimit = 19;
constexpr int kCurlLowSpeedTime = 20;
constexpr int kCurlUserAgent = 10018;
constexpr int kCurlFailOnError = 45;
constexpr int kCurlFollowLocation = 52;
constexpr int kCurlMaxRedirs = 68;
constexpr int kCurlConnectTimeout = 78;
constexpr int kCurlNoSignal = 99;
constexpr int kCurlWriteFunction = 20011;
constexpr int kCurlInfoResponseCode = 0x200002;

/// libcurl's easy interface, loaded for as long as this lives.
class Curl
{
 public:
  Curl()
  {
    for (const char* name : {"libcurl.so.4", "libcurl-gnutls.so.4"})
    {
      lib_ = dlopen(name, RTLD_NOW | RTLD_LOCAL);
      if (lib_)
      {
        break;
      }
    }
    if (!lib_)
    {
      return;
    }
    init = Load<decltype(init)>("curl_easy_init");
    setopt = Load<decltype(setopt)>("curl_easy_setopt");
    perform = Load<decltype(perform)>("curl_easy_perform");
    getinfo = Load<decltype(getinfo)>("curl_easy_getinfo");
    cleanup = Load<decltype(cleanup)>("curl_easy_cleanup");
    error_text = Load<decltype(error_text)>("curl_easy_strerror");
  }
  ~Curl()
  {
    if (lib_)
    {
      dlclose(lib_);
    }
  }
  Curl(const Curl&) = delete;
  Curl& operator=(const Curl&) = delete;

  bool Loaded() const
  {
    return init && setopt && perform && getinfo && cleanup && error_text;
  }

  void* (*init)() = nullptr;
  int (*setopt)(void*, int, ...) = nullptr;
  int (*perform)(void*) = nullptr;
  int (*getinfo)(void*, int, ...) = nullptr;
  void (*cleanup)(void*) = nullptr;
  const char* (*error_text)(int) = nullptr;

 private:
  template <class Fn>
  Fn Load(const char* symbol)
  {
    return reinterpret_cast<Fn>(dlsym(lib_, symbol));
  }

  void* lib_ = nullptr;
};

/// Where a download goes, up to its limit.
struct Sink
{
  std::string body;
  size_t max = 0;
  bool too_big = false;
};

size_t Write(char* data, size_t size, size_t count, void* user)
{
  auto* sink = static_cast<Sink*>(user);
  size_t n = size * count;
  if (sink->body.size() + n > sink->max)
  {
    sink->too_big = true;
    return 0;  // stops the transfer
  }
  sink->body.append(data, n);
  return n;
}

// MARK: How this copy was installed

enum class Kind
{
  kNone,
  kDeb,
  kRpm,
  kArchive
};

/// Where this program is. Once it has been replaced (by the update), the
/// kernel adds " (deleted)" to the old file's name: that is left off.
fs::path ThisExe()
{
  std::error_code ec;
  std::string exe = fs::read_symlink("/proc/self/exe", ec).string();
  constexpr std::string_view kDeleted = " (deleted)";
  if (exe.ends_with(kDeleted))
  {
    exe.resize(exe.size() - kDeleted.size());
  }
  return exe;
}

/// The first of these files that exists, or empty.
std::string First(std::initializer_list<const char*> paths)
{
  const auto* it = std::ranges::find_if(paths, [](const char* p) {
    std::error_code ec;
    return fs::exists(p, ec);
  });
  return it == paths.end() ? std::string() : std::string(*it);
}

/// What a program printed, if it is there and succeeded.
std::optional<std::string> Output(const std::string& program,
                                  const std::vector<std::string>& args)
{
  std::error_code ec;
  if (!fs::exists(program, ec))
  {
    return std::nullopt;
  }
  int status = -1;
  std::string out = RunProcess(program, args, &status);
  if (status != 0)
  {
    return std::nullopt;
  }
  return out;
}

Kind InstallKind()
{
  fs::path exe = ThisExe();
  if (exe == "/usr/bin/spanly")
  {
    // "install ok installed" (not "deinstall ok config-files" and the like).
    if (Output("/usr/bin/dpkg-query", {"-W", "-f=${Status}", "spanly"})
            .value_or("")
            .ends_with(" installed"))
    {
      return Kind::kDeb;
    }
    if (Output("/usr/bin/rpm", {"-q", "--quiet", "spanly"}))
    {
      return Kind::kRpm;
    }
    return Kind::kNone;
  }
  if (!exe.empty() && access(exe.parent_path().c_str(), W_OK) == 0 &&
      access(exe.c_str(), W_OK) == 0)
  {
    return Kind::kArchive;
  }
  return Kind::kNone;
}

/// How the package manager installs the downloaded package (through pkexec).
std::vector<std::string> PackageCommand(Kind kind, const std::string& file)
{
  if (kind == Kind::kDeb)
  {
    if (std::string apt = First({"/usr/bin/apt-get"}); !apt.empty())
    {
      return {apt, "install", "-y", file};
    }
    return {"/usr/bin/dpkg", "-i", file};
  }
  if (std::string dnf = First({"/usr/bin/dnf"}); !dnf.empty())
  {
    return {dnf, "install", "-y", file};
  }
  if (std::string zypper = First({"/usr/bin/zypper"}); !zypper.empty())
  {
    return {zypper, "--non-interactive", "install", "--allow-unsigned-rpm",
            file};
  }
  return {"/usr/bin/rpm", "-U", file};
}

/// Puts `from` in `to`'s place in one step (a running program can be
/// replaced so: it keeps the file it was started from).
bool Replace(const fs::path& from, const fs::path& to)
{
  std::error_code ec;
  fs::path next = to;
  next += ".new";
  fs::copy_file(from, next, fs::copy_options::overwrite_existing, ec);
  if (!ec)
  {
    fs::permissions(next,
                    fs::perms::owner_all | fs::perms::group_read |
                        fs::perms::group_exec | fs::perms::others_read |
                        fs::perms::others_exec,
                    ec);
  }
  if (!ec)
  {
    fs::rename(next, to, ec);
  }
  if (ec)
  {
    Log("updates: could not replace {}: {}", to.string(), ec.message());
    fs::remove(next, ec);
    return false;
  }
  return true;
}

/// The unpacked archive's spanly (in its one folder, `spanly-linux-<arch>`), or
/// empty. On the update's own thread: a folder that can't be read is logged,
/// not thrown.
fs::path FindSpanly(const std::string& dir)
{
  try
  {
    fs::recursive_directory_iterator files(dir);
    auto it = std::find_if(
        begin(files), end(files), [](const fs::directory_entry& e) {
          std::error_code ec;
          return e.path().filename() == "spanly" && e.is_regular_file(ec);
        });
    return it == end(files) ? fs::path() : it->path();
  }
  catch (const fs::filesystem_error& e)
  {
    Log("updates: could not read {}: {}", dir, e.what());
    return {};
  }
}

/// The .tar.gz's spanly (and libusb, where this copy has it beside it) in
/// this copy's place.
bool InstallArchive(const std::string& file)
{
  fs::path exe = ThisExe();
  std::string tar = First({"/usr/bin/tar", "/bin/tar"});
  std::string dir =
      fs::temp_directory_path().string() + "/spanly-update.XXXXXX";
  if (tar.empty() || !mkdtemp(dir.data()))
  {
    return false;
  }
  int status = -1;
  std::string out = RunProcess(tar, {"-xzf", file, "-C", dir}, &status);
  fs::path found;
  std::error_code ec;
  if (status != 0)
  {
    Log("updates: could not unpack {}: {}", file, out);
  }
  else
  {
    found = FindSpanly(dir);
    if (found.empty())
    {
      Log("updates: no spanly in {}", file);
    }
  }
  bool done = !found.empty() && Replace(found, exe);
  if (done)
  {
    // libusb too, where this copy has it beside it (run where it was
    // unpacked).
    for (const auto& lib : fs::directory_iterator(found.parent_path(), ec))
    {
      fs::path here = exe.parent_path() / lib.path().filename();
      if (lib.path().filename().string().starts_with("libusb") &&
          fs::exists(here, ec))
      {
        done = Replace(lib.path(), here) && done;
      }
    }
  }
  fs::remove_all(dir, ec);
  return done;
}

/// Started by spanly.service (systemd), which then restarts it.
bool InService()
{
  std::ifstream cgroup("/proc/self/cgroup");
  std::string line;
  while (std::getline(cgroup, line))
  {
    if (line.ends_with("/spanly.service"))
    {
      return true;
    }
  }
  return false;
}

/// Opens the new version, now at `exe`, in this one's place.
void Relaunch(const fs::path& exe)
{
  if (InService())
  {
    int status = -1;
    // systemd stops this copy (SIGTERM: it quits as from the menu), then
    // starts the new one.
    RunProcess(First({"/usr/bin/systemctl", "/bin/systemctl"}),
               {"--user", "--no-block", "restart", "spanly.service"}, &status);
    if (status == 0)
    {
      Log("updates: installed; spanly.service restarts Spanly");
      return;
    }
  }
  bool started = SpawnDetached(
      "/bin/sh",
      {"-c", R"(while kill -0 "$0" 2>/dev/null; do sleep 0.2; done; exec "$1")",
       std::to_string(getpid()), exe.string()});
  if (!started)
  {
    Log("updates: could not arrange for the new version to open");
  }
  Log("updates: installed; quitting for the new version");
  Quit();
}

}  // namespace

std::optional<std::string> Fetch(const std::string& url, size_t max_bytes)
{
  bool https = url.starts_with("https://");
  if (!https && !url.starts_with("file://"))
  {
    return std::nullopt;
  }
  Curl curl;
  if (!curl.Loaded())
  {
    Log("updates: libcurl (libcurl.so.4) isn't installed");
    return std::nullopt;
  }
  void* easy = curl.init();
  if (!easy)
  {
    return std::nullopt;
  }
  // Seconds; gives up when less than a byte a second arrives for so long.
  constexpr int64_t kConnectTimeout = 30;
  constexpr int64_t kSilence = 60;
  constexpr int64_t kMaxRedirects = 10;
  Sink sink{{}, max_bytes};
  curl.setopt(easy, kCurlUrl, url.c_str());
  curl.setopt(easy, kCurlFollowLocation, 1L);
  curl.setopt(easy, kCurlMaxRedirs, kMaxRedirects);
  curl.setopt(easy, kCurlFailOnError, 1L);
  curl.setopt(easy, kCurlNoSignal, 1L);
  curl.setopt(easy, kCurlConnectTimeout, kConnectTimeout);
  curl.setopt(easy, kCurlLowSpeedLimit, 1L);
  curl.setopt(easy, kCurlLowSpeedTime, kSilence);
  curl.setopt(easy, kCurlUserAgent, "Spanly");
  curl.setopt(easy, kCurlWriteFunction, &Write);
  curl.setopt(easy, kCurlWriteData, &sink);
  int result = curl.perform(easy);
  int64_t code = 0;  // libcurl's long, which it is on Linux
  curl.getinfo(easy, kCurlInfoResponseCode, &code);
  curl.cleanup(easy);
  if (result != 0 || (https && code != kHttpOk))
  {
    Log("updates: {}: {}{}", url,
        sink.too_big ? "more than the most expected" : curl.error_text(result),
        https ? std::format(" (HTTP {})", code) : "");
    return std::nullopt;
  }
  return std::move(sink.body);
}

void OpenLink(const std::string& url)
{
  GError* error = nullptr;
  if (!g_app_info_launch_default_for_uri(url.c_str(), nullptr, &error))
  {
    Log("could not open {}: {}", url, error ? error->message : "?");
    if (error)
    {
      g_error_free(error);
    }
  }
}

std::string UpdateDirectory()
{
  std::string dir =
      Env("XDG_CACHE_HOME").value_or(HomeDirectory() + "/.cache") +
      "/spanly/updates";
  std::error_code ec;
  fs::create_directories(dir, ec);
  return dir;
}

std::string UpdateDownload()
{
  utsname system{};
  uname(&system);
  // As the release names them: spanly-linux-<uname -m>.
  std::string name = std::string("spanly-linux-") + system.machine;
  switch (InstallKind())
  {
    case Kind::kDeb:
      return name + ".deb";
    case Kind::kRpm:
      return name + ".rpm";
    case Kind::kArchive:
      return name + ".tar.gz";
    case Kind::kNone:
      break;
  }
  return {};
}

void InstallUpdate(const std::string& path,
                   std::function<void(bool cancelled)> failed)
{
  // A package manager takes a while: on a thread of its own.
  std::thread([path, failed = std::move(failed)] {
    // Before the update replaces it.
    fs::path exe = ThisExe();
    Kind kind = InstallKind();
    bool done = false;
    bool cancelled = false;
    if (kind == Kind::kArchive)
    {
      done = InstallArchive(path);
    }
    else if (kind != Kind::kNone)
    {
      std::string pkexec = First({"/usr/bin/pkexec"});
      if (pkexec.empty())
      {
        Log("updates: pkexec (polkit) isn't installed");
      }
      else
      {
        int status = -1;
        std::string out =
            RunProcess(pkexec, PackageCommand(kind, path), &status);
        done = status == 0;
        constexpr int kDialogClosed = 126;  // pkexec's
        cancelled = status == kDialogClosed;
        if (!done)
        {
          Log("updates: installing {} failed ({}): {}", path, status, out);
        }
      }
    }
    RunOnMain([done, cancelled, failed, exe] {
      if (done)
      {
        Relaunch(exe);
      }
      else
      {
        failed(cancelled);
      }
    });
  }).detach();
}

}  // namespace spanly::platform
