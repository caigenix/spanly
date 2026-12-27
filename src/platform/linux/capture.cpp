// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Capture on Linux: GStreamer reads the portal's PipeWire stream (Wayland), or
// the X server's monitor with ximagesrc (X11), at its own size. With VA-API
// (Intel, AMD) it becomes NV12 on the GPU and stays in GPU memory (see va.hpp).
// Otherwise the desktop's own RGB passes through untouched, since NVENC
// converts it on the GPU (software encoders convert in their own pipeline, see
// encoder.cpp), and scaling, needed only in mirror mode, uses every core.
// (GStreamer's OpenGL path was tried for NVIDIA: with its EGL import it
// produced black frames.) Frames are GstSamples (the encoder takes the buffer
// without copying). The computer's sound comes from the default output's
// monitor (see audio.cpp).
#include <gst/app/gstappsink.h>
#include <gst/gst.h>

#include <format>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

#include "core/env.hpp"
#include "core/log.hpp"
#include "platform/linux/linux_desktop.hpp"
#include "platform/linux/screen.hpp"
#include "platform/linux/va.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

class GstCapture : public Capture
{
 public:
  GstCapture(std::shared_ptr<const screen::Screens> screens,
             std::shared_ptr<va::SharedDisplay> va)
      : screens_(std::move(screens)), va_(std::move(va))
  {
    gst_init(nullptr, nullptr);
  }
  GstCapture(const GstCapture&) = delete;
  GstCapture& operator=(const GstCapture&) = delete;
  ~GstCapture() override { Teardown(); }

  void Start(DisplayId id, int width, int height, int fps, bool audio,
             std::function<void(const std::string&)> done) override
  {
    Teardown();
    std::string error = Launch(id, width, height, fps);
    if (error.empty() && audio)
    {
      StartAudio();
    }
    done(error);
  }

  void Resize(int width, int height) override { SetSize(width, height); }

  /// The portal draws the cursor into its stream; ximagesrc draws it when
  /// asked.
  void SetShowsCursor(bool show) override
  {
    if (!cursor_source_ || show == shows_cursor_)
    {
      return;
    }
    g_object_set(cursor_source_, "show-pointer", show ? TRUE : FALSE, nullptr);
    shows_cursor_ = show;
  }

  void Stop(std::function<void()> done) override
  {
    Teardown();
    done();
  }

  void ResendLast() override
  {
    std::optional<Frame> f;
    {
      std::scoped_lock l(m_);
      f = last_;
    }
    if (f && on_frame)
    {
      f->captured = Clock::now();
      on_frame(*f);
    }
  }

