// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on Linux showing another computer's screen (this computer is the
// viewer): H.264 decoded by GStreamer (in hardware when a decoder is
// installed) into a GTK window, full screen by default, and this computer's
// mouse and keyboard sent to the other computer as they are (keys by their
// evdev code, so by their place on the keyboard: the other computer applies
// its own layout).
#include <gst/app/gstappsrc.h>
#include <gst/gst.h>
#include <gtk/gtk.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

#include "core/log.hpp"
#include "core/protocol/hid.hpp"
#include "core/ring.hpp"
#include "platform/linux/gtk_window.hpp"
#include "platform/platform.hpp"
#include "platform/viewer.hpp"

namespace spanly::platform
{

namespace
{

constexpr int kEvdevF = 33;  // KEY_F, for the full-screen chord
// GDK's hardware key codes are X11's: evdev + 8.
constexpr int kX11Offset = 8;

constexpr int kFirstWidth = 1280;
constexpr int kFirstHeight = 800;
constexpr double kMillimetersPerInch = 25.4;
constexpr int kSlowestRefresh = 30;

class GtkViewerWindow : public ViewerWindow
{
 public:
  static std::unique_ptr<ViewerWindow> Make(const std::string& title,
                                            Input input)
  {
    gst_init(nullptr, nullptr);
    GError* error = nullptr;
    // Shown as soon as decoded (sync=false); each buffer's time is its place
    // in the stream, which the sink's probe turns back into its frame ID.
    GstElement* pipeline = gst_parse_launch(
        "appsrc name=src is-live=true format=time do-timestamp=false "
        "caps=video/x-h264,stream-format=byte-stream,alignment=au ! h264parse "
        "! decodebin ! videoconvert ! gtksink name=sink sync=false",
        &error);
    if (!pipeline)
    {
      Log("viewer: {}", error ? error->message : "pipeline failed");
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
    return std::unique_ptr<ViewerWindow>(
        new GtkViewerWindow(title, std::move(input), pipeline));
  }

  ~GtkViewerWindow() override
  {
    *alive_ = false;
    gst_element_set_state(pipeline_, GST_STATE_NULL);  // the sink lets go
    gst_object_unref(src_);
    gst_object_unref(pipeline_);
    gtk_widget_destroy(window_);
    g_object_unref(video_);
  }

  GtkViewerWindow(const GtkViewerWindow&) = delete;
  GtkViewerWindow& operator=(const GtkViewerWindow&) = delete;

  void Show(bool full_screen) override
  {
    gtk_widget_show_all(window_);
    SetFullScreen(full_screen);
    gtk_window_present(GTK_WINDOW(window_));
  }

  void SetFullScreen(bool on) override
  {
    if (on)
    {
      gtk_window_fullscreen(GTK_WINDOW(window_));
    }
    else
    {
      gtk_window_unfullscreen(GTK_WINDOW(window_));
    }
    full_ = on;  // the window-state event confirms it
  }

  bool FullScreen() const override { return full_; }

  void SetTitle(const std::string& title) override
  {
    gtk_window_set_title(GTK_WINDOW(window_), title.c_str());
  }

  ScreenInfo Screen() const override
  {
    ScreenInfo info;
    GdkMonitor* m = Monitor();
    if (!m)
    {
      return info;
    }
    GdkRectangle g{};
    gdk_monitor_get_geometry(m, &g);
    int scale = std::max(1, gdk_monitor_get_scale_factor(m));
    info.width = g.width * scale;
    info.height = g.height * scale;
    int mm = gdk_monitor_get_width_mm(m);
    info.dpi = mm > 0
                   ? static_cast<int>(info.width / (mm / kMillimetersPerInch))
                   : ScreenInfo::kUsualDpi * scale;
    constexpr double kMillihertz = 1000;
    if (int refresh = gdk_monitor_get_refresh_rate(m); refresh > 0)
    {
      info.refresh =
          std::max(kSlowestRefresh,
                   static_cast<int>(std::lround(refresh / kMillihertz)));
    }
    return info;
  }

  void SetVideo(int width, int height, bool) override
  {
    if (width <= 0 || height <= 0)
    {
      return;
    }
    video_w_ = width;
    video_h_ = height;
    auto alive = alive_;
    RunOnMain([this, alive, width, height] {
      if (!*alive || full_)
      {
        return;
      }
      // Shaped like the other computer's display.
      GdkRectangle area = gtk::kUnknownArea;
      if (GdkMonitor* m = Monitor())
      {
        gdk_monitor_get_workarea(m, &area);
      }
      double s = gtk::kScreenShare *
                 std::min(static_cast<double>(area.width) / width,
                          static_cast<double>(area.height) / height);
      gtk_window_resize(GTK_WINDOW(window_), static_cast<int>(width * s),
                        static_cast<int>(height * s));
    });
  }

  void Config(ByteView annex_b) override { units_.Config(annex_b); }

  void ShowFrame(ByteView annex_b, uint32_t frame_id) override
  {
    GstBuffer* b = units_.Next(annex_b);
    if (!b)
    {
      return;
    }
    uint64_t place = 0;
    {
      std::scoped_lock l(m_);
      place = ++sent_;
      pending_.Push({place, frame_id});
    }
    GST_BUFFER_PTS(b) = place * GST_MSECOND;
    gst_app_src_push_buffer(GST_APP_SRC(src_), b);
  }

  void Clear() override {}  // the sink keeps its last picture until the next

 private:
  GtkViewerWindow(const std::string& title, Input input, GstElement* pipeline)
      : input_(std::move(input)),
        pipeline_(pipeline),
        src_(gst_bin_get_by_name(GST_BIN(pipeline), "src"))
  {
    GstElement* sink = gst_bin_get_by_name(GST_BIN(pipeline_), "sink");
    g_object_get(sink, "widget", &video_, nullptr);  // a reference of our own
    GstPad* pad = gst_element_get_static_pad(sink, "sink");
    gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, OnShown, this, nullptr);
    gst_object_unref(pad);
    gst_object_unref(sink);

    window_ = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window_), title.c_str());
    gtk_window_set_default_size(GTK_WINDOW(window_), kFirstWidth, kFirstHeight);
    gtk_container_add(GTK_CONTAINER(window_), video_);
    gtk_widget_set_can_focus(video_, TRUE);
    gtk_widget_add_events(video_, GDK_POINTER_MOTION_MASK |
                                      GDK_BUTTON_PRESS_MASK |
                                      GDK_BUTTON_RELEASE_MASK |
                                      GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
    // The other computer's own cursor is in the picture: none of ours.
    g_signal_connect(video_, "realize", G_CALLBACK(+[](GtkWidget* w, gpointer) {
                       GdkWindow* gdk = gtk_widget_get_window(w);
                       GdkCursor* none = gdk_cursor_new_from_name(
                           gtk_widget_get_display(w), "none");
                       if (gdk && none)
                       {
                         gdk_window_set_cursor(gdk, none);
                       }
                       if (none)
                       {
                         g_object_unref(none);
                       }
                     }),
                     nullptr);
    g_signal_connect(video_, "motion-notify-event", G_CALLBACK(OnMotion), this);
    g_signal_connect(video_, "button-press-event", G_CALLBACK(OnButton), this);
    g_signal_connect(video_, "button-release-event", G_CALLBACK(OnButton),
                     this);
    g_signal_connect(video_, "scroll-event", G_CALLBACK(OnScroll), this);
    g_signal_connect(window_, "key-press-event", G_CALLBACK(OnKey), this);
    g_signal_connect(window_, "key-release-event", G_CALLBACK(OnKey), this);
    g_signal_connect(window_, "focus-out-event", G_CALLBACK(OnFocusOut), this);
    g_signal_connect(window_, "configure-event", G_CALLBACK(OnConfigure), this);
    g_signal_connect(window_, "window-state-event", G_CALLBACK(OnState), this);
    g_signal_connect(
        window_, "delete-event",
        G_CALLBACK(+[](GtkWidget* w, GdkEvent*, gpointer self) -> gboolean {
          auto* v = static_cast<GtkViewerWindow*>(self);
          v->ReleaseAll();
          gtk_widget_hide(w);
          if (v->input_.closed)
          {
            v->input_.closed();
          }
          return TRUE;  // destroyed with this object
        }),
        this);
    gst_element_set_state(pipeline_, GST_STATE_PLAYING);
  }

