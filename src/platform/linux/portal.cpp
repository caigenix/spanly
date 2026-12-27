// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/linux/portal.hpp"

#include <fcntl.h>
#include <gio/gio.h>
#include <gio/gunixfdlist.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

#include "core/log.hpp"
#include "platform/platform.hpp"

namespace spanly::platform::portal
{

namespace
{

constexpr const char* kPortal = "org.freedesktop.portal.Desktop";
constexpr const char* kPath = "/org/freedesktop/portal/desktop";
constexpr const char* kRemoteDesktop = "org.freedesktop.portal.RemoteDesktop";
constexpr const char* kScreenCast = "org.freedesktop.portal.ScreenCast";

/// Waits for the Response signal of one portal request, on a private main
/// context.
class Request
{
 public:
  // Owns its main context and signal subscription.
  Request(const Request&) = delete;
  Request& operator=(const Request&) = delete;
  Request(GDBusConnection* bus, const std::string& token)
      : bus_(bus), context_(g_main_context_new())
  {
    // /org/freedesktop/portal/desktop/request/SENDER/TOKEN, SENDER = our unique
    // name without the leading ':' and with '.' as '_'.
    std::string sender = g_dbus_connection_get_unique_name(bus) + 1;
    std::ranges::replace(sender, '.', '_');
    path_ = std::string(kPath) + "/request/" + sender + "/" + token;
    g_main_context_push_thread_default(context_);
    subscription_ = g_dbus_connection_signal_subscribe(
        bus, kPortal, "org.freedesktop.portal.Request", "Response",
        path_.c_str(), nullptr, G_DBUS_SIGNAL_FLAGS_NO_MATCH_RULE, OnResponse,
        this, nullptr);
  }

  ~Request()
  {
    g_dbus_connection_signal_unsubscribe(bus_, subscription_);
    g_main_context_pop_thread_default(context_);
    g_main_context_unref(context_);
    if (results_)
    {
      g_variant_unref(results_);
    }
  }

  /// The results, or null if refused (response != 0) or no answer within 3
  /// minutes.
  GVariant* Wait()
  {
    constexpr gint64 kLongest = 3 * G_TIME_SPAN_MINUTE;
    gint64 deadline = g_get_monotonic_time() + kLongest;
    while (!done_ && g_get_monotonic_time() < deadline)
    {
      g_main_context_iteration(context_, TRUE);
    }
    return response_ == 0 ? results_ : nullptr;
  }

 private:
  static void OnResponse(GDBusConnection*, const gchar*, const gchar*,
                         const gchar*, const gchar*, GVariant* p, gpointer self)
  {
    auto* r = static_cast<Request*>(self);
    g_variant_get(p, "(u@a{sv})", &r->response_, &r->results_);
    r->done_ = true;
  }

  GDBusConnection* bus_;
  GMainContext* context_;
  std::string path_;
  guint subscription_ = 0;
  bool done_ = false;
  guint32 response_ = 2;
  GVariant* results_ = nullptr;
};

/// Unique among this connection's requests (their paths have its bus name).
std::string NewToken()
{
  gchar* guid = g_dbus_generate_guid();
  std::string token = std::string("spanly_") + guid;
  g_free(guid);
  return token;
}

/// Call a portal method that answers through a Request; returns its results
/// (caller unrefs).
GVariant* SendRequest(GDBusConnection* bus, const char* iface,
                      const char* method,
                      GVariant* (*args)(const std::string&, void*), void* data)
{
  std::string t = NewToken();
  Request r(bus, t);
  GError* error = nullptr;
  GVariant* reply = g_dbus_connection_call_sync(
      bus, kPortal, kPath, iface, method, args(t, data), nullptr,
      G_DBUS_CALL_FLAGS_NONE, -1, nullptr, &error);
  if (!reply)
  {
    Log("desktop portal: {}.{}: {}", iface, method,
        error ? error->message : "failed");
    if (error)
    {
      g_error_free(error);
    }
    return nullptr;
  }
  g_variant_unref(reply);
  GVariant* results = r.Wait();
  return results ? g_variant_ref(results) : nullptr;
}

}  // namespace

std::unique_ptr<PortalSession> PortalSession::Open(
    bool virtual_monitor, std::shared_ptr<screen::Screens> screens,
    Store& store)
{
  GError* error = nullptr;
  GDBusConnection* bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &error);
  if (!bus)
  {
    Log("desktop portal: no session bus ({})", error ? error->message : "?");
    if (error)
    {
      g_error_free(error);
    }
    return nullptr;
  }
  std::unique_ptr<PortalSession> s(new PortalSession(std::move(screens)));
  s->bus_ = bus;

