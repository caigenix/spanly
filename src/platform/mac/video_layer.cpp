// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/mac/video_layer.hpp"

#include <algorithm>
#include <array>
#include <iterator>
#include <utility>

#include "core/big_endian.hpp"
#include "core/inplace_vector.hpp"
#include "core/protocol/nal.hpp"

namespace spanly::mac
{

namespace
{

// Core Media takes each NAL unit behind its length instead of a start code.
constexpr int kLengthSize = sizeof(uint32_t);
constexpr int64_t kFailed = 2;  // AVQueuedSampleBufferRenderingStatusFailed

// What a decoder is set up with, in the order Core Media wants.
constexpr std::array kH264Sets = {h264::kSps, h264::kPps};
constexpr std::array kHevcSets = {hevc::kVps, hevc::kSps, hevc::kPps};
constexpr size_t kMaxSets = kHevcSets.size();

bool IsPicture(ByteView nal, bool hevc)
{
  unsigned type = NalType(nal, hevc);
  return !IsParameterSet(type, hevc) && !IsDelimiter(type, hevc);
}

/// The picture's NAL units as Core Media takes them, in memory of its own;
/// null if there is none.
CMBlockBufferRef CreatePicture(ByteView annex_b, bool hevc)
{
  size_t size = 0;
  for (ByteView nal : NalUnits(annex_b))
  {
    if (IsPicture(nal, hevc))
    {
      size += kLengthSize + nal.size();
    }
  }
  CMBlockBufferRef block = nullptr;
  char* at = nullptr;
  if (size == 0 || CMBlockBufferCreateWithMemoryBlock(
                       nullptr, nullptr, size, nullptr, nullptr, 0, size,
                       kCMBlockBufferAssureMemoryNowFlag, &block) != noErr)
  {
    return nullptr;
  }
  if (CMBlockBufferGetDataPointer(block, 0, nullptr, nullptr, &at) != noErr)
  {
    CFRelease(block);
    return nullptr;
  }
  auto* out = reinterpret_cast<uint8_t*>(at);
  for (ByteView nal : NalUnits(annex_b))
  {
    if (!IsPicture(nal, hevc))
    {
      continue;
    }
    StoreBig(out, static_cast<uint32_t>(nal.size()));
    out = std::ranges::copy(nal, out + kLengthSize).out;
  }
  return block;
}

}  // namespace

VideoLayer::VideoLayer(std::function<void(uint32_t id)> shown)
    : shown_(std::move(shown)),
      queue_(dispatch_queue_create("spanly.video", DISPATCH_QUEUE_SERIAL)),
      display_(Make("AVSampleBufferDisplayLayer"))
{
  Send<void>(display_.get(),
             "setVideoGravity:", NsString("AVLayerVideoGravityResizeAspect"));
}

VideoLayer::~VideoLayer()
{
  dispatch_sync(queue_, ^{
    ClearFormat();
  });
  dispatch_release(queue_);
}

void VideoLayer::Reset(bool hevc)
{
  hevc_ = hevc;
  dispatch_async(queue_, ^{
    ClearFormat();
  });
}

void VideoLayer::Config(ByteView annex_b)
{
  bool hevc = hevc_;
  // The block needs its own.
  Bytes copy(annex_b.begin(), annex_b.end());
  dispatch_async(queue_, ^{
    UpdateFormat(copy, hevc);
  });
}

void VideoLayer::Show(ByteView annex_b, uint32_t id)
{
  bool hevc = hevc_;
  // A stream may have its parameter sets in front of a keyframe instead.
  for (ByteView nal : NalUnits(annex_b))
  {
    if (!IsParameterSet(NalType(nal, hevc), hevc))
    {
      continue;
    }
    Config(annex_b);
    break;
  }
  CMBlockBufferRef picture = CreatePicture(annex_b, hevc);
  dispatch_async(queue_, ^{
    if (picture)
    {
      Enqueue(picture);
      CFRelease(picture);
    }
    if (shown_)
    {
      shown_(id);
    }
  });
}

void VideoLayer::Clear()
{
  dispatch_async(queue_, ^{
    Send<void>(Send(display_.get(), "sampleBufferRenderer"),
               "flushWithRemovalOfDisplayedImage:completionHandler:", YES,
               nullptr);
  });
}

void VideoLayer::ClearFormat()
{
  if (format_)
  {
    CFRelease(format_);
  }
  format_ = nullptr;
}

void VideoLayer::UpdateFormat(ByteView annex_b, bool hevc)
{
  InplaceVector<const uint8_t*, kMaxSets> sets;
  InplaceVector<size_t, kMaxSets> sizes;
  auto wanted = hevc ? std::span<const unsigned>(kHevcSets)
                     : std::span<const unsigned>(kH264Sets);
  for (unsigned type : wanted)
  {
    for (ByteView nal : NalUnits(annex_b))
    {
      if (NalType(nal, hevc) != type)
      {
        continue;
      }
      sets.push_back(nal.data());
      sizes.push_back(nal.size());
      break;
    }
  }
  if (sets.size() != wanted.size())
  {
    return;
  }
  CMVideoFormatDescriptionRef format = nullptr;
  OSStatus s = hevc ? CMVideoFormatDescriptionCreateFromHEVCParameterSets(
                          nullptr, sets.size(), sets.data(), sizes.data(),
                          kLengthSize, nullptr, &format)
                    : CMVideoFormatDescriptionCreateFromH264ParameterSets(
                          nullptr, sets.size(), sets.data(), sizes.data(),
                          kLengthSize, &format);
  if (s != noErr)
  {
    return;
  }
  ClearFormat();
  format_ = format;
}

void VideoLayer::Enqueue(CMBlockBufferRef picture)
{
  if (!format_)
  {
    return;
  }
  CMSampleBufferRef sample = nullptr;
  size_t size = CMBlockBufferGetDataLength(picture);
  OSStatus s = CMSampleBufferCreateReady(nullptr, picture, format_, 1, 0,
                                         nullptr, 1, &size, &sample);
  if (s != noErr || !sample)
  {
    return;
  }
  // Each frame as soon as it's decoded: there is no playback clock here.
  if (CFArrayRef atts = CMSampleBufferGetSampleAttachmentsArray(sample, true);
      atts && CFArrayGetCount(atts) > 0)
  {
    // A sample's attachments are its to change, behind CFArray's const.
    const void* att = CFArrayGetValueAtIndex(atts, 0);
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
    auto* dict = static_cast<CFMutableDictionaryRef>(const_cast<void*>(att));
    CFDictionarySetValue(dict, kCMSampleAttachmentKey_DisplayImmediately,
                         kCFBooleanTrue);
  }
  Obj renderer = Send(display_.get(), "sampleBufferRenderer");
  if (Send<int64_t>(renderer, "status") == kFailed)
  {
    Send<void>(renderer, "flush");
  }
  Send<void>(renderer, "enqueueSampleBuffer:", sample);
  CFRelease(sample);
}

}  // namespace spanly::mac
