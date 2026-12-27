// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Screen and sound capture on macOS: ScreenCaptureKit, driven through the
// Objective-C runtime. Frames arrive as CVPixelBuffers (NV12, GPU memory) on a
// serial queue; audio as float PCM, converted to the 16-bit stereo the device
// plays.
#include <CoreMedia/CoreMedia.h>
#include <CoreVideo/CoreVideo.h>
#include <dispatch/dispatch.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/media/audio_codec.hpp"
#include "platform/mac/mac_desktop.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

// One per process: ScreenCaptureKit's constant, an NSString key (Apple's name).
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" id SCStreamFrameInfoStatus;

namespace spanly::platform
{

using mac::BlockObject;
using mac::ClassBuilder;
using mac::Cls;
using mac::Instance;
using mac::Make;
using mac::Obj;
using mac::Owner;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::ToString;

namespace
{

// SCStreamOutputType
constexpr int64_t kScreenOutput = 0;
constexpr int64_t kAudioOutput = 1;
constexpr int64_t kQueueDepth = 5;  // pictures ScreenCaptureKit may hold
constexpr int kFrameComplete = 0;   // SCFrameStatusComplete

/// ScreenCaptureKit audio (32-bit float, usually one buffer per channel) as 48
/// kHz 16-bit interleaved stereo in `out`, whose memory is used again; false
/// if it can't be read. Raw PCM is ~1.5 Mbit/s and adds no encoding delay.
bool InterleavedInt16(CMSampleBufferRef sb, std::vector<int16_t>& out)
{
  constexpr UInt32 kFloatBits = 32;
  constexpr float kLoudest = std::numeric_limits<int16_t>::max();
  constexpr size_t kMaxBuffers = 8;  // channels, each in a buffer of its own
  CMFormatDescriptionRef fmt = CMSampleBufferGetFormatDescription(sb);
  const AudioStreamBasicDescription* asbd =
      fmt ? CMAudioFormatDescriptionGetStreamBasicDescription(fmt) : nullptr;
  if (!asbd || (asbd->mFormatFlags & kAudioFormatFlagIsFloat) == 0 ||
      asbd->mBitsPerChannel != kFloatBits)
  {
    return false;
  }
  size_t size = 0;
  CMSampleBufferGetAudioBufferListWithRetainedBlockBuffer(
      sb, &size, nullptr, 0, nullptr, nullptr, 0, nullptr);
  alignas(AudioBufferList)
      std::array<std::byte,
                 sizeof(AudioBufferList) + (kMaxBuffers * sizeof(AudioBuffer))>
          raw{};
  if (size > raw.size())
  {
    return false;
  }
  auto* list = reinterpret_cast<AudioBufferList*>(raw.data());
  CMBlockBufferRef block = nullptr;
  if (CMSampleBufferGetAudioBufferListWithRetainedBlockBuffer(
          sb, nullptr, list, size, nullptr, nullptr,
          kCMSampleBufferFlag_AudioBufferList_Assure16ByteAlignment,
          &block) != noErr)
  {
    return false;
  }
  auto frames = static_cast<size_t>(CMSampleBufferGetNumSamples(sb));
  auto channels = static_cast<size_t>(asbd->mChannelsPerFrame);
  bool planar = (asbd->mFormatFlags & kAudioFormatFlagIsNonInterleaved) != 0;
  constexpr size_t kStereo = 2;
  out.assign(frames * kStereo, 0);
  if (frames > 0 && channels > 0 && list->mNumberBuffers > 0)
  {
    for (size_t c = 0; c < kStereo; ++c)
    {
      size_t src = std::min(c, channels - 1);  // mono -> both speakers
      const auto* samples =
          static_cast<const float*>(list->mBuffers[planar ? src : 0].mData);
      if (!samples)
      {
        continue;
      }
      for (size_t f = 0; f < frames; ++f)
      {
        float v = planar ? samples[f] : samples[f * channels + src];
        out[f * kStereo + c] =
            static_cast<int16_t>(std::clamp(v, -1.0F, 1.0F) * kLoudest);
      }
    }
  }
  if (block)
  {
    CFRelease(block);
  }
  return true;
}

class MacCapture;

/// What the delegate points to: outlives the capture (a stream winding down may
/// still call back), and forgets it when it is destroyed. A few bytes per
/// capture, never freed.
struct Anchor
{
  std::mutex m;
  MacCapture* capture = nullptr;
};

class MacCapture : public Capture
{
 public:
  MacCapture()
  {
    auto* attr = dispatch_queue_attr_make_with_qos_class(
        DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INTERACTIVE, 0);
    video_ = dispatch_queue_create("spanly.capture", attr);
    audio_ = dispatch_queue_create("spanly.capture-audio", attr);
    anchor_ = new Anchor{};
    anchor_->capture = this;
    delegate_ = Ref(Instance(DelegateClass(), anchor_));
  }

