// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Linux: the GLib main loop (GTK runs on it when there is a display), paths,
// autostart, power, the screens locking or the computer suspending, quitting on
// a signal, and one running copy per user that also receives spanly:// links,
// over D-Bus.
#include <glib-unix.h>
#include <glib.h>
#include <gst/gst.h>
#include <gtk/gtk.h>
#include <unistd.h>

#include <array>
#include <climits>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/env.hpp"
#include "core/log.hpp"
#include "platform/linux/desktop.hpp"
#include "platform/linux/screen.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace fs = std::filesystem;

namespace desktop
{

/// GTK keeps its display: open once gtk_init_check (RunApp) has found one.
bool GtkReady()
{
  return gdk_display_get_default() != nullptr;
}

std::string FindProgram(const char* name)
{
  gchar* path = g_find_program_in_path(name);
  std::string p = path ? path : "";
  g_free(path);
  return p;
}

bool HasElement(const char* name)
{
  gst_init(nullptr, nullptr);
  GstElementFactory* f = gst_element_factory_find(name);
  if (f)
  {
    gst_object_unref(f);
  }
  return f != nullptr;
}

GDBusConnection* SessionBus()
{
  return g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
}

}  // namespace desktop

bool Supports(Feature f)
{
  switch (f)
  {
    case Feature::kSound:
      return desktop::HasElement("pulsesrc");
    case Feature::kMicrophone:
      return desktop::HasElement("pulsesink") &&
             !desktop::FindProgram("pw-loopback").empty();
    case Feature::kDeviceWindow:
      return desktop::GtkReady() && desktop::HasElement("gtksink");
    case Feature::kTray:
    {
      GDBusConnection* bus = desktop::SessionBus();
      if (!bus)
      {
        return false;
      }
      g_object_unref(bus);
      return true;
    }
    case Feature::kExtend:  // the portal's virtual monitors
      return !screen::OnX11();
    case Feature::kAppSound:
    case Feature::kTextSize:
    case Feature::kEncoderChoice:
    case Feature::kNativeTouch:
    case Feature::kHighFrameRate:
    case Feature::kReturnPointer:
    case Feature::kHiDpi:        // a portal's monitor has the size asked for
    case Feature::kPlacement:    // the desktop arranges its monitors
    case Feature::kPenPressure:  // the desktop portal has no pen
      return false;              // the others: not yet
  }
  return false;
}

namespace
{

/// RunApp's loop, which Quit ends. One per process: the one thing Quit needs to
/// find, made by the first call (RunApp's) and kept until the process ends.
GMainLoop* MainLoop()
{
  static GMainLoop* const kLoop = g_main_loop_new(nullptr, FALSE);
  return kLoop;
}

gboolean RunFunction(gpointer p)
{
  std::unique_ptr<std::function<void()>> fn(
      static_cast<std::function<void()>*>(p));
  (*fn)();
  return G_SOURCE_REMOVE;
}

std::string Xdg(const char* var, const char* fallback)
{
  return Env(var).value_or(HomeDirectory() + fallback);
}

}  // namespace

int RunApp(const std::function<void()>& start)
{
  // Without a display (e.g. over ssh) Spanly still streams; it just can't show
  // dialogs or windows.
  if (gtk_init_check(nullptr, nullptr))
  {
    g_set_application_name("Spanly");
    gtk_window_set_default_icon_name("spanly");
  }
  else
  {
    Log("no display: running without dialogs or the device window");
  }
  GMainLoop* loop = MainLoop();
  RunOnMain(start);
  g_main_loop_run(loop);
  return 0;
}

void Quit()
{
  RunOnMain([] { g_main_loop_quit(MainLoop()); });
}

void RunOnMain(std::function<void()> fn)
{
  g_idle_add(RunFunction, new std::function<void()>(std::move(fn)));
}

void RunAfter(double seconds, std::function<void()> fn)
{
  constexpr double kMilliseconds = 1000;
  g_timeout_add(static_cast<guint>(seconds * kMilliseconds), RunFunction,
                new std::function<void()>(std::move(fn)));
}

bool ScreenRecordingAllowed()
{
  return true;  // asked by the desktop portal when the stream starts
}
void RequestScreenRecording() {}
bool AccessibilityAllowed()
{
  return true;
}
void RequestAccessibility() {}

