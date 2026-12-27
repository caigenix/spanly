// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The menu on Linux: a StatusNotifierItem, the tray icon of KDE Plasma and of
// GNOME with the AppIndicator extension (on by default in Ubuntu), with its
// menu exported over D-Bus as com.canonical.dbusmenu. Plain GIO, no extra
// libraries. Questions are GTK message boxes.
#include <gio/gio.h>
#include <gtk/gtk.h>
#include <unistd.h>

#include <format>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/linux/desktop.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

constexpr const char* kItemPath = "/StatusNotifierItem";
constexpr const char* kMenuPath = "/MenuBar";
constexpr const char* kWatcher = "org.kde.StatusNotifierWatcher";

constexpr const char* kItemXml =
    R"xml(<node><interface name="org.kde.StatusNotifierItem">
<property name="Category" type="s" access="read"/><property name="Id" type="s" access="read"/>
<property name="Title" type="s" access="read"/><property name="Status" type="s" access="read"/>
<property name="WindowId" type="i" access="read"/><property name="IconName" type="s" access="read"/>
<property name="IconThemePath" type="s" access="read"/><property name="IconPixmap" type="a(iiay)" access="read"/>
<property name="OverlayIconName" type="s" access="read"/>
<property name="AttentionIconName" type="s" access="read"/>
<property name="ToolTip" type="(sa(iiay)ss)" access="read"/><property name="ItemIsMenu" type="b" access="read"/>
<property name="Menu" type="o" access="read"/>
<method name="ContextMenu"><arg name="x" type="i" direction="in"/><arg name="y" type="i" direction="in"/></method>
<method name="Activate"><arg name="x" type="i" direction="in"/><arg name="y" type="i" direction="in"/></method>
<method name="SecondaryActivate"><arg name="x" type="i" direction="in"/><arg name="y" type="i" direction="in"/></method>
<method name="Scroll"><arg name="delta" type="i" direction="in"/><arg name="orientation" type="s" direction="in"/></method>
<signal name="NewTitle"/><signal name="NewIcon"/><signal name="NewAttentionIcon"/><signal name="NewToolTip"/>
<signal name="NewStatus"><arg name="status" type="s"/></signal>
</interface></node>)xml";

constexpr const char* kMenuXml =
    R"xml(<node><interface name="com.canonical.dbusmenu">
<property name="Version" type="u" access="read"/><property name="TextDirection" type="s" access="read"/>
<property name="Status" type="s" access="read"/><property name="IconThemePath" type="as" access="read"/>
<method name="GetLayout"><arg type="i" name="parentId" direction="in"/><arg type="i" name="recursionDepth" direction="in"/>
<arg type="as" name="propertyNames" direction="in"/><arg type="u" name="revision" direction="out"/>
<arg type="(ia{sv}av)" name="layout" direction="out"/></method>
<method name="GetGroupProperties"><arg type="ai" name="ids" direction="in"/><arg type="as" name="propertyNames" direction="in"/>
<arg type="a(ia{sv})" name="properties" direction="out"/></method>
<method name="GetProperty"><arg type="i" name="id" direction="in"/><arg type="s" name="name" direction="in"/>
<arg type="v" name="value" direction="out"/></method>
<method name="Event"><arg type="i" name="id" direction="in"/><arg type="s" name="eventId" direction="in"/>
<arg type="v" name="data" direction="in"/><arg type="u" name="timestamp" direction="in"/></method>
<method name="EventGroup"><arg type="a(isvu)" name="events" direction="in"/><arg type="ai" name="idErrors" direction="out"/></method>
<method name="AboutToShow"><arg type="i" name="id" direction="in"/><arg type="b" name="needUpdate" direction="out"/></method>
<method name="AboutToShowGroup"><arg type="ai" name="ids" direction="in"/><arg type="ai" name="updatesNeeded" direction="out"/>
<arg type="ai" name="idErrors" direction="out"/></method>
<signal name="ItemsPropertiesUpdated"><arg type="a(ia{sv})" name="updatedProps"/><arg type="a(ias)" name="removedProps"/></signal>
<signal name="LayoutUpdated"><arg type="u" name="revision"/><arg type="i" name="parent"/></signal>
</interface></node>)xml";

/// One menu entry as dbusmenu sees it; its id is its index (0 is the root).
struct Entry
{
  MenuItem::Kind kind = MenuItem::Kind::kSubmenu;
  std::string label;
  bool enabled = true;
  bool checked = false;
  std::vector<int> children;
};