  GdkMonitor* Monitor() const
  {
    GdkDisplay* display = gtk_widget_get_display(window_);
    GdkWindow* gdk = gtk_widget_get_window(window_);
    GdkMonitor* m =
        gdk ? gdk_display_get_monitor_at_window(display, gdk) : nullptr;
    if (!m)
    {
      m = gdk_display_get_primary_monitor(display);
    }
    if (!m)
    {
      m = gdk_display_get_monitor(display, 0);
    }
    return m;
  }

  /// The sink's thread: a picture reached the screen; ACK it, and any before
  /// it the decoder dropped.
  static GstPadProbeReturn OnShown(GstPad*, GstPadProbeInfo* info,
                                   gpointer self)
  {
    auto* w = static_cast<GtkViewerWindow*>(self);
    GstBuffer* b = GST_PAD_PROBE_INFO_BUFFER(info);
    if (!b || !GST_BUFFER_PTS_IS_VALID(b))
    {
      return GST_PAD_PROBE_OK;
    }
    uint64_t place = GST_BUFFER_PTS(b) / GST_MSECOND;
    std::optional<uint32_t> id;
    {
      std::scoped_lock l(w->m_);
      while (!w->pending_.empty() && w->pending_.Front().place <= place)
      {
        id = w->pending_.Front().frame_id;
        w->pending_.Pop();
      }
    }
    if (id && w->input_.shown)
    {
      w->input_.shown(*id);
    }
    return GST_PAD_PROBE_OK;
  }

