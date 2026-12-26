// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_MAC_VIDEO_LAYER_HPP_
#define PLATFORM_MAC_VIDEO_LAYER_HPP_
// H.264 or HEVC in an AVSampleBufferDisplayLayer (hardware decoding), for the
// windows that show a device's or another computer's screen.

#include <CoreMedia/CoreMedia.h>
#include <dispatch/dispatch.h>

#include <atomic>
#include <cstdint>
#include <functional>

#include "core/protocol/protocol.hpp"
#include "platform/mac/objc.hpp"

namespace spanly::mac {

class VideoLayer {
 public:
  /// `shown` (optional) hears of each picture once it is on its way to the
  /// screen, on a thread of this layer's own.
  explicit VideoLayer(std::function<void(uint32_t id)> shown = {});
  /// Waits for the pictures under way.
  ~VideoLayer();
  VideoLayer(const VideoLayer&) = delete;
  VideoLayer& operator=(const VideoLayer&) = delete;

  /// The CALayer.
  Obj get() const { return display_.get(); }

  // Any thread, in the order the messages came. Each copies what it needs.
  /// A new stream: its pictures wait for the parameter sets that follow.
  void Reset(bool hevc);
  /// Parameter sets, Annex B.
  void Config(ByteView annex_b);
  /// One access unit, Annex B.
  void Show(ByteView annex_b, uint32_t id = 0);
  /// Drops the picture.
  void Clear();

 private:
  // On queue_.
  void ClearFormat();
  void UpdateFormat(ByteView annex_b, bool hevc);
  void Enqueue(CMBlockBufferRef picture);

  std::function<void(uint32_t id)> shown_;
  dispatch_queue_t queue_;
  Ref display_;
  std::atomic<bool> hevc_{false};
  CMVideoFormatDescriptionRef format_ = nullptr;  // queue_ only
};

}  // namespace spanly::mac

#endif  // PLATFORM_MAC_VIDEO_LAYER_HPP_
