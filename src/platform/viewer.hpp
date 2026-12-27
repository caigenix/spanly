// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_VIEWER_HPP_
#define PLATFORM_VIEWER_HPP_
// What a computer needs to show another computer's screen (PROTOCOL.md, "A
// computer as the viewer"): a window with the picture, decoded in hardware
// where the system can, that sends this computer's mouse and keyboard to the
// other computer while it has focus; and a dialog asking for a line of text
// (an address). src/platform/<os>/viewer_window.cpp implements it.

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "core/protocol/protocol.hpp"

namespace spanly::platform
{

/// The screen a window is on, as the other computer should make its display.
struct ScreenInfo
{
  // Where the system can't say: a usual monitor.
  static constexpr int kUsualWidth = 1920;
  static constexpr int kUsualHeight = 1080;
  static constexpr int kUsualDpi = 96;

  // pixels
  int width = kUsualWidth;
  int height = kUsualHeight;
  int dpi = kUsualDpi;
  int refresh = Hello::kUsualRefresh;  // Hz
};

class ViewerWindow
{
 public:
  /// What the window hears from the user. Main thread, except `shown`.
  struct Input
  {
    /// MOUSE: x, y: fractions of the picture.
    std::function<void(MouseEvent::Action action, MouseEvent::Button button,
                       float x, float y)>
        mouse;
    /// WHEEL, in notches: dy > 0 shows what is above (a wheel turned away from
    /// the user, with classic scrolling), dx > 0 what is to the right.
    std::function<void(float x, float y, float dx, float dy)> wheel;
    /// A key down or up, by its USB HID usage (hid.hpp). Every key still down
    /// goes up when the window loses focus.
    std::function<void(bool pressed, uint16_t usage)> key;
    /// A frame went to the screen (any thread): ACK it.
    std::function<void(uint32_t frame_id)> shown;
    /// The window is now on another screen.
    std::function<void()> screen_changed;
    /// The user asked to leave or enter full screen with Control+Alt+Shift+F
    /// (Control+Option+Shift+F on a Mac), the one chord kept from the other
    /// computer.
    std::function<void()> toggle_full_screen;
    /// The user closed the window.
    std::function<void()> closed;
  };

  /// Null where the system can't show video (Linux without GStreamer/GTK).
  static std::unique_ptr<ViewerWindow> Create(const std::string& title,
                                              Input input);
  virtual ~ViewerWindow() = default;

  // Main thread.
  virtual void Show(bool full_screen) = 0;
  virtual void SetFullScreen(bool on) = 0;
  virtual bool FullScreen() const = 0;
  virtual void SetTitle(const std::string& title) = 0;
  /// The screen the window is on (or will open on).
  virtual ScreenInfo Screen() const = 0;

  // Any thread, in the order the messages came: SIZE, CONFIG, FRAME. Each
  // copies what it still needs once it returns.
  /// A new stream: its size, and HEVC (else H.264). The pictures wait for the
  /// parameter sets that follow.
  virtual void SetVideo(int width, int height, bool hevc) = 0;
  virtual void Config(ByteView annex_b) = 0;
  /// One access unit; Input::shown gets `frame_id` once it is on its way to the
  /// screen (decoded, or given to the system's decoder).
  virtual void ShowFrame(ByteView annex_b, uint32_t frame_id) = 0;
  /// Drop the picture (the other computer stopped sharing).
  virtual void Clear() = 0;
};

/// Whether this computer decodes HEVC in hardware (HELLO capability bit 0).
bool DecodesHevc();

/// A question with a line of text to answer (main thread, modal): the text, or
/// none if the user cancelled. The caller gives every label (translated).
std::optional<std::string> AskText(const std::string& title,
                                   const std::string& message,
                                   const std::string& initial,
                                   const std::string& ok,
                                   const std::string& cancel);

}  // namespace spanly::platform

#endif  // PLATFORM_VIEWER_HPP_