class SniTray : public Tray
{
 public:
  explicit SniTray(std::function<std::vector<MenuItem>()> build)
      : build_(std::move(build))
  {
    bus_ = desktop::SessionBus();
    if (!bus_)
    {
      Log("no session bus: no tray icon (settings: {}/settings, or see --help)",
          ConfigDirectory());
      return;
    }
    item_ = g_dbus_node_info_new_for_xml(kItemXml, nullptr);
    menu_ = g_dbus_node_info_new_for_xml(kMenuXml, nullptr);
    static const GDBusInterfaceVTable kItemVtable{
        ItemCall, ItemProperty, nullptr, {}};
    static const GDBusInterfaceVTable kMenuVtable{
        MenuCall, MenuProperty, nullptr, {}};
    item_id_ =
        g_dbus_connection_register_object(bus_, kItemPath, item_->interfaces[0],
                                          &kItemVtable, this, nullptr, nullptr);
    menu_id_ =
        g_dbus_connection_register_object(bus_, kMenuPath, menu_->interfaces[0],
                                          &kMenuVtable, this, nullptr, nullptr);
    name_ = std::format("org.kde.StatusNotifierItem-{}-1", getpid());
    own_id_ = g_bus_own_name_on_connection(bus_, name_.c_str(),
                                           G_BUS_NAME_OWNER_FLAGS_NONE, nullptr,
                                           nullptr, nullptr, nullptr);
    // Register with the tray host now and whenever it (re)starts, e.g. after
    // GNOME Shell restarts.
    watch_id_ = g_bus_watch_name_on_connection(
        bus_, kWatcher, G_BUS_NAME_WATCHER_FLAGS_NONE, WatcherAppeared,
        WatcherVanished, this, nullptr);
    Rebuild();
  }

  // Owns its bus reference and registrations.
  SniTray(const SniTray&) = delete;
  SniTray& operator=(const SniTray&) = delete;

  ~SniTray() override
  {
    if (!bus_)
    {
      return;
    }
    g_bus_unwatch_name(watch_id_);
    g_bus_unown_name(own_id_);
    g_dbus_connection_unregister_object(bus_, item_id_);
    g_dbus_connection_unregister_object(bus_, menu_id_);
    g_dbus_node_info_unref(item_);
    g_dbus_node_info_unref(menu_);
    g_object_unref(bus_);
  }

  /// Called every couple of seconds: also refreshes the menu, which the host
  /// only reads when told it changed (some hosts never ask before showing it).
  void SetState(TrayState state) override
  {
    if (!bus_)
    {
      return;
    }
    if (state != state_)
    {
      state_ = state;
      Emit(kItemPath, "org.kde.StatusNotifierItem", "NewIcon", nullptr);
      Emit(kItemPath, "org.kde.StatusNotifierItem", "NewToolTip", nullptr);
      Emit(kItemPath, "org.kde.StatusNotifierItem", "NewStatus",
           g_variant_new("(s)", Status()));
    }
    Rebuild();
  }

 private:
  const char* Icon() const
  {
    return state_ == TrayState::kWarning     ? "dialog-warning-symbolic"
           : state_ == TrayState::kStreaming ? "screen-shared-symbolic"
                                             : "video-display-symbolic";
  }
  const char* Status() const
  {
    return state_ == TrayState::kWarning ? "NeedsAttention" : "Active";
  }
  const char* Tip() const
  {
    return state_ == TrayState::kStreaming ? "Streaming to your device"
           : state_ == TrayState::kWarning ? "Spanly needs attention"
                                           : "Connect an Android device";
  }

  void Emit(const char* path, const char* iface, const char* signal,
            GVariant* args)
  {
    g_dbus_connection_emit_signal(bus_, nullptr, path, iface, signal, args,
                                  nullptr);
  }

  static void WatcherAppeared(GDBusConnection* bus, const gchar*, const gchar*,
                              gpointer self)
  {
    auto* t = static_cast<SniTray*>(self);
    g_dbus_connection_call(
        bus, kWatcher, "/StatusNotifierWatcher", kWatcher,
        "RegisterStatusNotifierItem", g_variant_new("(s)", t->name_.c_str()),
        nullptr, G_DBUS_CALL_FLAGS_NONE, -1, nullptr, nullptr, nullptr);
    if (!t->registered_)
    {
      Log("tray icon added");
    }
    t->registered_ = true;
  }

  static void WatcherVanished(GDBusConnection*, const gchar*, gpointer self)
  {
    auto* t = static_cast<SniTray*>(self);
    if (t->registered_ || !t->warned_)
    {
      Log("no tray on this desktop (on GNOME, turn on the AppIndicator "
          "extension); settings: {}/settings",
          ConfigDirectory());
    }
    t->registered_ = false;
    t->warned_ = true;
  }

