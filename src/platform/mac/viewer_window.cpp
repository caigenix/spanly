// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on the Mac showing another computer's screen (this computer is the
// viewer): H.264 or HEVC shown by an AVSampleBufferDisplayLayer (hardware
// decoding), full screen as its own Space by default, and this Mac's mouse and
// keyboard sent to the other computer as they are (keys by their place on the
// keyboard: the other computer applies its own layout).
#include <CoreGraphics/CoreGraphics.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <string>
#include <utility>

#include "core/protocol/hid.hpp"
#include "platform/mac/appkit.hpp"
#include "platform/mac/cursor.hpp"
#include "platform/mac/objc.hpp"
#include "platform/mac/video_layer.hpp"
#include "platform/platform.hpp"
#include "platform/viewer.hpp"

namespace spanly::platform
{

using mac::ClassBuilder;
using mac::Cls;
using mac::Instance;
using mac::NsString;
using mac::Obj;
using mac::Owner;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::SendSuper;

namespace
{

// kVK_ANSI_F, kVK_CapsLock
constexpr uint16_t kKeyF = 3;
constexpr uint16_t kCapsLock = 0x39;
constexpr uint64_t kKeyDownEvent = 10;  // NSEventTypeKeyDown
// NSWindowCollectionBehaviorFullScreenPrimary.
constexpr uint64_t kFullScreenPrimary = 1U << 7U;

// points
constexpr double kFirstWidth = 1280;
constexpr double kFirstHeight = 800;
constexpr double kMillimetersPerInch = 25.4;
constexpr double kUsualDpi = 110;  // of a Mac's screen, before scaling
constexpr int kSlowestRefresh = 30;
// A trackpad scrolls in points: this many are a wheel's notch.
constexpr double kPointsPerNotch = 10;

class MacViewerWindow : public ViewerWindow
{
 public:
  MacViewerWindow(const std::string& title, Input input)
      : input_(std::move(input)), video_(input_.shown)
  {
    Pool pool;
    CGRect frame = CGRectMake(0, 0, kFirstWidth, kFirstHeight);
    window_ = Ref(Send(Send(Cls("NSWindow"), "alloc"),
                       "initWithContentRect:styleMask:backing:defer:", frame,
                       mac::kUsualWindow, mac::kBuffered, NO));
    Send<void>(window_.get(), "setTitle:", NsString(title));
    Send<void>(window_.get(), "setReleasedWhenClosed:", NO);
    Send<void>(window_.get(), "setAcceptsMouseMovedEvents:", YES);
    // Its own Space when full screen, as a second monitor would be.
    Send<void>(window_.get(), "setCollectionBehavior:", kFullScreenPrimary);
    view_ =
        Ref(Send(Instance(ViewClass(), this, false), "initWithFrame:", frame));
    Send<void>(view_.get(), "setWantsLayer:", YES);
    Obj layer = Send(Cls("CALayer"), "layer");
    Send<void>(layer,
               "setBackgroundColor:", CGColorGetConstantColor(kCGColorBlack));
    Send<void>(view_.get(), "setLayer:", layer);
    Send<void>(layer, "addSublayer:", video_.get());
    Send<void>(window_.get(), "setContentView:", view_.get());
    Send<void>(window_.get(), "setDelegate:", view_.get());
    Send<void>(window_.get(), "center");
  }

  ~MacViewerWindow() override
  {
    *alive_ = false;
    Send<void>(window_.get(), "setDelegate:", nullptr);
    Send<void>(window_.get(), "close");
  }

  MacViewerWindow(const MacViewerWindow&) = delete;
  MacViewerWindow& operator=(const MacViewerWindow&) = delete;

  void Show(bool full_screen) override
  {
    Send<void>(Send(Cls("NSApplication"), "sharedApplication"),
               "activateIgnoringOtherApps:", YES);
    Send<void>(window_.get(), "makeKeyAndOrderFront:", nullptr);
    Send<BOOL>(window_.get(), "makeFirstResponder:", view_.get());
    SetFullScreen(full_screen);
  }