std::string ComputerName()
{
  std::array<char, HOST_NAME_MAX + 1> name{};
  gethostname(name.data(), name.size() - 1);
  return name.data();
}

std::string ConfigDirectory()
{
  return Xdg("XDG_CONFIG_HOME", "/.config") + "/spanly";
}

/// As gettext reads them: LANGUAGE (a list), else the first of LC_ALL,
/// LC_MESSAGES and LANG that is set.
std::vector<std::string> PreferredLanguages()
{
  std::vector<std::string> out;
  if (auto list = Env("LANGUAGE"); list && !list->empty())
  {
    for (size_t at = 0; at <= list->size();)
    {
      size_t end = list->find(':', at);
      if (end == std::string::npos)
      {
        end = list->size();
      }
      if (end > at)
      {
        out.push_back(list->substr(at, end - at));
      }
      at = end + 1;
    }
  }
  for (const char* var : {"LC_ALL", "LC_MESSAGES", "LANG"})
  {
    if (auto v = Env(var); v && !v->empty() && *v != "C" && *v != "POSIX")
    {
      out.push_back(*v);
      break;
    }
  }
  return out;
}

std::string LogFilePath()
{
  std::string dir = Xdg("XDG_STATE_HOME", "/.local/state") + "/spanly";
  std::error_code ec;
  fs::create_directories(dir, ec);
  return dir + "/spanly.log";
}

void OpenFile(const std::string& path)
{
  gchar* uri = g_filename_to_uri(path.c_str(), nullptr, nullptr);
  if (!uri)
  {
    return;
  }
  GError* error = nullptr;
  if (!g_app_info_launch_default_for_uri(uri, nullptr, &error))
  {
    Log("could not open {}: {}", path, error ? error->message : "?");
    if (error)
    {
      g_error_free(error);
    }
  }
  g_free(uri);
}

// MARK: System events

namespace
{

/// What the system's signals report to (main thread). Each subscription and
/// signal source keeps a reference, so it lasts as long as they are watched:
/// the app's whole run.
struct Watched
{
  SystemEvents events;
  bool quitting = false;  // a second signal doesn't wait
};
using SharedWatched = std::shared_ptr<Watched>;

gpointer Keep(const SharedWatched& watched)
{
  return new SharedWatched(watched);
}
void Drop(gpointer kept)
{
  delete static_cast<SharedWatched*>(kept);
}
Watched& Of(gpointer kept)
{
  return **static_cast<SharedWatched*>(kept);
}

/// The screensaver turns on when the screens blank or lock (GNOME, KDE Plasma
/// and others).
void OnScreenSaver(GDBusConnection*, const gchar*, const gchar*, const gchar*,
                   const gchar*, GVariant* p, gpointer kept)
{
  gboolean active = FALSE;
  g_variant_get(p, "(b)", &active);
  if (const auto& power = Of(kept).events.display_power)
  {
    power(!active);
  }
}

/// GDK: the monitors changed (X11: a mirrored main monitor can change size or
/// place, or another become the main one).
void OnMonitorsChanged(GdkScreen*, gpointer kept)
{
  if (const auto& changed = Of(kept).events.screens_changed)
  {
    changed();
  }
}

/// logind: the computer is about to suspend (true), or has just woken up
/// (false).
void OnSleep(GDBusConnection*, const gchar*, const gchar*, const gchar*,
             const gchar*, GVariant* p, gpointer kept)
{
  gboolean sleeping = FALSE;
  g_variant_get(p, "(b)", &sleeping);
  if (const auto& power = Of(kept).events.display_power)
  {
    power(!sleeping);
  }
}

/// Ctrl-C, logging out (SIGTERM) and closing the terminal (SIGHUP) quit like
/// the menu does, so the speakers get unmuted and the virtual monitor goes
/// away. A second signal doesn't wait.
gboolean OnQuitSignal(gpointer kept)
{
  Watched& watched = Of(kept);
  if (watched.quitting)
  {
    _exit(1);
  }
  watched.quitting = true;
  if (watched.events.will_quit)
  {
    watched.events.will_quit();
  }
  Quit();
  return G_SOURCE_CONTINUE;
}

}  // namespace

