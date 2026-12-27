// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on Linux showing the device's own screen (the reverse direction):
// H.264 from the device decoded by GStreamer (in hardware when a decoder is
// installed) into a GTK window, and mouse and keyboard input there turned into
// taps, swipes and typing on the device.
#include <gdk/gdkkeysyms.h>
#include <gst/app/gstappsrc.h>
#include <gst/gst.h>
#include <gtk/gtk.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

#include "core/log.hpp"
#include "core/protocol/remote_key.hpp"
#include "platform/linux/desktop.hpp"
#include "platform/linux/gtk_window.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

// GDK keys, and what each is on Android.
constexpr auto kKeys = std::to_array<std::pair<guint, uint16_t>>({
    {GDK_KEY_Return, remote_key::kEnter},
    {GDK_KEY_KP_Enter, remote_key::kEnter},
    {GDK_KEY_BackSpace, remote_key::kBackspace},
    {GDK_KEY_Delete, remote_key::kForwardDelete},
    {GDK_KEY_KP_Delete, remote_key::kForwardDelete},
    {GDK_KEY_Tab, remote_key::kTab},
    {GDK_KEY_Left, remote_key::kLeft},
    {GDK_KEY_Right, remote_key::kRight},
    {GDK_KEY_Down, remote_key::kDown},
    {GDK_KEY_Up, remote_key::kUp},
});

// 16:10
constexpr int kFirstWidth = 900;
constexpr int kFirstHeight = 563;
// Window pixels one mouse-wheel notch scrolls.
constexpr double kWheelStep = 40;
constexpr double kTouchpadStep = 4;  // touchpads report finer steps

class GtkVideoWindow : public VideoWindow
{
 public:
  static std::unique_ptr<VideoWindow> Make(const std::string& title,
                                           Input input)
  {
    gst_init(nullptr, nullptr);
    GError* error = nullptr;
    // Shown as soon as decoded (sync=false): there is no playback clock to
    // follow.
    GstElement* pipeline = gst_parse_launch(
        "appsrc name=src is-live=true format=time do-timestamp=true "
        "caps=video/x-h264,stream-format=byte-stream,alignment=au ! h264parse "
        "! decodebin ! videoconvert ! "
        "gtksink name=sink sync=false",
        &error);
    if (!pipeline)
    {
      Log("device window: {}", error ? error->message : "pipeline failed");
      if (error)
      {
        g_error_free(error);
      }
      return nullptr;
    }
    if (error)
    {
      g_error_free(error);
    }
    return std::unique_ptr<VideoWindow>(
        new GtkVideoWindow(title, std::move(input), pipeline));
  }

  ~GtkVideoWindow() override
  {
    // The sink lets go of the widget first.
    gst_element_set_state(pipeline_, GST_STATE_NULL);
    gst_object_unref(src_);
    gst_object_unref(pipeline_);
    gtk_widget_destroy(window_);
    g_object_unref(video_);
  }

  GtkVideoWindow(const GtkVideoWindow&) = delete;
  GtkVideoWindow& operator=(const GtkVideoWindow&) = delete;

  void Show() override
  {
    gtk_widget_show_all(window_);
    gtk_window_present(GTK_WINDOW(window_));
  }

  void Close() override
  {
    gtk_widget_hide(window_);
    if (input_.closed)
    {
      input_.closed();
    }
  }

  void SetControlHint(const std::string& hint) override
  {
    gtk_header_bar_set_subtitle(GTK_HEADER_BAR(header_),
                                hint.empty() ? nullptr : hint.c_str());
  }