  /// A position in the widget as fractions of the letterboxed picture.
  std::pair<float, float> Position(double x, double y) const
  {
    double w = gtk_widget_get_allocated_width(video_);
    double h = gtk_widget_get_allocated_height(video_);
    double vw = video_w_;
    double vh = video_h_;
    double scale = std::min(w / vw, h / vh);
    double pw = vw * scale;
    double ph = vh * scale;
    if (pw <= 0 || ph <= 0)
    {
      return {0, 0};
    }
    return {
        std::clamp(static_cast<float>((x - (w - pw) / 2) / pw), 0.0F, 1.0F),
        std::clamp(static_cast<float>((y - (h - ph) / 2) / ph), 0.0F, 1.0F)};
  }

  void Mouse(MouseEvent::Action action, MouseEvent::Button button, double x,
             double y) const
  {
    if (!input_.mouse)
    {
      return;
    }
    auto [fx, fy] = Position(x, y);
    input_.mouse(action, button, fx, fy);
  }

  void Key(bool pressed, uint16_t usage)
  {
    if (pressed)
    {
      held_.Add(usage);
    }
    else if (!held_.Remove(usage))
    {
      return;
    }
    if (input_.key)
    {
      input_.key(pressed, usage);
    }
  }

  void ReleaseAll()
  {
    held_.ForEach([this](uint16_t usage) { Key(false, usage); });
  }

  // cppcheck-suppress constParameterCallback ; GTK's signal signature
  static gboolean OnMotion(GtkWidget*, GdkEventMotion* e, gpointer self)
  {
    static_cast<GtkViewerWindow*>(self)->Mouse(
        MouseEvent::Action::kMove, MouseEvent::Button::kLeft, e->x, e->y);
    return TRUE;
  }

  // GTK's signal signature.
  // cppcheck-suppress-begin constParameterCallback
  static gboolean OnButton(GtkWidget* widget, GdkEventButton* e, gpointer self)
  {
    // cppcheck-suppress-end constParameterCallback
    const auto* w = static_cast<const GtkViewerWindow*>(self);
    gtk_widget_grab_focus(widget);
    auto button = MouseEvent::Button::kLeft;
    switch (e->button)
    {
      case GDK_BUTTON_PRIMARY:
        break;
      case GDK_BUTTON_MIDDLE:
        button = MouseEvent::Button::kMiddle;
        break;
      case GDK_BUTTON_SECONDARY:
        button = MouseEvent::Button::kRight;
        break;
      case gtk::kButtonBack:
        button = MouseEvent::Button::kBack;
        break;
      case gtk::kButtonForward:
        button = MouseEvent::Button::kForward;
        break;
      default:
        return TRUE;
    }
    if (e->type == GDK_BUTTON_PRESS)
    {
      w->Mouse(MouseEvent::Action::kDown, button, e->x, e->y);
    }
    if (e->type == GDK_BUTTON_RELEASE)
    {
      w->Mouse(MouseEvent::Action::kUp, button, e->x, e->y);
    }
    return TRUE;
  }

  /// Up and right are positive on the wire; GDK's smooth deltas grow down and
  /// right (a touchpad's in about a notch per unit).
  static gboolean OnScroll(GtkWidget*, GdkEventScroll* e, gpointer self)
  {
    auto* w = static_cast<GtkViewerWindow*>(self);
    if (!w->input_.wheel)
    {
      return TRUE;
    }
    double dx = 0;
    double dy = 0;
    switch (e->direction)
    {
      case GDK_SCROLL_UP:
        dy = 1;
        break;
      case GDK_SCROLL_DOWN:
        dy = -1;
        break;
      case GDK_SCROLL_LEFT:
        dx = -1;
        break;
      case GDK_SCROLL_RIGHT:
        dx = 1;
        break;
      case GDK_SCROLL_SMOOTH:
        gdk_event_get_scroll_deltas(reinterpret_cast<GdkEvent*>(e), &dx, &dy);
        dy = -dy;
        break;
    }
    auto [x, y] = w->Position(e->x, e->y);
    w->input_.wheel(x, y, static_cast<float>(dx), static_cast<float>(dy));
    return TRUE;
  }

