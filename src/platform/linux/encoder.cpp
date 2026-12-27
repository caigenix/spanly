// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// H.264 and HEVC encoding on Linux with GStreamer, preferring hardware encoders
// (VA-API, NVENC) and falling back to software for H.264 (x264, OpenH264). HEVC
// is hardware only: it is what the device asks for when it can decode it, and
// the session falls back to H.264 when it isn't available here. Low latency: no
// B-frames, constant bitrate, keyframes on request.
#include <gst/app/gstappsink.h>
#include <gst/app/gstappsrc.h>
#include <gst/gst.h>
#include <gst/video/video.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <format>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "core/log.hpp"
#include "core/protocol/nal.hpp"
#include "core/ring.hpp"
#include "platform/linux/linux_desktop.hpp"
#include "platform/linux/va.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

// Element, and whether its bitrate is in kbit/s.
using EncoderChoice = std::pair<const char*, bool>;

constexpr int kKilo = 1000;  // bits: some encoders count in kbit/s

/// In order of preference.
constexpr auto kH264 = std::to_array<EncoderChoice>({
    {"vah264lpenc", true},   // VA-API low-power (Intel, AMD)
    {"vah264enc", true},     // VA-API
    {"vaapih264enc", true},  // older VA-API plugin
    {"nvh264enc", true},     // NVIDIA NVENC
    {"x264enc", true},       // software
    {"openh264enc", false},  // software, bit/s
});
/// Software HEVC is too slow for a live screen.
constexpr auto kHevc = std::to_array<EncoderChoice>({{"vah265lpenc", true},
                                                     {"vah265enc", true},
                                                     {"vaapih265enc", true},
                                                     {"nvh265enc", true}});

/// Whether this element can really be made here. The plugin registry can list
/// one whose plugin no longer loads (a GPU driver update, or NVENC in a process
/// its CUDA driver won't run in).
bool Usable(const char* element)
{
  GstElement* e = gst_element_factory_make(element, nullptr);
  if (e)
  {
    gst_object_unref(e);
  }
  return e != nullptr;
}

void SetIfPresent(GstElement* e, const char* property, const std::string& value)
{
  if (g_object_class_find_property(G_OBJECT_GET_CLASS(e), property))
  {
    gst_util_set_object_arg(G_OBJECT(e), property, value.c_str());
  }
}

class GstEncoder : public Encoder
{
 public:
  GstEncoder(GstElement* pipeline, GstElement* src, GstElement* enc, bool kbps,
             Codec codec, int w, int h)
      : pipeline_(pipeline),
        src_(src),
        enc_(enc),
        kbps_(kbps),
        codec_(codec),
        w_(w),
        h_(h)
  {
    GstElement* sink = gst_bin_get_by_name(GST_BIN(pipeline_), "sink");
    GstAppSinkCallbacks callbacks{};
    callbacks.new_sample = [](GstAppSink* sink, gpointer self) {
      static_cast<GstEncoder*>(self)->Output(gst_app_sink_pull_sample(sink));
      return GST_FLOW_OK;
    };
    gst_app_sink_set_callbacks(GST_APP_SINK(sink), &callbacks, this, nullptr);
    gst_object_unref(sink);
    gst_element_set_state(pipeline_, GST_STATE_PLAYING);
  }

  GstEncoder(const GstEncoder&) = delete;
  GstEncoder& operator=(const GstEncoder&) = delete;
  ~GstEncoder() override
  {
    gst_element_set_state(pipeline_, GST_STATE_NULL);
    gst_object_unref(src_);
    gst_object_unref(enc_);
    gst_object_unref(pipeline_);
  }

  Codec codec() const override { return codec_; }
  int Width() const override { return w_; }
  int Height() const override { return h_; }

  void Encode(const Frame& frame) override
  {
    // A resize is settling.
    if (frame.width != w_ || frame.height != h_)
    {
      return;
    }
    auto* sample = static_cast<GstSample*>(frame.image.get());
    // Shares the memory.
    GstBuffer* buffer = gst_buffer_copy(gst_sample_get_buffer(sample));
    GST_BUFFER_PTS(buffer) = GST_BUFFER_DTS(buffer) = GST_CLOCK_TIME_NONE;
    {
      std::scoped_lock l(m_);
      captured_.Push(frame.captured);
    }
    if (force_key_.exchange(false))
    {
      gst_element_send_event(src_,
                             gst_video_event_new_downstream_force_key_unit(
                                 GST_CLOCK_TIME_NONE, GST_CLOCK_TIME_NONE,
                                 GST_CLOCK_TIME_NONE, TRUE, 0));
    }
    gst_app_src_push_buffer(GST_APP_SRC(src_), buffer);
  }