  void SetFullScreen(bool on) override
  {
    if (on != FullScreen())
    {
      Send<void>(window_.get(), "toggleFullScreen:", nullptr);
    }
  }

  bool FullScreen() const override
  {
    return (Send<uint64_t>(window_.get(), "styleMask") & mac::kFullScreen) != 0;
  }

  void SetTitle(const std::string& title) override
  {
    Pool pool;
    Send<void>(window_.get(), "setTitle:", NsString(title));
  }

  ScreenInfo Screen() const override
  {
    Pool pool;
    ScreenInfo info;
    Obj screen = Send(window_.get(), "screen");
    if (!screen)
    {
      screen = Send(Cls("NSScreen"), "mainScreen");
    }
    if (!screen)
    {
      return info;
    }
    auto f = Send<CGRect>(screen, "frame");
    auto scale = Send<double>(screen, "backingScaleFactor");
    info.width = static_cast<int>(f.size.width * scale);
    info.height = static_cast<int>(f.size.height * scale);
    auto number =
        Send<unsigned>(Send(Send(screen, "deviceDescription"),
                            "objectForKey:", NsString("NSScreenNumber")),
                       "unsignedIntValue");
    CGSize mm = CGDisplayScreenSize(number);
    info.dpi = static_cast<int>(
        mm.width > 0 ? info.width / (mm.width / kMillimetersPerInch)
                     : kUsualDpi * scale);
    info.refresh = std::max<int>(
        kSlowestRefresh,
        static_cast<int>(Send<int64_t>(screen, "maximumFramesPerSecond")));
    return info;
  }

  void SetVideo(int width, int height, bool hevc) override
  {
    if (width <= 0 || height <= 0)
    {
      return;
    }
    video_w_ = width;
    video_h_ = height;
    video_.Reset(hevc);
    auto alive = alive_;
    RunOnMain([this, alive, width, height] {
      if (!*alive || FullScreen())
      {
        return;
      }
      // A window shaped like the other computer's display.
      Obj screen = Send(window_.get(), "screen");
      if (!screen)
      {
        screen = Send(Cls("NSScreen"), "mainScreen");
      }
      double max_w = kFirstWidth;
      double max_h = kFirstHeight;
      if (screen)
      {
        auto v = Send<CGRect>(screen, "visibleFrame");
        max_w = v.size.width * mac::kScreenShare;
        max_h = v.size.height * mac::kScreenShare;
      }
      double s = std::min(max_w / width, max_h / height);
      Send<void>(window_.get(),
                 "setContentSize:", CGSizeMake(width * s, height * s));
    });
  }

  void Config(ByteView annex_b) override { video_.Config(annex_b); }
  void ShowFrame(ByteView annex_b, uint32_t frame_id) override
  {
    video_.Show(annex_b, frame_id);
  }
  void Clear() override { video_.Clear(); }

 private:
  // MARK: Input (main thread)

  /// A position as fractions of the letterboxed picture.
  std::pair<float, float> Position(Obj event) const
  {
    auto p = Send<CGPoint>(view_.get(), "convertPoint:fromView:",
                           Send<CGPoint>(event, "locationInWindow"), nullptr);
    auto b = Send<CGRect>(view_.get(), "bounds");
    double vw = video_w_;
    double vh = video_h_;
    double scale = std::min(b.size.width / vw, b.size.height / vh);
    double w = vw * scale;
    double h = vh * scale;
    if (w <= 0 || h <= 0)
    {
      return {0, 0};
    }
    double x = (p.x - (b.size.width - w) / 2) / w;
    double y = 1 - (p.y - (b.size.height - h) / 2) / h;  // AppKit's y is up
    return {static_cast<float>(std::clamp(x, 0.0, 1.0)),
            static_cast<float>(std::clamp(y, 0.0, 1.0))};
  }

  void Mouse(MouseEvent::Action action, MouseEvent::Button button,
             Obj event) const
  {
    if (!input_.mouse)
    {
      return;
    }
    auto [x, y] = Position(event);
    input_.mouse(action, button, x, y);
  }