  GVariant* created = SendRequest(
      bus, kRemoteDesktop, "CreateSession",
      [](const std::string& t, void*) {
        GVariantBuilder b;
        g_variant_builder_init(&b, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(&b, "{sv}", "handle_token",
                              g_variant_new_string(t.c_str()));
        g_variant_builder_add(&b, "{sv}", "session_handle_token",
                              g_variant_new_string(("s" + t).c_str()));
        return g_variant_new("(a{sv})", &b);
      },
      nullptr);
  const char* handle = nullptr;
  if (!created || !g_variant_lookup(created, "session_handle", "&s", &handle))
  {
    return nullptr;
  }
  s->session_ = handle;
  s->virtual_monitor_ = virtual_monitor;
  g_variant_unref(created);

  // One remembered answer per kind of screen: a token from a virtual monitor
  // session makes a main-screen request come back with no stream.
  const char* token_key =
      virtual_monitor ? "portalRestoreToken" : "portalRestoreTokenMain";
  struct Ctx
  {
    PortalSession* s;
    std::string restore;
    uint32_t sources;
  } ctx{s.get(), store.String(token_key).value_or(""),
        virtual_monitor ? 4U : 1U};
  GVariant* devices = SendRequest(
      bus, kRemoteDesktop, "SelectDevices",
      [](const std::string& t, void* d) {
        auto* c = static_cast<Ctx*>(d);
        GVariantBuilder b;
        g_variant_builder_init(&b, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(&b, "{sv}", "handle_token",
                              g_variant_new_string(t.c_str()));
        // Keyboard | pointer.
        g_variant_builder_add(&b, "{sv}", "types", g_variant_new_uint32(3));
        g_variant_builder_add(&b, "{sv}", "persist_mode",
                              g_variant_new_uint32(2));  // until revoked
        if (!c->restore.empty())
        {
          g_variant_builder_add(&b, "{sv}", "restore_token",
                                g_variant_new_string(c->restore.c_str()));
        }
        return g_variant_new("(oa{sv})", c->s->session_.c_str(), &b);
      },
      &ctx);
  if (!devices)
  {
    return nullptr;
  }
  g_variant_unref(devices);

  GVariant* sources = SendRequest(
      bus, kScreenCast, "SelectSources",
      [](const std::string& t, void* d) {
        auto* c = static_cast<Ctx*>(d);
        GVariantBuilder b;
        g_variant_builder_init(&b, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(&b, "{sv}", "handle_token",
                              g_variant_new_string(t.c_str()));
        g_variant_builder_add(&b, "{sv}", "types",
                              g_variant_new_uint32(c->sources));
        g_variant_builder_add(&b, "{sv}", "cursor_mode",
                              g_variant_new_uint32(2));  // embedded
        g_variant_builder_add(&b, "{sv}", "multiple",
                              g_variant_new_boolean(FALSE));
        return g_variant_new("(oa{sv})", c->s->session_.c_str(), &b);
      },
      &ctx);
  if (!sources)
  {
    if (virtual_monitor)
    {
      Log("desktop portal: a virtual monitor needs GNOME 46+ or KDE Plasma 6 "
          "(or use Mirror)");
    }
    return nullptr;
  }
  g_variant_unref(sources);

  GVariant* started = SendRequest(
      bus, kRemoteDesktop, "Start",
      [](const std::string& t, void* d) {
        auto* c = static_cast<Ctx*>(d);
        GVariantBuilder b;
        g_variant_builder_init(&b, G_VARIANT_TYPE_VARDICT);
        g_variant_builder_add(&b, "{sv}", "handle_token",
                              g_variant_new_string(t.c_str()));
        return g_variant_new("(osa{sv})", c->s->session_.c_str(), "", &b);
      },
      &ctx);
  if (!started)
  {
    Log("desktop portal: screen sharing was not allowed");
    return nullptr;
  }
  GVariant* streams =
      g_variant_lookup_value(started, "streams", G_VARIANT_TYPE("a(ua{sv})"));
  if (!streams || g_variant_n_children(streams) == 0)
  {
    // A remembered answer that gives no screen (e.g. saved for the other kind
    // of screen) is dropped, so the next try asks again.
    Log("desktop portal: the desktop didn't share a screen{}",
        ctx.restore.empty() ? "" : "; asking again next time");
    store.Remove(token_key);
    if (streams)
    {
      g_variant_unref(streams);
    }
    g_variant_unref(started);
    return nullptr;
  }
  if (const char* restore = nullptr;
      g_variant_lookup(started, "restore_token", "&s", &restore))
  {
    store.Set(token_key, std::string(restore));
  }
  GVariant* props = nullptr;
  g_variant_get_child(streams, 0, "(u@a{sv})", &s->node_, &props);
  g_variant_lookup(props, "size", "(ii)", &s->width_, &s->height_);
  g_variant_unref(props);
  g_variant_unref(streams);
  g_variant_unref(started);

  GUnixFDList* fds = nullptr;
  GVariantBuilder none;
  g_variant_builder_init(&none, G_VARIANT_TYPE_VARDICT);
  GVariant* remote = g_dbus_connection_call_with_unix_fd_list_sync(
      bus, kPortal, kPath, kScreenCast, "OpenPipeWireRemote",
      g_variant_new("(oa{sv})", s->session_.c_str(), &none),
      G_VARIANT_TYPE("(h)"), G_DBUS_CALL_FLAGS_NONE, -1, nullptr, &fds, nullptr,
      &error);
  if (!remote)
  {
    Log("desktop portal: no PipeWire stream ({})",
        error ? error->message : "?");
    if (error)
    {
      g_error_free(error);
    }
    return nullptr;
  }
  gint32 index = 0;
  g_variant_get(remote, "(h)", &index);
  s->fd_ = g_unix_fd_list_get(fds, index, nullptr);
  g_variant_unref(remote);
  g_object_unref(fds);
  Log("desktop portal: sharing PipeWire node {}, {}x{}", s->node_, s->width_,
      s->height_);
  s->screens_->Add(*s);
  return s;
}

PortalSession::~PortalSession()
{
  screens_->Remove(*this);
  if (fd_ >= 0)
  {
    close(fd_);
  }
  if (bus_ && !session_.empty())
  {
    g_dbus_connection_call(bus_, kPortal, session_.c_str(),
                           "org.freedesktop.portal.Session", "Close", nullptr,
                           nullptr, G_DBUS_CALL_FLAGS_NONE, -1, nullptr,
                           nullptr, nullptr);
  }
  if (bus_)
  {
    g_object_unref(bus_);
  }
}

namespace
{

void Notify(GDBusConnection* bus, const char* method, GVariant* args)
{
  g_dbus_connection_call(bus, kPortal, kPath, kRemoteDesktop, method, args,
                         nullptr, G_DBUS_CALL_FLAGS_NONE, -1, nullptr, nullptr,
                         nullptr);
}

GVariant* NoOptions()
{
  return g_variant_new_array(G_VARIANT_TYPE("{sv}"), nullptr, 0);
}

}  // namespace

std::string PortalSession::Source(int /*fps*/) const
{
  return "pipewiresrc name=src do-timestamp=true keepalive-time=1000";
}

void PortalSession::SetUpSource(GstElement* src) const
{
  // A copy for the source to own, which programs Spanly starts don't inherit.
  g_object_set(src, "fd", fcntl(fd_, F_DUPFD_CLOEXEC, 0), "path",
               std::to_string(node_).c_str(), nullptr);
}

void PortalSession::PointerTo(double x, double y)
{
  Notify(bus_, "NotifyPointerMotionAbsolute",
         g_variant_new("(o@a{sv}udd)", session_.c_str(), NoOptions(), node_, x,
                       y));
}

void PortalSession::Button(int evdev_code, bool pressed)
{
  Notify(bus_, "NotifyPointerButton",
         g_variant_new("(o@a{sv}iu)", session_.c_str(), NoOptions(), evdev_code,
                       pressed ? 1U : 0U));
}

/// Whole notches as wheel clicks, fractions (a touchpad) as smooth scrolling.
void PortalSession::Wheel(double dx, double dy)
{
  constexpr double kPixelsPerNotch = 15;  // a touchpad's fractions of a notch
  if (dy == std::trunc(dy) && dx == std::trunc(dx))
  {
    if (dy != 0)
    {
      AxisDiscrete(0, static_cast<int>(dy));
    }
    if (dx != 0)
    {
      AxisDiscrete(1, static_cast<int>(dx));
    }
    return;
  }
  Axis(dx * kPixelsPerNotch, dy * kPixelsPerNotch);
}

void PortalSession::Swipe(double dx, double dy)
{
  Axis(dx, dy);
}

void PortalSession::Axis(double dx, double dy) const
{
  Notify(bus_, "NotifyPointerAxis",
         g_variant_new("(o@a{sv}dd)", session_.c_str(), NoOptions(), dx, dy));
}

void PortalSession::AxisDiscrete(unsigned axis, int steps) const
{
  Notify(
      bus_, "NotifyPointerAxisDiscrete",
      g_variant_new("(o@a{sv}ui)", session_.c_str(), NoOptions(), axis, steps));
}

void PortalSession::SendKeysym(int keysym, bool pressed)
{
  Notify(bus_, "NotifyKeyboardKeysym",
         g_variant_new("(o@a{sv}iu)", session_.c_str(), NoOptions(), keysym,
                       pressed ? 1U : 0U));
}

void PortalSession::SendKey(int evdev_code, bool pressed)
{
  Notify(bus_, "NotifyKeyboardKeycode",
         g_variant_new("(o@a{sv}iu)", session_.c_str(), NoOptions(), evdev_code,
                       pressed ? 1U : 0U));
}

}  // namespace spanly::platform::portal
