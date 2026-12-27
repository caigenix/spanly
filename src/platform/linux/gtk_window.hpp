// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_LINUX_GTK_WINDOW_HPP_
#define PLATFORM_LINUX_GTK_WINDOW_HPP_
// Shared by the windows that show a device's or another computer's screen.

#include <gst/gst.h>
#include <gtk/gtk.h>

#include <mutex>

#include "core/buffer.hpp"
#include "core/protocol/protocol.hpp"

namespace spanly::platform::gtk
{

/// How much of the work area such a window opens on, and the area where GTK
/// can't say.
constexpr double kScreenShare = 0.8;
constexpr GdkRectangle kUnknownArea{0, 0, 1280, 800};

// A mouse's side buttons, which GDK has no names for.
constexpr guint kButtonBack = 8;
constexpr guint kButtonForward = 9;

/// Puts CONFIG's parameter sets in front of the picture after them, where
/// GStreamer's parser wants them. Any thread.
class AccessUnits
{
 public:
  void Config(ByteView annex_b)
  {
    std::scoped_lock l(m_);
    config_.Clear();
    config_.Append(annex_b);
  }

  /// `picture`, written once, into the buffer the decoder gets.
  GstBuffer* Next(ByteView picture)
  {
    std::scoped_lock l(m_);
    GstBuffer* b = gst_buffer_new_allocate(
        nullptr, config_.size() + picture.size(), nullptr);
    if (!b)
    {
      return nullptr;
    }
    gst_buffer_fill(b, 0, config_.data(), config_.size());
    gst_buffer_fill(b, config_.size(), picture.data(), picture.size());
    config_.Clear();
    return b;
  }

 private:
  std::mutex m_;
  Buffer config_;
};

}  // namespace spanly::platform::gtk

#endif  // PLATFORM_LINUX_GTK_WINDOW_HPP_