  MacCapture(const MacCapture&) = delete;
  MacCapture& operator=(const MacCapture&) = delete;
  ~MacCapture() override
  {
    std::scoped_lock l(anchor_->m);
    anchor_->capture = nullptr;
  }

  void Start(DisplayId display, int width, int height, int fps, bool audio,
             std::function<void(const std::string&)> done) override
  {
    Pool pool;
    void (^handler)(Obj, Obj) = ^(Obj content, Obj error) {
      if (!content)
      {
        done(error ? ToString(Send(error, "localizedDescription"))
                   : "no shareable content");
        return;
      }
      Begin(content, display, width, height, fps, audio, done);
    };  // NOLINT(readability/braces): ends a block literal
    Send<void>(Cls("SCShareableContent"),
               "getShareableContentExcludingDesktopWindows:onScreenWindowsOnly:"
               "completionHandler:",
               NO, YES, BlockObject(handler));
  }

  void Resize(int width, int height) override
  {
    std::scoped_lock l(m_);
    if (!stream_)
    {
      return;
    }
    Send<void>(config_.get(), "setWidth:", static_cast<size_t>(width));
    Send<void>(config_.get(), "setHeight:", static_cast<size_t>(height));
    Send<void>(stream_.get(),
               "updateConfiguration:completionHandler:", config_.get(),
               nullptr);
  }

  void SetShowsCursor(bool show) override
  {
    std::scoped_lock l(m_);
    if (!stream_ || show == showing_cursor_)
    {
      return;
    }
    showing_cursor_ = show;
    Send<void>(config_.get(), "setShowsCursor:", static_cast<BOOL>(show));
    Send<void>(stream_.get(),
               "updateConfiguration:completionHandler:", config_.get(),
               nullptr);
  }

  void Stop(std::function<void()> done) override
  {
    Ref stream;
    {
      std::scoped_lock l(m_);
      stream = std::move(stream_);
      stream_ = Ref();
      last_.reset();
    }
    if (!stream)
    {
      return done();
    }
    void (^handler)(Obj) = ^(Obj) {
      done();
    };  // NOLINT(readability/braces): ends a block literal
    Send<void>(stream.get(),
               "stopCaptureWithCompletionHandler:", BlockObject(handler));
  }

  void ResendLast() override
  {
    dispatch_async(video_, ^{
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
    });
  }

 private:
  void Begin(Obj content, DisplayId display_id, int width, int height, int fps,
             bool audio,
             // The blocks below keep a copy.
             // NOLINTNEXTLINE(performance-unnecessary-value-param)
             std::function<void(const std::string&)> done)
  {
    Pool pool;
    Obj displays = Send(content, "displays");
    Obj display = nullptr;
    for (uint64_t i = 0, n = Send<uint64_t>(displays, "count");
         i < n && !display; ++i)
    {
      Obj d = Send(displays, "objectAtIndex:", i);
      if (Send<uint32_t>(d, "displayID") == display_id)
      {
        display = d;
      }
    }
    if (!display)
    {
      return done("display not shareable");
    }
    Ref filter(Send(Send(Cls("SCContentFilter"), "alloc"),
                    "initWithDisplay:excludingWindows:", display,
                    Send(Cls("NSArray"), "array")));
    Ref config(Make("SCStreamConfiguration"));
    Send<void>(config.get(), "setWidth:", static_cast<size_t>(width));
    Send<void>(config.get(), "setHeight:", static_cast<size_t>(height));
    Send<void>(config.get(), "setMinimumFrameInterval:", CMTimeMake(1, fps));
    Send<void>(
        config.get(), "setPixelFormat:",
        static_cast<OSType>(kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange));
    Send<void>(config.get(), "setQueueDepth:", kQueueDepth);
    // SetShowsCursor() turns it on when useful.
    Send<void>(config.get(), "setShowsCursor:", NO);
    if (audio)
    {
      Send<void>(config.get(), "setCapturesAudio:", YES);
      Send<void>(config.get(), "setSampleRate:", int64_t{kAudioRate});
      Send<void>(config.get(), "setChannelCount:", int64_t{kAudioChannels});
      Send<void>(config.get(), "setExcludesCurrentProcessAudio:", YES);
    }
    Ref stream(Send(Send(Cls("SCStream"), "alloc"),
                    "initWithFilter:configuration:delegate:", filter.get(),
                    config.get(), delegate_.get()));
    Obj error = nullptr;
    Send<BOOL>(stream.get(), "addStreamOutput:type:sampleHandlerQueue:error:",
               delegate_.get(), kScreenOutput, reinterpret_cast<Obj>(video_),
               &error);
    if (audio)
    {
      Send<BOOL>(stream.get(), "addStreamOutput:type:sampleHandlerQueue:error:",
                 delegate_.get(), kAudioOutput, reinterpret_cast<Obj>(audio_),
                 &error);
    }
    {
      std::scoped_lock l(m_);
      stream_ = stream;
      config_ = config;
      showing_cursor_ = false;
    }
    void (^started)(Obj) = ^(Obj e) {
      done(e ? ToString(Send(e, "localizedDescription")) : "");
    };  // NOLINT(readability/braces): ends a block literal
    Send<void>(stream.get(),
               "startCaptureWithCompletionHandler:", BlockObject(started));
  }