  // MARK: StatusNotifierItem

  // GDBus's property-getter signature.
  // cppcheck-suppress-begin constParameterCallback
  static GVariant* ItemProperty(GDBusConnection*, const gchar*, const gchar*,
                                const gchar*, const gchar* name, GError**,
                                gpointer self)
  {
    // cppcheck-suppress-end constParameterCallback
    const auto* t = static_cast<const SniTray*>(self);
    std::string_view n = name;
    if (n == "Category")
    {
      return g_variant_new_string("Hardware");
    }
    if (n == "Id")
    {
      return g_variant_new_string("spanly");
    }
    if (n == "Title")
    {
      return g_variant_new_string("Spanly");
    }
    if (n == "Status")
    {
      return g_variant_new_string(t->Status());
    }
    if (n == "WindowId")
    {
      return g_variant_new_int32(0);
    }
    if (n == "IconName")
    {
      return g_variant_new_string(t->Icon());
    }
    if (n == "AttentionIconName")
    {
      return g_variant_new_string("dialog-warning-symbolic");
    }
    if (n == "IconThemePath" || n == "OverlayIconName")
    {
      return g_variant_new_string("");
    }
    if (n == "IconPixmap")
    {
      return g_variant_new_array(G_VARIANT_TYPE("(iiay)"), nullptr, 0);
    }
    if (n == "ItemIsMenu")
    {
      return g_variant_new_boolean(TRUE);
    }
    if (n == "Menu")
    {
      return g_variant_new_object_path(kMenuPath);
    }
    if (n == "ToolTip")
    {
      return g_variant_new(
          "(s@a(iiay)ss)", "",
          g_variant_new_array(G_VARIANT_TYPE("(iiay)"), nullptr, 0), "Spanly",
          t->Tip());
    }
    return nullptr;
  }

  /// Clicks open the menu by themselves (ItemIsMenu); nothing else to do.
  static void ItemCall(GDBusConnection*, const gchar*, const gchar*,
                       const gchar*, const gchar*, GVariant*,
                       GDBusMethodInvocation* invocation, gpointer)
  {
    g_dbus_method_invocation_return_value(invocation, nullptr);
  }

  // MARK: dbusmenu

  /// Make the menu again and tell the host if it changed. Labels and state are
  /// compared too.
  void Rebuild()
  {
    std::vector<Entry> entries(1);
    std::vector<std::function<void()>> actions(1);
    std::string signature;
    // A menu holds its submenus: as deep as Spanly makes them.
    // NOLINTNEXTLINE(misc-no-recursion)
    auto add = [&](auto&& self, const std::vector<MenuItem>& items,
                   int parent) -> void {
      for (const auto& i : items)
      {
        int id = static_cast<int>(entries.size());
        entries.push_back({i.kind, i.title, i.enabled, i.checked, {}});
        actions.push_back(i.action);
        entries[static_cast<size_t>(parent)].children.push_back(id);
        signature +=
            std::format("{}:{}:{}:{}:{}|", parent, static_cast<int>(i.kind),
                        i.title, i.enabled, i.checked);
        if (i.kind == MenuItem::Kind::kSubmenu)
        {
          self(self, i.children, id);
        }
      }
    };
    add(add, build_(), 0);
    actions_ = std::move(actions);
    if (signature == signature_)
    {
      return;
    }
    signature_ = std::move(signature);
    entries_ = std::move(entries);
    ++revision_;
    Emit(kMenuPath, "com.canonical.dbusmenu", "LayoutUpdated",
         g_variant_new("(ui)", revision_, 0));
  }

  GVariant* Properties(int id) const
  {
    GVariantBuilder b;
    g_variant_builder_init(&b, G_VARIANT_TYPE_VARDICT);
    const Entry& e = entries_[static_cast<size_t>(id)];
    if (id == 0)
    {
      g_variant_builder_add(&b, "{sv}", "children-display",
                            g_variant_new_string("submenu"));
    }
    else if (e.kind == MenuItem::Kind::kSeparator)
    {
      g_variant_builder_add(&b, "{sv}", "type",
                            g_variant_new_string("separator"));
    }
    else
    {
      std::string label;  // '_' marks a mnemonic in dbusmenu
      for (char c : e.label)
      {
        label += c == '_' ? std::string("__") : std::string(1, c);
      }
      g_variant_builder_add(&b, "{sv}", "label",
                            g_variant_new_string(label.c_str()));
      if (!e.enabled)
      {
        g_variant_builder_add(&b, "{sv}", "enabled",
                              g_variant_new_boolean(FALSE));
      }
      if (e.checked)
      {
        g_variant_builder_add(&b, "{sv}", "toggle-type",
                              g_variant_new_string("checkmark"));
        g_variant_builder_add(&b, "{sv}", "toggle-state",
                              g_variant_new_int32(1));
      }
      if (e.kind == MenuItem::Kind::kSubmenu)
      {
        g_variant_builder_add(&b, "{sv}", "children-display",
                              g_variant_new_string("submenu"));
      }
    }
    return g_variant_builder_end(&b);
  }

