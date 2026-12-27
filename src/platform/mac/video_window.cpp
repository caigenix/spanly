// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on the Mac showing the device's own screen (the reverse direction):
// H.264 from the device shown by an AVSampleBufferDisplayLayer (hardware
// decoding), and mouse and keyboard input turned into taps, swipes and typing
// on the device.
#include <CoreGraphics/CoreGraphics.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

#include "core/protocol/remote_key.hpp"
#include "platform/mac/appkit.hpp"
#include "platform/mac/objc.hpp"
#include "platform/mac/video_layer.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

using mac::ClassBuilder;
using mac::Cls;
using mac::Instance;
using mac::Make;
using mac::NsString;
using mac::Obj;
using mac::Owner;
using mac::Pool;
using mac::Ref;
using mac::Sel;
using mac::Send;
using mac::SendSuper;
using mac::ToString;

namespace
{

class MacVideoWindow;

// Carbon's kVK_*, and what each is on Android.
constexpr uint16_t kMacReturn = 36;
constexpr uint16_t kMacTab = 48;
constexpr uint16_t kMacDelete = 51;
constexpr uint16_t kMacEscape = 53;
constexpr uint16_t kMacKeypadEnter = 76;
constexpr uint16_t kMacForwardDelete = 117;
constexpr uint16_t kMacLeft = 123;
constexpr uint16_t kMacRight = 124;
constexpr uint16_t kMacDown = 125;
constexpr uint16_t kMacUp = 126;
constexpr auto kKeys = std::to_array<std::pair<uint16_t, uint16_t>>({
    {kMacReturn, remote_key::kEnter},
    {kMacKeypadEnter, remote_key::kEnter},
    {kMacDelete, remote_key::kBackspace},
    {kMacForwardDelete, remote_key::kForwardDelete},
    {kMacTab, remote_key::kTab},
    {kMacLeft, remote_key::kLeft},
    {kMacRight, remote_key::kRight},
    {kMacDown, remote_key::kDown},
    {kMacUp, remote_key::kUp},
});

// points, 16:10
constexpr double kFirstWidth = 900;
constexpr double kFirstHeight = 563;
constexpr double kNoScreenHeight = 700;
// A mouse wheel scrolls in lines; this many points each.
constexpr double kLine = 12;

class MacVideoWindow : public VideoWindow
{
 public:
  MacVideoWindow(const std::string& title, Input input)
      : input_(std::move(input))
  {
    Pool pool;
    CGRect frame = CGRectMake(0, 0, kFirstWidth, kFirstHeight);
    window_ = Ref(Send(Send(Cls("NSWindow"), "alloc"),
                       "initWithContentRect:styleMask:backing:defer:", frame,
                       mac::kUsualWindow, mac::kBuffered, NO));
    Send<void>(window_.get(), "setTitle:", NsString(title));
    Send<void>(window_.get(), "setReleasedWhenClosed:", NO);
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
    AddNavigationButtons();
    Send<void>(window_.get(), "center");
  }

  MacVideoWindow(const MacVideoWindow&) = delete;
  MacVideoWindow& operator=(const MacVideoWindow&) = delete;
  ~MacVideoWindow() override
  {
    Send<void>(window_.get(), "setDelegate:", nullptr);
    Send<void>(window_.get(), "close");
  }

  void Show() override
  {
    Send<void>(Send(Cls("NSApplication"), "sharedApplication"),
               "activateIgnoringOtherApps:", YES);
    Send<void>(window_.get(), "makeKeyAndOrderFront:", nullptr);
    Send<BOOL>(window_.get(), "makeFirstResponder:", view_.get());
  }

  void Close() override { Send<void>(window_.get(), "close"); }

  void SetControlHint(const std::string& hint) override
  {
    Pool pool;
    Send<void>(window_.get(), "setSubtitle:", NsString(hint));
  }