// Displays being added or rearranged are watched on X11 only: on Wayland only
// the compositor knows, and each stream follows its own monitor through the
// desktop portal anyway.
// The bus connections stay referenced: the subscriptions are theirs, for as
// long as the app runs.
void WatchSystem(SystemEvents events)
{
  auto watched = std::make_shared<Watched>();
  watched->events = std::move(events);
  if (GDBusConnection* bus = desktop::SessionBus())
  {
    for (const char* iface :
         {"org.gnome.ScreenSaver", "org.freedesktop.ScreenSaver"})
    {
      g_dbus_connection_signal_subscribe(
          bus, nullptr, iface, "ActiveChanged", nullptr, nullptr,
          G_DBUS_SIGNAL_FLAGS_NONE, OnScreenSaver, Keep(watched), Drop);
    }
  }
  if (GDBusConnection* system =
          g_bus_get_sync(G_BUS_TYPE_SYSTEM, nullptr, nullptr))
  {
    g_dbus_connection_signal_subscribe(
        system, "org.freedesktop.login1", "org.freedesktop.login1.Manager",
        "PrepareForSleep", "/org/freedesktop/login1", nullptr,
        G_DBUS_SIGNAL_FLAGS_NONE, OnSleep, Keep(watched), Drop);
  }
  if (GdkScreen* gdk = screen::OnX11() && desktop::GtkReady()
                           ? gdk_screen_get_default()
                           : nullptr)
  {
    g_signal_connect_data(
        gdk, "monitors-changed", G_CALLBACK(OnMonitorsChanged), Keep(watched),
        [](gpointer kept, GClosure*) { Drop(kept); }, G_CONNECT_DEFAULT);
  }
  for (int sig : {SIGINT, SIGTERM, SIGHUP})
  {
    g_unix_signal_add_full(G_PRIORITY_DEFAULT, sig, OnQuitSignal, Keep(watched),
                           Drop);
  }
}

bool OnBattery()
{
  std::error_code ec;
  for (const auto& e : fs::directory_iterator("/sys/class/power_supply", ec))
  {
    std::ifstream type(e.path() / "type");
    std::ifstream online(e.path() / "online");
    std::string t;
    int on = 1;
    if (type >> t && t == "Mains" && online >> on)
    {
      return on == 0;
    }
  }
  return false;
}

// Opening at login: an XDG autostart entry, which every desktop runs. With a
// systemd user manager it starts Spanly as a user service (spanly.service,
// Restart=on-failure), so a crash is followed by a restart; a quit from the
// menu (a successful exit) or logging out isn't. Without systemd it runs
// Spanly itself.
namespace
{
std::string AutostartFile()
{
  return ConfigDirectory() + "/../autostart/spanly.desktop";
}
std::string ServiceFile()
{
  return ConfigDirectory() + "/../systemd/user/spanly.service";
}
bool HasSystemdUser()
{
  auto runtime = Env("XDG_RUNTIME_DIR");
  return runtime && fs::exists(*runtime + "/systemd/private");
}
}  // namespace

bool LoginItemEnabled()
{
  return fs::exists(AutostartFile());
}

std::optional<int> KeepRunning()
{
  return std::nullopt;
}  // systemd does

void SetLoginItem(bool enabled)
{
  std::error_code ec;
  if (!enabled)
  {
    fs::remove(AutostartFile(), ec);
    if (fs::remove(ServiceFile(), ec))
    {
      g_spawn_command_line_async("systemctl --user daemon-reload", nullptr);
    }
    return;
  }
  std::string exe = fs::read_symlink("/proc/self/exe", ec).string();
  std::string exec = exe;
  if (HasSystemdUser())
  {
    fs::create_directories(fs::path(ServiceFile()).parent_path(), ec);
    std::ofstream(ServiceFile())
        << "# Spanly, started at login by its autostart entry (Open at Login "
           "in its menu).\n"
           "[Unit]\nDescription=Spanly (an Android device as a second "
           "screen)\nPartOf=graphical-session.target\n"
           "After=graphical-session.target\n\n"
           "[Service]\nExecStart=\""
        << exe << "\"\nRestart=on-failure\nRestartSec=3\n";
    g_spawn_command_line_async("systemctl --user daemon-reload", nullptr);
    // The service needs the session's display, which not every desktop gives
    // systemd itself.
    exec =
        "sh -c \"systemctl --user import-environment DISPLAY WAYLAND_DISPLAY "
        "XAUTHORITY XDG_CURRENT_DESKTOP XDG_SESSION_TYPE; exec systemctl "
        "--user start spanly.service\"";
  }
  else
  {
    fs::remove(ServiceFile(), ec);
  }
  fs::create_directories(fs::path(AutostartFile()).parent_path(), ec);
  std::ofstream(AutostartFile())
      << "[Desktop Entry]\nType=Application\nName=Spanly\nIcon=spanly\nExec="
      << exec << "\nX-GNOME-Autostart-enabled=true\n";
}

