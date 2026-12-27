// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_LINUX_VA_HPP_
#define PLATFORM_LINUX_VA_HPP_
// The Linux GPU path: VA-API (Intel, AMD). Capture converts on the GPU
// (vapostproc) and the encoder (vah264lpenc / vah264enc, or the HEVC ones)
// takes those frames without a copy, on the same VA display.

#include <gst/gst.h>

#include <mutex>

namespace spanly::platform::va {

/// VA-API conversion and encoding are both installed (and SPANLY_NO_VA isn't
/// set).
bool Available();
/// The best VA-API H.264 (or HEVC) encoder element name, or null.
const char* EncoderName(bool hevc = false);
/// The capture's VA display, handed to the encoder so both use the same one.
/// Any thread.
class SharedDisplay {
 public:
  SharedDisplay() = default;
  SharedDisplay(const SharedDisplay&) = delete;
  SharedDisplay& operator=(const SharedDisplay&) = delete;
  ~SharedDisplay();
  void Set(GstContext* context);  // takes a reference
  GstContext* Get() const;        // a new reference, or null

 private:
  mutable std::mutex m_;
  GstContext* context_ = nullptr;
};

}  // namespace spanly::platform::va

#endif  // PLATFORM_LINUX_VA_HPP_