  /// New stream geometry: shape the window like the device's screen.
  void SetVideoSize(int w, int h) override
  {
    if (w <= 0 || h <= 0)
    {
      return;
    }
    video_w_ = w;
    video_h_ = h;
    GdkDisplay* display = gtk_widget_get_display(window_);
    GdkWindow* gdk = gtk_widget_get_window(window_);
    GdkMonitor* monitor =
        gdk ? gdk_display_get_monitor_at_window(display, gdk) : nullptr;
    if (!monitor)
    {
      monitor = gdk_display_get_primary_monitor(display);
    }
    if (!monitor)
    {
      monitor = gdk_display_get_monitor(display, 0);
    }
    GdkRectangle area = gtk::kUnknownArea;
    if (monitor)
    {
      gdk_monitor_get_workarea(monitor, &area);
    }
    double height =
        std::min(area.height * gtk::kScreenShare, static_cast<double>(h));
    gtk_window_resize(GTK_WINDOW(window_), static_cast<int>(height * w / h),
                      static_cast<int>(height));
  }

  void Config(ByteView annex_b) override { units_.Config(annex_b); }

  void ShowFrame(ByteView annex_b) override
  {
    if (GstBuffer* b = units_.Next(annex_b))
    {
      gst_app_src_push_buffer(GST_APP_SRC(src_), b);
    }
  }