// MARK: One copy per user, and spanly:// links

namespace
{

constexpr const char* kBusName = "com.caigenix.Spanly";
constexpr const char* kObjectPath = "/com/caigenix/Spanly";
constexpr const char* kInterfaceXml =
    "<node><interface name='com.caigenix.Spanly'>"
    "<method name='OpenUrl'><arg type='s' name='url' direction='in'/></method>"
    "</interface></node>";

using UrlHandler = std::function<void(const std::string&)>;

/// OpenUrl, from a later copy; `handler` is OnOpenUrl's (main thread).
/// GDBus's method-call signature.
// cppcheck-suppress-begin constParameterCallback
void OpenUrlCall(GDBusConnection*, const gchar*, const gchar*, const gchar*,
                 const gchar*, GVariant* params,
                 GDBusMethodInvocation* invocation, gpointer handler)
{
  // cppcheck-suppress-end constParameterCallback
  const gchar* url = nullptr;
  g_variant_get(params, "(&s)", &url);
  std::string u = url ? url : "";
  g_dbus_method_invocation_return_value(invocation, nullptr);
  const auto& open = *static_cast<const UrlHandler*>(handler);
  if (open && !u.empty())
  {
    open(u);
  }
}

}  // namespace

/// The first copy owns com.caigenix.Spanly on the session bus; a later one
/// (e.g. started by a spanly:// link through its .desktop file) passes the link
/// to it and exits.
bool HandOffToRunningApp(const std::string& url)
{
  GDBusConnection* bus = desktop::SessionBus();
  if (!bus)
  {
    return false;
  }
  GVariant* reply = g_dbus_connection_call_sync(
      bus, "org.freedesktop.DBus", "/org/freedesktop/DBus",
      "org.freedesktop.DBus", "RequestName",
      g_variant_new("(su)", kBusName, 4U /* do not queue */),
      G_VARIANT_TYPE("(u)"), G_DBUS_CALL_FLAGS_NONE, -1, nullptr, nullptr);
  if (!reply)
  {
    g_object_unref(bus);
    return false;
  }
  guint32 result = 0;
  g_variant_get(reply, "(u)", &result);
  g_variant_unref(reply);
  // Ours otherwise, for as long as this connection lasts: `bus` stays
  // referenced until the process ends.
  constexpr guint32 kAnotherHasIt = 3;  // DBUS_REQUEST_NAME_REPLY_EXISTS
  if (result != kAnotherHasIt)
  {
    return false;
  }
  constexpr int kAnswerTimeout = 5000;  // ms
  GError* error = nullptr;
  GVariant* done = g_dbus_connection_call_sync(
      bus, kBusName, kObjectPath, kBusName, "OpenUrl",
      g_variant_new("(s)", url.c_str()), nullptr, G_DBUS_CALL_FLAGS_NONE,
      kAnswerTimeout, nullptr, &error);
  if (done)
  {
    g_variant_unref(done);
  }
  if (error)
  {
    g_error_free(error);
  }
  g_object_unref(bus);
  Log("Spanly is already running{}", url.empty() ? "" : "; passed it " + url);
  return true;
}

/// The object keeps `handler` (GLib frees it with the object), and `bus` stays
/// referenced for the object, as long as the app runs.
void OnOpenUrl(std::function<void(const std::string&)> handler)
{
  GDBusConnection* bus = desktop::SessionBus();
  if (!bus)
  {
    return;
  }
  GDBusNodeInfo* info = g_dbus_node_info_new_for_xml(kInterfaceXml, nullptr);
  if (!info)
  {
    g_object_unref(bus);
    return;
  }
  static const GDBusInterfaceVTable kVtable{OpenUrlCall, nullptr, nullptr, {}};
  g_dbus_connection_register_object(
      bus, kObjectPath, info->interfaces[0], &kVtable,
      new UrlHandler(std::move(handler)),
      [](gpointer kept) { delete static_cast<UrlHandler*>(kept); }, nullptr);
  g_dbus_node_info_unref(info);
}

}  // namespace spanly::platform