  void RequestKeyframe() override { force_key_ = true; }

  void SetBitrate(int bps) override
  {
    SetIfPresent(enc_, "bitrate", std::to_string(kbps_ ? bps / kKilo : bps));
  }

 private:
  void Output(GstSample* s)
  {
    if (!s)
    {
      return;
    }
    GstBuffer* b = gst_sample_get_buffer(s);
    GstMapInfo map;
    if (b && gst_buffer_map(b, &map, GST_MAP_READ))
    {
      bool key = !GST_BUFFER_FLAG_IS_SET(b, GST_BUFFER_FLAG_DELTA_UNIT);
      split_.Split({map.data, map.size}, codec_ == Codec::kHevc);
      gst_buffer_unmap(b, &map);
      Clock::time_point captured = Clock::now();
      {
        std::scoped_lock l(m_);
        if (!captured_.empty())
        {
          captured = captured_.Front();
          captured_.Pop();
        }
      }
      if (!key)
      {
        split_.config.Clear();
      }
      if (on_frame && !split_.picture.empty())
      {
        on_frame(split_.picture, key, split_.config, captured);
      }
    }
    gst_sample_unref(s);
  }

  GstElement* pipeline_;
  GstElement* src_;
  GstElement* enc_;
  bool kbps_;
  Codec codec_;
  int w_;
  int h_;
  std::atomic<bool> force_key_{true};
  std::mutex m_;
  // When the pictures in the encoder were captured; it holds far fewer.
  static constexpr size_t kMaxInside = 16;
  Ring<Clock::time_point, kMaxInside> captured_;
  SplitAccessUnit split_;  // used again for every picture (its thread)
};

}  // namespace