 private:
  GtkVideoWindow(const std::string& title, Input input, GstElement* pipeline)
      : input_(std::move(input)),
        pipeline_(pipeline),
        src_(gst_bin_get_by_name(GST_BIN(pipeline), "src"))
  {
    // Software decoding in slices, not frames: frame threads hold pictures
    // back.
    g_signal_connect(
        pipeline_, "deep-element-added",
        G_CALLBACK(+[](GstBin*, GstBin*, GstElement* e, gpointer) {
          GstElementFactory* f = gst_element_get_factory(e);
          if (f && std::string_view(GST_OBJECT_NAME(f)) == "avdec_h264")
          {
            gst_util_set_object_arg(G_OBJECT(e), "thread-type", "slice");
          }
        }),
        nullptr);
    GstElement* sink = gst_bin_get_by_name(GST_BIN(pipeline_), "sink");
    g_object_get(sink, "widget", &video_, nullptr);  // a reference of our own
    GstPad* pad = gst_element_get_static_pad(sink, "sink");
    gst_pad_add_probe(
        pad, GST_PAD_PROBE_TYPE_BUFFER,
        [](GstPad* pad, GstPadProbeInfo*, gpointer) {
          GstCaps* caps = gst_pad_get_current_caps(pad);
          GstStructure* st = caps ? gst_caps_get_structure(caps, 0) : nullptr;
          int w = 0;
          int h = 0;
          if (st)
          {
            gst_structure_get_int(st, "width", &w);
            gst_structure_get_int(st, "height", &h);
          }
          if (caps)
          {
            gst_caps_unref(caps);
          }
          Log("device window: showing the device's screen, {}x{}", w, h);
          return GST_PAD_PROBE_REMOVE;  // only the first picture
        },
        nullptr, nullptr);
    gst_object_unref(pad);
    gst_object_unref(sink);
    GstBus* bus = gst_element_get_bus(pipeline_);
    gst_bus_add_watch(
        bus,
        [](GstBus*, GstMessage* m, gpointer) -> gboolean {
          if (GST_MESSAGE_TYPE(m) == GST_MESSAGE_ERROR)
          {
            GError* e = nullptr;
            gst_message_parse_error(m, &e, nullptr);
            Log("device window: {}", e ? e->message : "decoding failed");
            if (e)
            {
              g_error_free(e);
            }
          }
          return TRUE;
        },
        nullptr);
    gst_object_unref(bus);

    window_ = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(window_), kFirstWidth, kFirstHeight);
    header_ = gtk_header_bar_new();
    gtk_header_bar_set_title(GTK_HEADER_BAR(header_), title.c_str());
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(header_), TRUE);
    struct Button
    {
      const char* icon;
      const char* label;
      remote_key::Action action;
    };
    // Packed from the right.
    constexpr auto kButtons = std::to_array<Button>(
        {{"view-app-grid-symbolic", "Recents", remote_key::Action::kRecents},
         {"go-home-symbolic", "Home", remote_key::Action::kHome},
         {"go-previous-symbolic", "Back", remote_key::Action::kBack}});
    for (const Button& each : kButtons)
    {
      GtkWidget* b =
          gtk_button_new_from_icon_name(each.icon, GTK_ICON_SIZE_BUTTON);
      gtk_widget_set_tooltip_text(b, each.label);
      gtk_widget_set_can_focus(b, FALSE);  // keys keep going to the device
      g_object_set_data(G_OBJECT(b), "spanly-action",
                        GINT_TO_POINTER(std::to_underlying(each.action)));
      g_signal_connect(b, "clicked",
                       G_CALLBACK(+[](GtkButton* b, gpointer self) {
                         auto a = GPOINTER_TO_INT(
                             g_object_get_data(G_OBJECT(b), "spanly-action"));
                         static_cast<GtkVideoWindow*>(self)->Action(
                             static_cast<remote_key::Action>(a));
                       }),
                       this);
      gtk_header_bar_pack_end(GTK_HEADER_BAR(header_), b);
    }
    gtk_window_set_titlebar(GTK_WINDOW(window_), header_);
    gtk_container_add(GTK_CONTAINER(window_), video_);

    gtk_widget_add_events(video_, GDK_BUTTON_PRESS_MASK |
                                      GDK_BUTTON_RELEASE_MASK |
                                      GDK_BUTTON1_MOTION_MASK |
                                      GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
    g_signal_connect(video_, "button-press-event", G_CALLBACK(OnButton), this);
    g_signal_connect(video_, "button-release-event", G_CALLBACK(OnButton),
                     this);
    g_signal_connect(video_, "motion-notify-event", G_CALLBACK(OnMotion), this);
    g_signal_connect(video_, "scroll-event", G_CALLBACK(OnScroll), this);
    g_signal_connect(window_, "key-press-event", G_CALLBACK(OnKey), this);
    g_signal_connect(
        window_, "delete-event",
        G_CALLBACK(+[](GtkWidget*, GdkEvent*, gpointer self) -> gboolean {
          static_cast<GtkVideoWindow*>(self)->Close();
          return TRUE;  // destroyed with this object
        }),
        this);
    gst_element_set_state(pipeline_, GST_STATE_PLAYING);
  }

  /// The letterboxed picture inside the widget.
  GdkRectangle VideoRect() const
  {
    int w = gtk_widget_get_allocated_width(video_);
    int h = gtk_widget_get_allocated_height(video_);
    double scale = std::min(static_cast<double>(w) / video_w_,
                            static_cast<double>(h) / video_h_);
    int vw = static_cast<int>(video_w_ * scale);
    int vh = static_cast<int>(video_h_ * scale);
    return {(w - vw) / 2, (h - vh) / 2, vw, vh};
  }

  /// A position in the widget as fractions of the device's screen.
  std::pair<float, float> Position(double x, double y) const
  {
    GdkRectangle r = VideoRect();
    if (r.width <= 0 || r.height <= 0)
    {
      return {0, 0};
    }
    return {std::clamp(static_cast<float>((x - r.x) / r.width), 0.0F, 1.0F),
            std::clamp(static_cast<float>((y - r.y) / r.height), 0.0F, 1.0F)};
  }

  void SendPointer(TouchAction action, double x, double y) const
  {
    auto [fx, fy] = Position(x, y);
    if (input_.pointer)
    {
      input_.pointer(action, fx, fy);
    }
  }

  void Action(remote_key::Action a) const
  {
    if (input_.key)
    {
      input_.key(remote_key::Global(a));
    }
  }

  // cppcheck-suppress constParameterCallback ; GTK's signal signature
  static gboolean OnButton(GtkWidget*, GdkEventButton* e, gpointer self)
  {
    auto* w = static_cast<GtkVideoWindow*>(self);
    gtk_widget_grab_focus(w->window_);
    if (e->type == GDK_BUTTON_PRESS)
    {
      if (e->button == GDK_BUTTON_PRIMARY)
      {
        w->SendPointer(TouchAction::kDown, e->x, e->y);
      }
      if (e->button == GDK_BUTTON_SECONDARY)
      {
        w->SendPointer(TouchAction::kLongPress, e->x, e->y);
      }
      if (e->button == gtk::kButtonBack)
      {
        w->Action(remote_key::Action::kBack);
      }
    }
    else if (e->type == GDK_BUTTON_RELEASE && e->button == GDK_BUTTON_PRIMARY)
    {
      w->SendPointer(TouchAction::kUp, e->x, e->y);
    }
    return TRUE;
  }

  static gboolean OnMotion(GtkWidget*, GdkEventMotion* e, gpointer self)
  {
    if (e->state & GDK_BUTTON1_MASK)
    {
      static_cast<GtkVideoWindow*>(self)->SendPointer(TouchAction::kMove, e->x,
                                                      e->y);
    }
    return TRUE;
  }

  /// Scrolling down moves the content up, like a swipe up on the device.
  static gboolean OnScroll(GtkWidget*, GdkEventScroll* e, gpointer self)
  {
    auto* w = static_cast<GtkVideoWindow*>(self);
    GdkRectangle r = w->VideoRect();
    if (r.width <= 0 || r.height <= 0 || !w->input_.scroll)
    {
      return TRUE;
    }
    double dx = 0;
    double dy = 0;
    switch (e->direction)
    {
      case GDK_SCROLL_UP:
        dy = -1;
        break;
      case GDK_SCROLL_DOWN:
        dy = 1;
        break;
      case GDK_SCROLL_LEFT:
        dx = -1;
        break;
      case GDK_SCROLL_RIGHT:
        dx = 1;
        break;
      case GDK_SCROLL_SMOOTH:
        gdk_event_get_scroll_deltas(reinterpret_cast<GdkEvent*>(e), &dx, &dy);
        break;
    }
    GdkDevice* device =
        gdk_event_get_source_device(reinterpret_cast<GdkEvent*>(e));
    double step = device && gdk_device_get_source(device) == GDK_SOURCE_TOUCHPAD
                      ? kTouchpadStep
                      : kWheelStep;
    auto [x, y] = w->Position(e->x, e->y);
    w->input_.scroll(x, y, static_cast<float>(-dx * step / r.width),
                     static_cast<float>(-dy * step / r.height));
    return TRUE;
  }

  static gboolean OnKey(GtkWidget*, GdkEventKey* e, gpointer self)
  {
    auto* w = static_cast<GtkVideoWindow*>(self);
    if (!w->input_.key)
    {
      return FALSE;
    }
    if (e->state & (GDK_CONTROL_MASK | GDK_MOD1_MASK | GDK_SUPER_MASK))
    {
      return FALSE;  // shortcuts stay here
    }
    if (e->keyval == GDK_KEY_Escape)
    {
      return w->Action(remote_key::Action::kBack), TRUE;
    }
    if (const auto* it = std::ranges::find(kKeys, e->keyval,
                                           &std::pair<guint, uint16_t>::first);
        it != std::end(kKeys))
    {
      w->input_.key(remote_key::AndroidKey(it->second));
      return TRUE;
    }
    gunichar c = gdk_keyval_to_unicode(e->keyval);
    if (remote_key::IsControl(c))
    {
      return FALSE;
    }
    constexpr size_t kLongest = 6;  // bytes GLib may write
    std::array<char, kLongest> utf8{};
    auto n = static_cast<size_t>(g_unichar_to_utf8(c, utf8.data()));
    w->input_.key(remote_key::Text({utf8.data(), n}));
    return TRUE;
  }

  Input input_;
  GstElement* pipeline_;
  GstElement* src_;
  GtkWidget* video_ = nullptr;
  GtkWidget* window_ = nullptr;
  GtkWidget* header_ = nullptr;
  // until SetVideoSize
  int video_w_ = 1;
  int video_h_ = 1;
  gtk::AccessUnits units_;
};

}  // namespace

std::unique_ptr<VideoWindow> VideoWindow::Create(const std::string& title,
                                                 Input input)
{
  if (!Supports(Feature::kDeviceWindow))
  {
    return nullptr;
  }
  return GtkVideoWindow::Make(title, std::move(input));
}

}  // namespace spanly::platform