 private:
  /// The video pipeline; "" when it started.
  std::string Launch(DisplayId id, int width, int height, int fps)
  {
    auto* s = screens_->Find(id);
    if (!s)
    {
      return "no screen to capture for this display";
    }
    gpu_ = va::Available();
    resizes_ = s->VirtualMonitor();
    context_saved_ = false;
    // SPANLY_TEST_PATTERN streams a scrolling test card instead of the screen:
    // every frame changes, as when scrolling a page, for measuring latency and
    // bandwidth.
    bool pattern = Env("SPANLY_TEST_PATTERN").has_value();
    std::string source =
        pattern ? std::format(
                      "videotestsrc name=src is-live=true pattern=smpte "
                      "horizontal-speed=8 ! "
                      "video/x-raw,framerate={}/1",
                      fps)
                : s->Source(fps);
    // The first caps ask the compositor for a virtual monitor of the device's
    // size.
    std::string desc = std::format(
        "{} ! capsfilter name=want ! {} ! capsfilter name=raw ! videorate "
        "max-rate={} drop-only=true ! "
        "appsink name=sink sync=false max-buffers=2 drop=true",
        source,
        gpu_ ? "vapostproc name=post"
             : "videoconvert n-threads=0 ! videoscale n-threads=0",
        fps);
    GError* error = nullptr;
    pipeline_ = gst_parse_launch(desc.c_str(), &error);
    std::string problem = error ? error->message : "GStreamer pipeline";
    if (error)
    {
      g_error_free(error);
    }
    if (!pipeline_)
    {
      return std::format("{} (install {})", problem, s->SourcePackage());
    }
    GstElement* src = gst_bin_get_by_name(GST_BIN(pipeline_), "src");
    if (!pattern)
    {
      s->SetUpSource(src);
    }
    if (g_object_class_find_property(G_OBJECT_GET_CLASS(src), "show-pointer"))
    {
      cursor_source_ = src;  // keeps the reference
      shows_cursor_ = true;  // ximagesrc's default
    }
    else
    {
      gst_object_unref(src);
    }
    SetSize(width, height);
    GstElement* sink = gst_bin_get_by_name(GST_BIN(pipeline_), "sink");
    GstAppSinkCallbacks callbacks{};
    callbacks.new_sample = [](GstAppSink* sink, gpointer self) {
      static_cast<GstCapture*>(self)->Sample(gst_app_sink_pull_sample(sink));
      return GST_FLOW_OK;
    };
    gst_app_sink_set_callbacks(GST_APP_SINK(sink), &callbacks, this, nullptr);
    gst_object_unref(sink);
    GstBus* bus = gst_element_get_bus(pipeline_);
    bus_watch_ = gst_bus_add_watch(
        bus,
        [](GstBus*, GstMessage* m, gpointer self) -> gboolean {
          if (GST_MESSAGE_TYPE(m) == GST_MESSAGE_ERROR)
          {
            GError* e = nullptr;
            gst_message_parse_error(m, &e, nullptr);
            Log("capture stopped: {}", e ? e->message : "?");
            if (e)
            {
              g_error_free(e);
            }
            auto* c = static_cast<GstCapture*>(self);
            if (c->on_stop)
            {
              c->on_stop(false);
            }
          }
          return TRUE;
        },
        this);
    gst_object_unref(bus);
    if (gst_element_set_state(pipeline_, GST_STATE_PLAYING) ==
        GST_STATE_CHANGE_FAILURE)
    {
      return "could not start the capture pipeline";
    }
    return "";
  }

  void SetSize(int width, int height)
  {
    if (!pipeline_)
    {
      return;
    }
    // A virtual monitor takes the size asked for; the main screen (mirror) has
    // its own, and the scaler after it makes it fit.
    std::string want =
        resizes_ ? std::format("video/x-raw,width={},height={}", width, height)
                 : std::string("video/x-raw");
    std::string raw =
        gpu_
            ? std::format(
                  "video/x-raw(memory:VAMemory),format=NV12,width={},height={}",
                  width, height)
            // RGB stays as it is: converting it on the CPU cost ~4 ms a frame
            // at 1080p.
            : std::format(
                  "video/x-raw,format={{ BGRx, BGRA, RGBx, RGBA, NV12 "
                  "}},width={},height={}",
                  width, height);
    for (auto [name, text] : {std::pair{"want", &want}, std::pair{"raw", &raw}})
    {
      GstElement* filter = gst_bin_get_by_name(GST_BIN(pipeline_), name);
      GstCaps* caps = gst_caps_from_string(text->c_str());
      g_object_set(filter, "caps", caps, nullptr);
      gst_caps_unref(caps);
      gst_object_unref(filter);
    }
  }

  void Sample(GstSample* s)
  {
    if (!s)
    {
      return;
    }
    if (gpu_ && !context_saved_)  // the encoder must use the same VA display
    {
      GstElement* post = gst_bin_get_by_name(GST_BIN(pipeline_), "post");
      if (GstContext* ctx =
              post ? gst_element_get_context(post, "gst.va.display.handle")
                   : nullptr)
      {
        va_->Set(ctx);
        gst_context_unref(ctx);
        context_saved_ = true;
      }
      if (post)
      {
        gst_object_unref(post);
      }
    }
    GstCaps* caps = gst_sample_get_caps(s);
    GstStructure* st = caps ? gst_caps_get_structure(caps, 0) : nullptr;
    int w = 0;
    int h = 0;
    if (st)
    {
      gst_structure_get_int(st, "width", &w);
      gst_structure_get_int(st, "height", &h);
    }
    Frame f{
        std::shared_ptr<void>(
            s, [](void* p) { gst_sample_unref(static_cast<GstSample*>(p)); }),
        w, h, Clock::now()};
    {
      std::scoped_lock l(m_);
      last_ = f;
    }
    if (on_frame)
    {
      on_frame(f);
    }
  }