  void Output(CMSampleBufferRef sb, int64_t type)
  {
    if (!CMSampleBufferIsValid(sb))
    {
      return;
    }
    if (type == kAudioOutput)
    {
      if (InterleavedInt16(sb, pcm_) && on_audio)
      {
        on_audio({reinterpret_cast<const uint8_t*>(pcm_.data()),
                  pcm_.size() * sizeof(int16_t)});
      }
      return;
    }
    CFArrayRef atts = CMSampleBufferGetSampleAttachmentsArray(sb, false);
    if (!atts || CFArrayGetCount(atts) == 0)
    {
      return;
    }
    const auto* info =
        static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(atts, 0));
    const auto* status = static_cast<CFNumberRef>(
        CFDictionaryGetValue(info, SCStreamFrameInfoStatus));
    int value = -1;
    if (!status || !CFNumberGetValue(status, kCFNumberIntType, &value) ||
        value != kFrameComplete)
    {
      return;
    }
    CVPixelBufferRef pb = CMSampleBufferGetImageBuffer(sb);
    if (!pb)
    {
      return;
    }
    CFRetain(pb);
    Frame f{std::shared_ptr<void>(pb, [](void* p) { CFRelease(p); }),
            static_cast<int>(CVPixelBufferGetWidth(pb)),
            static_cast<int>(CVPixelBufferGetHeight(pb)), Clock::now()};
    {
      std::scoped_lock l(m_);
      last_ = f;
    }
    if (on_frame)
    {
      on_frame(f);
    }
  }

  static Class DelegateClass()
  {
    return ClassBuilder("SpanlyCaptureDelegate")
        .AddProtocol("SCStreamOutput")
        .AddProtocol("SCStreamDelegate")
        .AddMethod(
            "stream:didOutputSampleBuffer:ofType:",
            +[](Obj self, SEL, Obj, CMSampleBufferRef sb, int64_t type) {
              auto* a = Owner<Anchor>(self);
              // The capture can't go away meanwhile.
              std::scoped_lock l(a->m);
              if (a->capture)
              {
                a->capture->Output(sb, type);
              }
            },
            "v@:@^vq")
        .AddMethod(
            "stream:didStopWithError:",
            +[](Obj self, SEL, Obj, Obj error) {
              // SCStreamErrorUserStopped.
              constexpr int64_t kUserStopped = -3817;
              int64_t code = error ? Send<int64_t>(error, "code") : 0;
              bool by_user = code == kUserStopped;
              Log("capture stopped: {} ({} {})",
                  error ? ToString(Send(error, "localizedDescription")) : "",
                  error ? ToString(Send(error, "domain")) : "", code);
              auto* a = Owner<Anchor>(self);
              std::scoped_lock l(a->m);
              if (a->capture && a->capture->on_stop)
              {
                a->capture->on_stop(by_user);
              }
            },
            "v@:@@")
        .Build();
  }

  dispatch_queue_t video_;
  dispatch_queue_t audio_;
  Anchor* anchor_;
  Ref delegate_;
  std::mutex m_;
  Ref stream_;
  Ref config_;
  bool showing_cursor_ = false;
  std::optional<Frame> last_;
  std::vector<int16_t> pcm_;  // audio queue only
};

}  // namespace

std::unique_ptr<Capture> MacDesktop::MakeCapture()
{
  return std::make_unique<MacCapture>();
}

}  // namespace spanly::platform
