// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_PLATFORM_LINUX_VA_HPP_
#define SRC_PLATFORM_LINUX_VA_HPP_
// The Linux GPU path: VA-API (Intel, AMD). Capture converts on the GPU
// (vapostproc) and the encoder (vah264lpenc / vah264enc, or the HEVC ones)
// takes those frames without a copy, on the same VA display.

#include <gst/gst.h>

namespace spanly::platform::va {

/// VA-API conversion and encoding are both installed (and SPANLY_NO_VA isn't
/// set).
bool Available();
/// The best VA-API H.264 (or HEVC) encoder element name, or null.
const char* EncoderName(bool hevc = false);
/// The capture's VA display, handed to the encoder so both use the same one.
void SetDisplayContext(GstContext* context);  // takes a reference
GstContext* DisplayContext();                 // a new reference, or null

}  // namespace spanly::platform::va

#endif  // SRC_PLATFORM_LINUX_VA_HPP_