  /// Every key goes to the other computer (F10, Alt and all), but the
  /// full-screen chord.
  static gboolean OnKey(GtkWidget*, GdkEventKey* e, gpointer self)
  {
    auto* w = static_cast<GtkViewerWindow*>(self);
    bool pressed = e->type == GDK_KEY_PRESS;
    int evdev = static_cast<int>(e->hardware_keycode) - kX11Offset;
    constexpr guint kChord = GDK_CONTROL_MASK | GDK_MOD1_MASK | GDK_SHIFT_MASK;
    if (pressed && evdev == kEvdevF && (e->state & kChord) == kChord)
    {
      if (w->input_.toggle_full_screen)
      {
        w->input_.toggle_full_screen();
      }
      return TRUE;
    }
    if (evdev > 0)
    {
      if (auto key = hid::ByEvdev(static_cast<uint16_t>(evdev)))
      {
        w->Key(pressed, key->usage);
      }
    }
    return TRUE;
  }

  static gboolean OnFocusOut(GtkWidget*, GdkEvent*, gpointer self)
  {
    static_cast<GtkViewerWindow*>(self)->ReleaseAll();
    return FALSE;
  }

  /// Moved or resized: on another monitor now?
  static gboolean OnConfigure(GtkWidget*, GdkEvent*, gpointer self)
  {
    auto* w = static_cast<GtkViewerWindow*>(self);
    GdkMonitor* now = w->Monitor();
    if (now != w->monitor_)
    {
      bool first = w->monitor_ == nullptr;
      w->monitor_ = now;
      if (!first && w->input_.screen_changed)
      {
        w->input_.screen_changed();
      }
    }
    return FALSE;
  }

  static gboolean OnState(GtkWidget*, GdkEventWindowState* e, gpointer self)
  {
    static_cast<GtkViewerWindow*>(self)->full_ =
        (e->new_window_state & GDK_WINDOW_STATE_FULLSCREEN) != 0;
    return FALSE;
  }

  Input input_;
  GstElement* pipeline_;
  GstElement* src_;
  GtkWidget* video_ = nullptr;
  GtkWidget* window_ = nullptr;
  GdkMonitor* monitor_ = nullptr;
  bool full_ = false;
  hid::KeySet held_;  // main thread
  // until SetVideo
  std::atomic<int> video_w_{1};
  std::atomic<int> video_h_{1};
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);

  gtk::AccessUnits units_;

  std::mutex m_;  // the connection's thread and the sink's
  uint64_t sent_ = 0;
  // Pictures not on the screen yet: far fewer are ever on their way.
  struct Pending
  {
    uint64_t place = 0;  // in the stream
    uint32_t frame_id = 0;
  };
  static constexpr size_t kMaxPending = 64;
  Ring<Pending, kMaxPending> pending_;
};

}  // namespace

std::unique_ptr<ViewerWindow> ViewerWindow::Create(const std::string& title,
                                                   Input input)
{
  if (!Supports(Feature::kDeviceWindow))
  {
    return nullptr;
  }
  return GtkViewerWindow::Make(title, std::move(input));
}

/// Only H.264 is asked for: hardware HEVC decoding varies too much here.
bool DecodesHevc()
{
  return false;
}

std::optional<std::string> AskText(const std::string& title,
                                   const std::string& message,
                                   const std::string& initial,
                                   const std::string& ok,
                                   const std::string& cancel)
{
  GtkWidget* dialog = gtk_dialog_new_with_buttons(
      title.c_str(), nullptr, GTK_DIALOG_MODAL, cancel.c_str(),
      GTK_RESPONSE_CANCEL, ok.c_str(), GTK_RESPONSE_OK, nullptr);
  gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
  GtkWidget* area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
  constexpr guint kBorder = 12;  // pixels
  // pixels, characters
  constexpr int kSpacing = 8;
  constexpr int kWidth = 50;
  gtk_container_set_border_width(GTK_CONTAINER(area), kBorder);
  gtk_box_set_spacing(GTK_BOX(area), kSpacing);
  GtkWidget* label = gtk_label_new(message.c_str());
  gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
  gtk_label_set_max_width_chars(GTK_LABEL(label), kWidth);
  gtk_label_set_xalign(GTK_LABEL(label), 0);
  GtkWidget* entry = gtk_entry_new();
  gtk_entry_set_text(GTK_ENTRY(entry), initial.c_str());
  gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
  // The message labels the text box for screen readers (no visible mnemonic).
  gtk_label_set_mnemonic_widget(GTK_LABEL(label), entry);
  gtk_box_pack_start(GTK_BOX(area), label, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(area), entry, FALSE, FALSE, 0);
  gtk_widget_show_all(dialog);
  std::optional<std::string> out;
  if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_OK)
  {
    out = gtk_entry_get_text(GTK_ENTRY(entry));
  }
  gtk_widget_destroy(dialog);
  return out;
}

}  // namespace spanly::platform