namespace
{

/// Whether this computer can encode HEVC in hardware for the capture's frames
/// (see capture.cpp).
bool HevcAvailable()
{
  if (va::Available())
  {
    return va::EncoderName(true) != nullptr;
  }
  return std::ranges::any_of(
      kHevc, [](const EncoderChoice& e) { return Usable(e.first); });
}

/// The encoder pipeline for frames with these caps: VA-API for GPU frames (same
/// VA display as the capture, `va_display`), else the best encoder installed.
std::unique_ptr<Encoder> Build(GstCaps* frame_caps, int width, int height,
                               int fps, int bitrate, Codec codec,
                               const va::SharedDisplay& va_display)
{
  bool hevc = codec == Codec::kHevc;
  bool va = gst_caps_features_contains(gst_caps_get_features(frame_caps, 0),
                                       "memory:VAMemory");
  EncoderChoice choice{nullptr, true};
  if (va)
  {
    choice = {va::EncoderName(hevc), true};
  }
  else
  {
    auto list = hevc ? std::span<const EncoderChoice>(kHevc)
                     : std::span<const EncoderChoice>(kH264);
    auto it = std::ranges::find_if(
        list, [](const EncoderChoice& e) { return Usable(e.first); });
    if (it != list.end())
    {
      choice = *it;
    }
  }
  if (!choice.first)
  {
    Log("no {} encoder found: install gstreamer1.0-plugins-bad (VA-API) or "
        "-ugly (x264)",
        hevc ? "HEVC" : "H.264");
    return nullptr;
  }
  GstCaps* caps = gst_caps_copy(frame_caps);
  gst_caps_set_simple(caps, "framerate", GST_TYPE_FRACTION, fps, 1, nullptr);
  gchar* caps_text = gst_caps_to_string(caps);
  gst_caps_unref(caps);
  // Frames in system memory arrive in the desktop's RGB: NVENC takes that as it
  // is (videoconvert passes it through) and encodes 4:2:0. Software encoders
  // need it converted, on every core, and to 4:2:0 explicitly: given RGB, x264
  // would pick 4:4:4, which devices' decoders can't play.
  bool nvenc = std::string_view(choice.first).starts_with("nv");
  const char* convert =
      va      ? ""
      : nvenc ? "videoconvert n-threads=0 ! "
              : "videoconvert n-threads=0 ! video/x-raw,format=I420 ! ";
  std::string desc = std::format(
      "appsrc name=src is-live=true format=time do-timestamp=true caps=\"{}\" "
      "! {}{} name=enc ! "
      "{}parse config-interval=-1 ! "
      "video/x-{},stream-format=byte-stream,alignment=au ! "
      "appsink name=sink sync=false max-buffers=4 drop=false",
      caps_text, convert, choice.first, hevc ? "h265" : "h264",
      hevc ? "h265" : "h264");
  g_free(caps_text);
  GError* error = nullptr;
  GstElement* pipeline = gst_parse_launch(desc.c_str(), &error);
  GstElement* enc =
      pipeline ? gst_bin_get_by_name(GST_BIN(pipeline), "enc") : nullptr;
  // Also when an element is missing: gst_parse_launch then still returns a
  // pipeline.
  if (!enc)
  {
    Log("{} encoder {}: {}", hevc ? "HEVC" : "H.264", choice.first,
        error ? error->message : "pipeline failed");
    if (error)
    {
      g_error_free(error);
    }
    if (pipeline)
    {
      gst_object_unref(pipeline);
    }
    return nullptr;
  }
  if (error)
  {
    g_error_free(error);
  }
  if (GstContext* ctx = va ? va_display.Get() : nullptr)
  {
    // The capture's VA display: no copy between them.
    gst_element_set_context(pipeline, ctx);
    gst_context_unref(ctx);
  }
  // Low latency: no B-frames, constant bitrate, a keyframe only every
  // kKeyframeSeconds (plus on request).
  SetIfPresent(enc, "bitrate",
               std::to_string(choice.second ? bitrate / kKilo : bitrate));
  SetIfPresent(enc, "rate-control", "cbr");
  for (const char* p : {"b-frames", "bframes", "max-bframes"})
  {
    SetIfPresent(enc, p, "0");
  }
  for (const char* p : {"key-int-max", "gop-size"})
  {
    SetIfPresent(enc, p, std::to_string(fps * Encoder::kKeyframeSeconds));
  }
  SetIfPresent(enc, "tune", "zerolatency");
  SetIfPresent(enc, "speed-preset", "ultrafast");
  SetIfPresent(enc, "preset", "low-latency-hp");
  SetIfPresent(enc, "target-usage", "7");
  Log("{} encoder: {}{}", hevc ? "HEVC" : "H.264", choice.first,
      va ? " (frames stay on the GPU)" : "");
  return std::make_unique<GstEncoder>(
      pipeline, gst_bin_get_by_name(GST_BIN(pipeline), "src"), enc,
      choice.second, codec, width, height);
}

/// Built with the first frame, whose caps say whether it is in GPU memory.
class LazyEncoder : public Encoder
{
 public:
  LazyEncoder(int w, int h, int fps, int bitrate, Codec codec,
              std::shared_ptr<const va::SharedDisplay> va)
      : w_(w),
        h_(h),
        fps_(fps),
        bitrate_(bitrate),
        codec_(codec),
        va_(std::move(va))
  {}
  Codec codec() const override { return codec_; }
  int Width() const override { return w_; }
  int Height() const override { return h_; }
  void RequestKeyframe() override
  {
    if (inner_)
    {
      inner_->RequestKeyframe();
    }
  }
  void SetBitrate(int bps) override
  {
    bitrate_ = bps;
    if (inner_)
    {
      inner_->SetBitrate(bps);
    }
  }
  void Encode(const Frame& frame) override
  {
    if (!inner_ && !failed_)
    {
      GstCaps* caps =
          gst_sample_get_caps(static_cast<GstSample*>(frame.image.get()));
      inner_ =
          caps ? Build(caps, w_, h_, fps_, bitrate_, codec_, *va_) : nullptr;
      failed_ = !inner_;
      if (inner_)
      {
        inner_->on_frame = [this](ByteView au, bool key, ByteView config,
                                  Clock::time_point t) {
          if (on_frame)
          {
            on_frame(au, key, config, t);
          }
        };
      }
    }
    if (inner_)
    {
      inner_->Encode(frame);
    }
  }

 private:
  int w_;
  int h_;
  int fps_;
  int bitrate_;
  Codec codec_;
  const std::shared_ptr<const va::SharedDisplay> va_;
  bool failed_ = false;
  std::unique_ptr<Encoder> inner_;  // capture thread
};

}  // namespace

std::unique_ptr<Encoder> LinuxDesktop::MakeEncoder(int width, int height,
                                                   int fps, int bitrate,
                                                   Codec codec, DisplayId)
{
  gst_init(nullptr, nullptr);
  // The session falls back to H.264.
  if (codec == Codec::kHevc && !HevcAvailable())
  {
    return nullptr;
  }
  return std::make_unique<LazyEncoder>(width, height, fps, bitrate, codec, va_);
}

}  // namespace spanly::platform