  // NOLINTNEXTLINE(misc-no-recursion): as deep as the menu
  GVariant* Layout(int id, int depth) const
  {
    GVariantBuilder children;
    g_variant_builder_init(&children, G_VARIANT_TYPE("av"));
    if (depth != 0)
    {
      for (int c : entries_[static_cast<size_t>(id)].children)
      {
        g_variant_builder_add(&children, "v", Layout(c, depth - 1));
      }
    }
    return g_variant_new("(i@a{sv}av)", id, Properties(id), &children);
  }

  bool Valid(int id) const
  {
    return id >= 0 && static_cast<size_t>(id) < entries_.size();
  }

  void Clicked(int id)
  {
    if (id <= 0 || static_cast<size_t>(id) >= actions_.size() ||
        !actions_[static_cast<size_t>(id)])
    {
      return;
    }
    // After the D-Bus reply: the action may ask a question or rebuild the menu.
    RunOnMain([this, action = actions_[static_cast<size_t>(id)]] {
      action();
      Rebuild();
    });
  }

  static GVariant* MenuProperty(GDBusConnection*, const gchar*, const gchar*,
                                const gchar*, const gchar* name, GError**,
                                gpointer)
  {
    std::string_view n = name;
    if (n == "Version")
    {
      return g_variant_new_uint32(3);
    }
    if (n == "TextDirection")
    {
      return g_variant_new_string("ltr");
    }
    if (n == "Status")
    {
      return g_variant_new_string("normal");
    }
    if (n == "IconThemePath")
    {
      return g_variant_new_strv(nullptr, 0);
    }
    return nullptr;
  }

  static void MenuCall(GDBusConnection*, const gchar*, const gchar*,
                       const gchar*, const gchar* method, GVariant* params,
                       GDBusMethodInvocation* invocation, gpointer self)
  {
    auto* t = static_cast<SniTray*>(self);
    std::string_view m = method;
    if (m == "GetLayout")
    {
      gint32 parent = 0;
      gint32 depth = -1;
      g_variant_get(params, "(ii^a&s)", &parent, &depth, nullptr);
      if (!t->Valid(parent))
      {
        parent = 0;
      }
      return g_dbus_method_invocation_return_value(
          invocation, g_variant_new("(u@(ia{sv}av))", t->revision_,
                                    t->Layout(parent, depth)));
    }
    if (m == "GetGroupProperties")
    {
      GVariantIter* ids = nullptr;
      g_variant_get(params, "(aias)", &ids, nullptr);
      GVariantBuilder b;
      g_variant_builder_init(&b, G_VARIANT_TYPE("a(ia{sv})"));
      gint32 id = 0;
      bool any = false;
      while (g_variant_iter_next(ids, "i", &id))
      {
        any = true;
        if (t->Valid(id))
        {
          g_variant_builder_add(&b, "(i@a{sv})", id, t->Properties(id));
        }
      }
      g_variant_iter_free(ids);
      if (!any)  // all of them
      {
        for (size_t i = 0; i < t->entries_.size(); ++i)
        {
          g_variant_builder_add(&b, "(i@a{sv})", static_cast<gint32>(i),
                                t->Properties(static_cast<int>(i)));
        }
      }
      return g_dbus_method_invocation_return_value(
          invocation, g_variant_new("(a(ia{sv}))", &b));
    }
    if (m == "GetProperty")
    {
      gint32 id = 0;
      const gchar* name = nullptr;
      g_variant_get(params, "(i&s)", &id, &name);
      GVariant* props = t->Properties(t->Valid(id) ? id : 0);
      // A reference of our own.
      GVariant* value = g_variant_lookup_value(props, name, nullptr);
      g_variant_unref(g_variant_ref_sink(props));
      if (!value)
      {
        value = g_variant_ref_sink(g_variant_new_string(""));
      }
      // "(v)" takes a reference of its own, so ours is still ours to drop.
      g_dbus_method_invocation_return_value(invocation,
                                            g_variant_new("(v)", value));
      g_variant_unref(value);
      return;
    }
    if (m == "Event")
    {
      gint32 id = 0;
      const gchar* event = nullptr;
      g_variant_get(params, "(i&svu)", &id, &event, nullptr, nullptr);
      if (std::string_view(event) == "clicked")
      {
        t->Clicked(id);
      }
      return g_dbus_method_invocation_return_value(invocation, nullptr);
    }
    if (m == "EventGroup")
    {
      GVariantIter* events = nullptr;
      g_variant_get(params, "(a(isvu))", &events);
      gint32 id = 0;
      const gchar* event = nullptr;
      while (
          g_variant_iter_next(events, "(i&svu)", &id, &event, nullptr, nullptr))
      {
        if (std::string_view(event) == "clicked")
        {
          t->Clicked(id);
        }
      }
      g_variant_iter_free(events);
      return g_dbus_method_invocation_return_value(
          invocation, g_variant_new("(@ai)", Empty("ai")));
    }
    if (m == "AboutToShow")
    {
      uint32_t before = t->revision_;
      t->Rebuild();
      return g_dbus_method_invocation_return_value(
          invocation, g_variant_new("(b)", t->revision_ != before));
    }
    if (m == "AboutToShowGroup")
    {
      t->Rebuild();
      return g_dbus_method_invocation_return_value(
          invocation, g_variant_new("(@ai@ai)", Empty("ai"), Empty("ai")));
    }
    g_dbus_method_invocation_return_dbus_error(
        invocation, "org.freedesktop.DBus.Error.UnknownMethod", method);
  }