  /// New stream geometry: shape the window like the device's screen.
  void SetVideoSize(int w, int h) override
  {
    video_w_ = w;
    video_h_ = h;
    Send<void>(window_.get(), "setContentAspectRatio:", CGSizeMake(w, h));
    Obj screen = Send(window_.get(), "screen");
    if (!screen)
    {
      screen = Send(Cls("NSScreen"), "mainScreen");
    }
    double max_h = screen ? Send<CGRect>(screen, "visibleFrame").size.height *
                                mac::kScreenShare
                          : kNoScreenHeight;
    double height = std::min(max_h, static_cast<double>(h));
    Send<void>(window_.get(),
               "setContentSize:", CGSizeMake(height * w / h, height));
    video_.Reset(false);
  }

  void Config(ByteView annex_b) override { video_.Config(annex_b); }
  void ShowFrame(ByteView annex_b) override { video_.Show(annex_b); }

 private:
  /// Position within the letterboxed video as fractions of the device's screen.
  std::pair<float, float> Position(Obj event) const
  {
    auto p = Send<CGPoint>(view_.get(), "convertPoint:fromView:",
                           Send<CGPoint>(event, "locationInWindow"), nullptr);
    CGRect r = VideoRect();
    if (r.size.width <= 0 || r.size.height <= 0)
    {
      return {0, 0};
    }
    auto x = static_cast<float>((p.x - r.origin.x) / r.size.width);
    // AppKit's y axis points up.
    auto y = static_cast<float>(1 - (p.y - r.origin.y) / r.size.height);
    return {std::clamp(x, 0.0F, 1.0F), std::clamp(y, 0.0F, 1.0F)};
  }

  CGRect VideoRect() const
  {
    auto b = Send<CGRect>(view_.get(), "bounds");
    if (video_w_ <= 0 || video_h_ <= 0)
    {
      return b;
    }
    double scale = std::min(b.size.width / video_w_, b.size.height / video_h_);
    double w = video_w_ * scale;
    double h = video_h_ * scale;
    return CGRectMake(b.origin.x + (b.size.width - w) / 2,
                      b.origin.y + (b.size.height - h) / 2, w, h);
  }

  void SendPointer(TouchAction action, Obj event) const
  {
    auto [x, y] = Position(event);
    if (input_.pointer)
    {
      input_.pointer(action, x, y);
    }
  }

  void Scroll(Obj event) const
  {
    CGRect r = VideoRect();
    if (r.size.width <= 0 || !input_.scroll)
    {
      return;
    }
    double line = Send<BOOL>(event, "hasPreciseScrollingDeltas") ? 1 : kLine;
    auto [x, y] = Position(event);
    input_.scroll(x, y,
                  static_cast<float>(Send<double>(event, "scrollingDeltaX") *
                                     line / r.size.width),
                  static_cast<float>(Send<double>(event, "scrollingDeltaY") *
                                     line / r.size.height));
  }

  bool SendKey(Obj event) const
  {
    // Command: Mac shortcuts stay here.
    if (Send<uint64_t>(event, "modifierFlags") & mac::kCommand)
    {
      return false;
    }
    auto code = Send<uint16_t>(event, "keyCode");
    if (code == kMacEscape)
    {
      return Action(remote_key::Action::kBack), true;
    }
    if (const auto* it = std::ranges::find(
            kKeys, code, &std::pair<uint16_t, uint16_t>::first);
        it != std::end(kKeys))
    {
      if (input_.key)
      {
        input_.key(remote_key::AndroidKey(it->second));
      }
      return true;
    }
    std::string text = ToString(Send(event, "characters"));
    if (text.empty() || std::ranges::any_of(text, [](char c) {
          return remote_key::IsControl(static_cast<unsigned char>(c));
        }))
    {
      return true;
    }
    if (input_.key)
    {
      input_.key(remote_key::Text(text));
    }
    return true;
  }

  void Action(remote_key::Action a) const
  {
    if (input_.key)
    {
      input_.key(remote_key::Global(a));
    }
  }