  /// NSEvent's buttonNumber counts as MOUSE does.
  void Other(MouseEvent::Action action, Obj event) const
  {
    auto n = Send<int64_t>(event, "buttonNumber");
    using Button = MouseEvent::Button;
    if (std::cmp_greater_equal(n, std::to_underlying(Button::kMiddle)) &&
        std::cmp_less_equal(n, std::to_underlying(Button::kForward)))
    {
      Mouse(action, static_cast<Button>(n), event);
    }
  }

  void Wheel(Obj event)
  {
    if (!input_.wheel)
    {
      return;
    }
    // A trackpad scrolls in points; a wheel in lines, near enough one notch.
    double per_notch =
        Send<BOOL>(event, "hasPreciseScrollingDeltas") ? kPointsPerNotch : 1;
    auto [x, y] = Position(event);
    // Positive deltas show what is above and to the left (with the Mac's own
    // natural-scrolling choice already applied): the wheel's own directions.
    input_.wheel(
        x, y,
        static_cast<float>(-Send<double>(event, "scrollingDeltaX") / per_notch),
        static_cast<float>(Send<double>(event, "scrollingDeltaY") / per_notch));
  }

  void Key(bool pressed, uint16_t usage)
  {
    if (pressed)
    {
      held_.Add(usage);
    }
    else if (!held_.Remove(usage))
    {
      return;
    }
    if (input_.key)
    {
      input_.key(pressed, usage);
    }
  }

  void KeyDown(Obj event)
  {
    auto code = Send<uint16_t>(event, "keyCode");
    auto flags = Send<uint64_t>(event, "modifierFlags");
    constexpr uint64_t kChord = mac::kControl | mac::kOption | mac::kShift;
    if (code == kKeyF && (flags & kChord) == kChord)
    {
      if (input_.toggle_full_screen)
      {
        input_.toggle_full_screen();
      }
      return;
    }
    auto key = hid::ByMac(code);
    if (!key)
    {
      return;
    }
    Key(true, key->usage);
    // AppKit sends no key up while Command is down: let go at once.
    if (flags & mac::kCommand)
    {
      Key(false, key->usage);
    }
  }

  void KeyUp(Obj event)
  {
    if (auto key = hid::ByMac(Send<uint16_t>(event, "keyCode")))
    {
      Key(false, key->usage);
    }
  }

  /// A modifier went down or up: the event says which key, not which way.
  void FlagsChanged(Obj event)
  {
    auto code = Send<uint16_t>(event, "keyCode");
    auto key = hid::ByMac(code);
    if (!key)
    {
      return;
    }
    if (code == kCapsLock)  // a toggle: one press each time
    {
      Key(true, key->usage);
      Key(false, key->usage);
      return;
    }
    Key(!held_.Contains(key->usage), key->usage);
    // Command released: keys pressed with it got no key up of their own.
    if (!(Send<uint64_t>(event, "modifierFlags") & mac::kCommand))
    {
      held_.ForEach([this](uint16_t usage) {
        if (!hid::IsModifier(usage))
        {
          Key(false, usage);
        }
      });
    }
  }

  void ReleaseAll()
  {
    held_.ForEach([this](uint16_t usage) { Key(false, usage); });
  }

  static Class ViewClass();

