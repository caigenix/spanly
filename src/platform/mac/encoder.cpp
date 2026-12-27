// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Hardware H.264/HEVC encoding on macOS (VideoToolbox), tuned for latency:
// real-time, no B-frames, low-latency rate control. Output is Annex-B for the
// device's MediaCodec.
#include <CoreMedia/CoreMedia.h>
#include <VideoToolbox/VideoToolbox.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <iterator>
#include <memory>
#include <mutex>
#include <utility>

#include "core/big_endian.hpp"
#include "core/buffer.hpp"
#include "core/log.hpp"
#include "platform/mac/mac_desktop.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

constexpr std::array<uint8_t, 4> kStartCode{0, 0, 0, 1};
// VideoToolbox puts each NAL unit's length in front of it instead.
constexpr size_t kLengthSize = sizeof(uint32_t);

/// Scales a frame to the encoder's size on the GPU: needed briefly when the
/// stream changes size (e.g. the device moved to Wi-Fi) while frames of the old
/// size are still arriving.
class Scaler
{
 public:
  Scaler() = default;
  Scaler(const Scaler&) = delete;
  Scaler& operator=(const Scaler&) = delete;
  ~Scaler()
  {
    if (session_)
    {
      VTPixelTransferSessionInvalidate(session_), CFRelease(session_);
    }
    if (pool_)
    {
      CVPixelBufferPoolRelease(pool_);
    }
  }

  CVPixelBufferRef Scale(CVPixelBufferRef in, int w, int h)
  {
    if (!session_)
    {
      VTPixelTransferSessionCreate(nullptr, &session_);
    }
    if (!pool_ || w != w_ || h != h_)
    {
      if (pool_)
      {
        CVPixelBufferPoolRelease(pool_);
      }
      pool_ = nullptr;
      int format = kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange;
      CFNumberRef f = CFNumberCreate(nullptr, kCFNumberIntType, &format);
      CFNumberRef cw = CFNumberCreate(nullptr, kCFNumberIntType, &w);
      CFNumberRef ch = CFNumberCreate(nullptr, kCFNumberIntType, &h);
      CFDictionaryRef io = CFDictionaryCreate(nullptr, nullptr, nullptr, 0,
                                              &kCFTypeDictionaryKeyCallBacks,
                                              &kCFTypeDictionaryValueCallBacks);
      std::array<const void*, 4> keys = {
          kCVPixelBufferPixelFormatTypeKey, kCVPixelBufferWidthKey,
          kCVPixelBufferHeightKey, kCVPixelBufferIOSurfacePropertiesKey};
      std::array<const void*, 4> values = {f, cw, ch, io};
      CFDictionaryRef attrs = CFDictionaryCreate(
          nullptr, keys.data(), values.data(), keys.size(),
          &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
      CVPixelBufferPoolCreate(nullptr, nullptr, attrs, &pool_);
      const std::array<CFTypeRef, 5> owned = {f, cw, ch, io, attrs};
      for (CFTypeRef o : owned)
      {
        CFRelease(o);
      }
      w_ = w;
      h_ = h;
    }
    CVPixelBufferRef out = nullptr;
    if (!session_ || !pool_ ||
        CVPixelBufferPoolCreatePixelBuffer(nullptr, pool_, &out) !=
            kCVReturnSuccess)
    {
      return nullptr;
    }
    if (VTPixelTransferSessionTransferImage(session_, in, out) != noErr)
    {
      CVPixelBufferRelease(out);
      return nullptr;
    }
    return out;
  }

 private:
  VTPixelTransferSessionRef session_ = nullptr;
  CVPixelBufferPoolRef pool_ = nullptr;
  int w_ = 0;
  int h_ = 0;
};

class MacEncoder : public Encoder
{
 public:
  MacEncoder(VTCompressionSessionRef s, Codec codec, int w, int h)
      : session_(s), codec_(codec), w_(w), h_(h)
  {}
  MacEncoder(const MacEncoder&) = delete;
  MacEncoder& operator=(const MacEncoder&) = delete;
  ~MacEncoder() override
  {
    VTCompressionSessionInvalidate(session_);
    CFRelease(session_);
  }

  Codec codec() const override { return codec_; }
  int Width() const override { return w_; }
  int Height() const override { return h_; }
  void RequestKeyframe() override { force_key_ = true; }

  void SetBitrate(int bps) override
  {
    CFNumberRef n = CFNumberCreate(nullptr, kCFNumberIntType, &bps);
    VTSessionSetProperty(session_, kVTCompressionPropertyKey_AverageBitRate, n);
    CFRelease(n);
  }

  void Encode(const Frame& frame) override
  {
    auto* pb = static_cast<CVPixelBufferRef>(frame.image.get());
    CVPixelBufferRef scaled = nullptr;
    if (frame.width != w_ || frame.height != h_)
    {
      std::scoped_lock l(scaler_lock_);
      scaled = scaler_.Scale(pb, w_, h_);
      if (!scaled)
      {
        return;
      }
      pb = scaled;
    }
    CFDictionaryRef props = nullptr;
    if (force_key_.exchange(false))
    {
      std::array<const void*, 1> keys = {kVTEncodeFrameOptionKey_ForceKeyFrame};
      std::array<const void*, 1> values = {kCFBooleanTrue};
      props = CFDictionaryCreate(nullptr, keys.data(), values.data(), 1,
                                 &kCFTypeDictionaryKeyCallBacks,
                                 &kCFTypeDictionaryValueCallBacks);
    }
    Clock::time_point captured = frame.captured;
    VTCompressionSessionEncodeFrameWithOutputHandler(
        session_, pb, CMClockGetTime(CMClockGetHostTimeClock()), kCMTimeInvalid,
        props, nullptr,
        ^(OSStatus status, VTEncodeInfoFlags, CMSampleBufferRef sb) {
          if (status == noErr && sb)
          {
            Emit(sb, captured);
          }
        });
    if (props)
    {
      CFRelease(props);
    }
    if (scaled)
    {
      CVPixelBufferRelease(scaled);
    }
  }