  static GVariant* Empty(const char* type)
  {
    return g_variant_new_array(g_variant_type_element(G_VARIANT_TYPE(type)),
                               nullptr, 0);
  }

  std::function<std::vector<MenuItem>()> build_;
  GDBusConnection* bus_ = nullptr;  // a reference of its own
  GDBusNodeInfo* item_ = nullptr;
  GDBusNodeInfo* menu_ = nullptr;
  guint item_id_ = 0;
  guint menu_id_ = 0;
  guint own_id_ = 0;
  guint watch_id_ = 0;
  std::string name_;
  bool registered_ = false;
  bool warned_ = false;
  TrayState state_ = TrayState::kIdle;
  std::vector<Entry> entries_{1};
  std::vector<std::function<void()>> actions_{1};
  std::string signature_ = "none";
  uint32_t revision_ = 0;
};

}  // namespace

std::unique_ptr<Tray> Tray::Create(std::function<std::vector<MenuItem>()> build)
{
  return std::make_unique<SniTray>(std::move(build));
}

namespace
{

/// A GTK message box; it runs the main loop while it waits, so streaming
/// carries on.
bool Question(const std::string& title, const std::string& message,
              const std::string& ok, const std::string& cancel,
              const std::shared_ptr<std::function<void()>>& close)
{
  GtkWidget* d =
      gtk_message_dialog_new(nullptr, GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION,
                             GTK_BUTTONS_NONE, "%s", title.c_str());
  gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "%s",
                                           message.c_str());
  if (!cancel.empty())
  {
    gtk_dialog_add_button(GTK_DIALOG(d), cancel.c_str(), GTK_RESPONSE_CANCEL);
  }
  gtk_dialog_add_button(GTK_DIALOG(d), ok.c_str(), GTK_RESPONSE_OK);
  gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_OK);
  gtk_window_set_title(GTK_WINDOW(d), "Spanly");
  gtk_window_set_keep_above(GTK_WINDOW(d), TRUE);
  if (close)
  {
    *close = [d] { gtk_dialog_response(GTK_DIALOG(d), GTK_RESPONSE_CANCEL); };
  }
  int response = gtk_dialog_run(GTK_DIALOG(d));
  if (close)
  {
    *close = nullptr;
  }
  gtk_widget_destroy(d);
  return response == GTK_RESPONSE_OK;
}

}  // namespace

bool Ask(const std::string& title, const std::string& message,
         const std::string& ok, const std::string& cancel)
{
  if (!desktop::GtkReady())
  {
    Log("{} -> {}", title, ok);  // no display to ask on: go ahead
    return true;
  }
  return Question(title, message, ok, cancel, nullptr);
}

bool Confirm(const std::string& title, const std::string& message,
             const std::string& ok, const std::string& cancel,
             const std::shared_ptr<std::function<void()>>& close)
{
  if (!desktop::GtkReady())
  {
    Log("{} -> no (no display to ask on)", title);
    return false;
  }
  return Question(title, message, ok, cancel, close);
}

}  // namespace spanly::platform