  Input input_;
  mac::VideoLayer video_;
  Ref blank_cursor_{mac::NewBlankCursor()};  // outlives the view using it
  Ref window_;
  Ref view_;
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
  // until SetVideo
  std::atomic<int> video_w_{1};
  std::atomic<int> video_h_{1};
  hid::KeySet held_;  // main thread
};

template <void (MacViewerWindow::*kMethod)(Obj)>
void Forward(Obj o, SEL, Obj e)
{
  (Owner<MacViewerWindow>(o)->*kMethod)(e);
}

Class MacViewerWindow::ViewClass()
{
  using W = MacViewerWindow;
  return ClassBuilder("SpanlyViewerView", "NSView")
      .AddProtocol("NSWindowDelegate")
      .AddMethod(
          "acceptsFirstResponder", +[](Obj, SEL) -> BOOL { return YES; }, "c@:")
      .AddMethod(
          "acceptsFirstMouse:", +[](Obj, SEL, Obj) -> BOOL { return YES; },
          "c@:@")
      .AddMethod(
          "mouseMoved:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kMove,
                               MouseEvent::Button::kLeft, e);
          },
          "v@:@")
      .AddMethod(
          "mouseDragged:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kMove,
                               MouseEvent::Button::kLeft, e);
          },
          "v@:@")
      .AddMethod(
          "rightMouseDragged:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kMove,
                               MouseEvent::Button::kRight, e);
          },
          "v@:@")
      .AddMethod(
          "otherMouseDragged:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kMove,
                               MouseEvent::Button::kMiddle, e);
          },
          "v@:@")
      .AddMethod(
          "mouseDown:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kDown,
                               MouseEvent::Button::kLeft, e);
          },
          "v@:@")
      .AddMethod(
          "mouseUp:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kUp,
                               MouseEvent::Button::kLeft, e);
          },
          "v@:@")
      .AddMethod(
          "rightMouseDown:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kDown,
                               MouseEvent::Button::kRight, e);
          },
          "v@:@")
      .AddMethod(
          "rightMouseUp:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Mouse(MouseEvent::Action::kUp,
                               MouseEvent::Button::kRight, e);
          },
          "v@:@")
      .AddMethod(
          "otherMouseDown:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Other(MouseEvent::Action::kDown, e);
          },
          "v@:@")
      .AddMethod(
          "otherMouseUp:",
          +[](Obj o, SEL, Obj e) {
            Owner<W>(o)->Other(MouseEvent::Action::kUp, e);
          },
          "v@:@")
      .AddMethod(  // the other computer's own cursor is in the picture
          "resetCursorRects",
          +[](Obj o, SEL) {
            Send<void>(o, "addCursorRect:cursor:", Send<CGRect>(o, "bounds"),
                       Owner<W>(o)->blank_cursor_.get());
          },
          "v@:")
      .AddMethod("scrollWheel:", &Forward<&W::Wheel>, "v@:@")
      .AddMethod("keyDown:", &Forward<&W::KeyDown>, "v@:@")
      .AddMethod("keyUp:", &Forward<&W::KeyUp>, "v@:@")
      .AddMethod("flagsChanged:", &Forward<&W::FlagsChanged>, "v@:@")
      // Command shortcuts come here before keyDown:, and would otherwise go
      // to this app's menu: they are the other computer's.
      .AddMethod(
          "performKeyEquivalent:",
          +[](Obj o, SEL, Obj e) -> BOOL {
            Obj window = Send(o, "window");
            if (!window || !Send<BOOL>(window, "isKeyWindow") ||
                Send<uint64_t>(e, "type") != kKeyDownEvent)
            {
              return NO;
            }
            Owner<W>(o)->KeyDown(e);
            return YES;
          },
          "c@:@")
      .AddMethod(
          "layout",
          +[](Obj o, SEL) {
            SendSuper(o, "layout");
            Send<void>(Owner<W>(o)->video_.get(),
                       "setFrame:", Send<CGRect>(o, "bounds"));
          },
          "v@:")
      .AddMethod(
          "windowDidResignKey:",
          +[](Obj o, SEL, Obj) { Owner<W>(o)->ReleaseAll(); }, "v@:@")
      .AddMethod(
          "windowDidChangeScreen:",
          +[](Obj o, SEL, Obj) {
            auto* w = Owner<W>(o);
            if (w->input_.screen_changed)
            {
              w->input_.screen_changed();
            }
          },
          "v@:@")
      .AddMethod(
          "windowWillClose:",
          +[](Obj o, SEL, Obj) {
            auto* w = Owner<W>(o);
            w->ReleaseAll();
            if (w->input_.closed)
            {
              w->input_.closed();
            }
          },
          "v@:@")
      .Build();
}

}  // namespace

std::unique_ptr<ViewerWindow> ViewerWindow::Create(const std::string& title,
                                                   Input input)
{
  return std::make_unique<MacViewerWindow>(title, std::move(input));
}

}  // namespace spanly::platform