  /// Everything the computer plays, as 10 ms of 48 kHz 16-bit stereo at a time.
  /// It follows the default output when that changes (PipeWire moves the
  /// stream).
  void StartAudio()
  {
    GError* error = nullptr;
    audio_ = gst_parse_launch(
        "pulsesrc device=@DEFAULT_MONITOR@ client-name=Spanly "
        "buffer-time=40000 latency-time=10000 ! "
        "audioconvert ! audioresample ! "
        "audio/x-raw,format=S16LE,layout=interleaved,rate=48000,channels=2 ! "
        "appsink name=sink sync=false max-buffers=10 drop=true",
        &error);
    if (!audio_)
    {
      Log("sound capture: {} (install gstreamer1.0-pulseaudio)",
          error ? error->message : "?");
      if (error)
      {
        g_error_free(error);
      }
      return;
    }
    if (error)
    {
      g_error_free(error);
    }
    GstElement* sink = gst_bin_get_by_name(GST_BIN(audio_), "sink");
    GstAppSinkCallbacks callbacks{};
    callbacks.new_sample = [](GstAppSink* sink, gpointer self) {
      GstSample* s = gst_app_sink_pull_sample(sink);
      GstBuffer* b = s ? gst_sample_get_buffer(s) : nullptr;
      GstMapInfo map;
      if (b && gst_buffer_map(b, &map, GST_MAP_READ))
      {
        auto* c = static_cast<GstCapture*>(self);
        if (c->on_audio && map.size > 0)
        {
          c->on_audio({map.data, map.size});
        }
        gst_buffer_unmap(b, &map);
      }
      if (s)
      {
        gst_sample_unref(s);
      }
      return GST_FLOW_OK;
    };
    gst_app_sink_set_callbacks(GST_APP_SINK(sink), &callbacks, this, nullptr);
    gst_object_unref(sink);
    if (gst_element_set_state(audio_, GST_STATE_PLAYING) ==
        GST_STATE_CHANGE_FAILURE)
    {
      Log("sound capture failed");
    }
  }

  void Teardown()
  {
    if (audio_)
    {
      gst_element_set_state(audio_, GST_STATE_NULL);
      gst_object_unref(audio_);
      audio_ = nullptr;
    }
    StopVideo();
  }

  void StopVideo()
  {
    // Its callback must not outlive this object.
    if (bus_watch_)
    {
      g_source_remove(bus_watch_);
    }
    bus_watch_ = 0;
    if (cursor_source_)
    {
      gst_object_unref(cursor_source_);
    }
    cursor_source_ = nullptr;
    if (!pipeline_)
    {
      return;
    }
    gst_element_set_state(pipeline_, GST_STATE_NULL);
    gst_object_unref(pipeline_);
    pipeline_ = nullptr;
    std::scoped_lock l(m_);
    last_.reset();
  }

  const std::shared_ptr<const screen::Screens> screens_;
  const std::shared_ptr<va::SharedDisplay> va_;
  GstElement* pipeline_ = nullptr;
  GstElement* audio_ = nullptr;
  // The source, where it draws the cursor itself (ximagesrc); main thread.
  GstElement* cursor_source_ = nullptr;
  bool shows_cursor_ = true;
  guint bus_watch_ = 0;
  bool gpu_ = false;
  bool resizes_ = true;  // the stream is a virtual monitor, sized as asked
  bool context_saved_ = false;  // capture thread
  std::mutex m_;
  std::optional<Frame> last_;
};

}  // namespace

std::unique_ptr<Capture> LinuxDesktop::MakeCapture()
{
  return std::make_unique<GstCapture>(screens_, va_);
}

}  // namespace spanly::platform