 private:
  /// VideoToolbox's thread: one picture after another.
  void Emit(CMSampleBufferRef sb, Clock::time_point captured)
  {
    bool key = true;
    if (CFArrayRef atts = CMSampleBufferGetSampleAttachmentsArray(sb, false);
        atts && CFArrayGetCount(atts) > 0)
    {
      const auto* a =
          static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(atts, 0));
      const auto* not_sync = static_cast<CFBooleanRef>(
          CFDictionaryGetValue(a, kCMSampleAttachmentKey_NotSync));
      key = !(not_sync && CFBooleanGetValue(not_sync));
    }
    config_.Clear();
    if (CMFormatDescriptionRef fmt = CMSampleBufferGetFormatDescription(sb);
        key && fmt)
    {
      // H.264: SPS, PPS. HEVC: VPS, SPS, PPS.
      auto get = codec_ == Codec::kHevc
                     ? CMVideoFormatDescriptionGetHEVCParameterSetAtIndex
                     : CMVideoFormatDescriptionGetH264ParameterSetAtIndex;
      size_t count = 0;
      get(fmt, 0, nullptr, nullptr, &count, nullptr);
      for (size_t i = 0; i < count; ++i)
      {
        const uint8_t* p = nullptr;
        size_t n = 0;
        if (get(fmt, i, &p, &n, nullptr, nullptr) != noErr || !p)
        {
          continue;
        }
        config_.Append(kStartCode);
        config_.Append({p, n});
      }
    }
    CMBlockBufferRef bb = CMSampleBufferGetDataBuffer(sb);
    if (!bb)
    {
      return;
    }
    // Lengths (4 bytes, big-endian) to start codes, in place: as long.
    static_assert(kStartCode.size() == kLengthSize);
    size_t total = CMBlockBufferGetDataLength(bb);
    picture_.Clear();
    uint8_t* data = picture_.Extend(total);
    CMBlockBufferCopyDataBytes(bb, 0, total, data);
    size_t end = 0;  // of the whole units
    while (end + kLengthSize <= total)
    {
      size_t next = end + kLengthSize + LoadBig<uint32_t>(data + end);
      if (next > total)
      {
        break;
      }
      std::ranges::copy(kStartCode, data + end);
      end = next;
    }
    if (on_frame)
    {
      on_frame({data, end}, key, config_, captured);
    }
  }

  VTCompressionSessionRef session_;
  Codec codec_;
  int w_;
  int h_;
  std::atomic<bool> force_key_{true};
  std::mutex scaler_lock_;
  Scaler scaler_;
  // Used again for every picture (VideoToolbox's thread).
  Buffer picture_;
  Buffer config_;
};

void SetNumber(VTCompressionSessionRef s, CFStringRef key, int value)
{
  CFNumberRef n = CFNumberCreate(nullptr, kCFNumberIntType, &value);
  if (VTSessionSetProperty(s, key, n) != noErr)
  {
    Log("encoder: could not set a property");
  }
  CFRelease(n);
}

}  // namespace

std::unique_ptr<Encoder> MacDesktop::MakeEncoder(int width, int height, int fps,
                                                 int bitrate, Codec codec,
                                                 DisplayId)
{
  std::array<const void*, 1> keys = {
      kVTVideoEncoderSpecification_EnableLowLatencyRateControl};
  std::array<const void*, 1> values = {kCFBooleanTrue};
  CFDictionaryRef spec = CFDictionaryCreate(nullptr, keys.data(), values.data(),
                                            1, &kCFTypeDictionaryKeyCallBacks,
                                            &kCFTypeDictionaryValueCallBacks);
  VTCompressionSessionRef s = nullptr;
  OSStatus status = VTCompressionSessionCreate(
      nullptr, width, height,
      codec == Codec::kHevc ? kCMVideoCodecType_HEVC : kCMVideoCodecType_H264,
      spec, nullptr, nullptr, nullptr, nullptr, &s);
  CFRelease(spec);
  if (status != noErr || !s)
  {
    Log("VTCompressionSessionCreate ({}) failed: {}",
        codec == Codec::kHevc ? "hevc" : "h264", status);
    return nullptr;
  }
  VTSessionSetProperty(s, kVTCompressionPropertyKey_RealTime, kCFBooleanTrue);
  VTSessionSetProperty(s, kVTCompressionPropertyKey_AllowFrameReordering,
                       kCFBooleanFalse);
  VTSessionSetProperty(s, kVTCompressionPropertyKey_ProfileLevel,
                       codec == Codec::kHevc
                           ? kVTProfileLevel_HEVC_Main_AutoLevel
                           : kVTProfileLevel_H264_ConstrainedHigh_AutoLevel);
  SetNumber(s, kVTCompressionPropertyKey_AverageBitRate, bitrate);
  SetNumber(s, kVTCompressionPropertyKey_ExpectedFrameRate, fps);
  SetNumber(s, kVTCompressionPropertyKey_MaxKeyFrameIntervalDuration,
            Encoder::kKeyframeSeconds);
  VTCompressionSessionPrepareToEncodeFrames(s);
  return std::make_unique<MacEncoder>(s, codec, width, height);
}

}  // namespace spanly::platform