  void AddNavigationButtons()
  {
    Obj stack = Send(Cls("NSStackView"),
                     "stackViewWithViews:", Send(Cls("NSArray"), "array"));
    struct Button
    {
      const char* symbol;
      const char* label;
      remote_key::Action action;
    };
    constexpr auto kButtons = std::to_array<Button>(
        {{"chevron.backward", "Back", remote_key::Action::kBack},
         {"circle", "Home", remote_key::Action::kHome},
         {"square.on.square", "Recents", remote_key::Action::kRecents}});
    constexpr uint64_t kTexturedRounded = 7;  // NSBezelStyle
    constexpr int64_t kTrailing = 2;          // NSLayoutAttribute
    for (auto [symbol, label, action] : kButtons)
    {
      Obj image = Send(Cls("NSImage"),
                       "imageWithSystemSymbolName:accessibilityDescription:",
                       NsString(symbol), NsString(label));
      Obj b = Send(Cls("NSButton"), "buttonWithImage:target:action:", image,
                   view_.get(), Sel("navigate:"));
      Send<void>(b, "setTag:", static_cast<int64_t>(action));
      Send<void>(b, "setBezelStyle:", kTexturedRounded);
      Send<void>(b, "setToolTip:", NsString(label));
      Send<void>(stack, "addArrangedSubview:", b);
    }
    // Zero would hide it.
    Send<void>(stack, "setFrameSize:", Send<CGSize>(stack, "fittingSize"));
    Obj vc = Send(Make("NSTitlebarAccessoryViewController"), "autorelease");
    Send<void>(vc, "setView:", stack);
    Send<void>(vc, "setLayoutAttribute:", kTrailing);
    Send<void>(window_.get(), "addTitlebarAccessoryViewController:", vc);
  }

  static Class ViewClass()
  {
    return ClassBuilder("SpanlyDeviceView", "NSView")
        .AddProtocol("NSWindowDelegate")
        .AddMethod(
            "acceptsFirstResponder", +[](Obj, SEL) -> BOOL { return YES; },
            "c@:")
        .AddMethod(
            "mouseDown:",
            +[](Obj o, SEL, Obj e) {
              Owner<MacVideoWindow>(o)->SendPointer(TouchAction::kDown, e);
            },
            "v@:@")
        .AddMethod(
            "mouseDragged:",
            +[](Obj o, SEL, Obj e) {
              Owner<MacVideoWindow>(o)->SendPointer(TouchAction::kMove, e);
            },
            "v@:@")
        .AddMethod(
            "mouseUp:",
            +[](Obj o, SEL, Obj e) {
              Owner<MacVideoWindow>(o)->SendPointer(TouchAction::kUp, e);
            },
            "v@:@")
        .AddMethod(
            "rightMouseDown:",
            +[](Obj o, SEL, Obj e) {
              Owner<MacVideoWindow>(o)->SendPointer(TouchAction::kLongPress, e);
            },
            "v@:@")
        .AddMethod(
            "scrollWheel:",
            +[](Obj o, SEL, Obj e) { Owner<MacVideoWindow>(o)->Scroll(e); },
            "v@:@")
        .AddMethod(
            "keyDown:",
            +[](Obj o, SEL, Obj e) {
              if (!Owner<MacVideoWindow>(o)->SendKey(e))
              {
                SendSuper(o, "keyDown:", e);
              }
            },
            "v@:@")
        .AddMethod(
            "navigate:",
            +[](Obj o, SEL, Obj sender) {
              Owner<MacVideoWindow>(o)->Action(static_cast<remote_key::Action>(
                  Send<int64_t>(sender, "tag")));
            },
            "v@:@")
        .AddMethod(
            "layout",
            +[](Obj o, SEL) {
              SendSuper(o, "layout");
              auto* w = Owner<MacVideoWindow>(o);
              Send<void>(w->video_.get(),
                         "setFrame:", Send<CGRect>(o, "bounds"));
            },
            "v@:")
        .AddMethod(
            "windowWillClose:",
            +[](Obj o, SEL, Obj) {
              auto* w = Owner<MacVideoWindow>(o);
              if (w->input_.closed)
              {
                w->input_.closed();
              }
            },
            "v@:@")
        .Build();
  }

  Input input_;
  mac::VideoLayer video_;
  Ref window_;
  Ref view_;
  // none yet
  int video_w_ = 0;
  int video_h_ = 0;
};

}  // namespace

std::unique_ptr<VideoWindow> VideoWindow::Create(const std::string& title,
                                                 Input input)
{
  return std::make_unique<MacVideoWindow>(title, std::move(input));
}

}  // namespace spanly::platform
