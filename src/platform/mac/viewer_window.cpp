// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on the Mac showing another computer's screen (this computer is the
// viewer): H.264 or HEVC shown by an AVSampleBufferDisplayLayer (hardware
// decoding), full screen as its own Space by default, and this Mac's mouse and
// keyboard sent to the other computer as they are (keys by their place on the
// keyboard: the other computer applies its own layout).
#include <CoreGraphics/CoreGraphics.h>
#include <CoreMedia/CoreMedia.h>
#include <dispatch/dispatch.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/hid.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"
#include "platform/viewer.hpp"

namespace spanly::platform {

using mac::ClassBuilder;
using mac::Cls;
using mac::Instance;
using mac::Make;
using mac::NsString;
using mac::Obj;
using mac::Owner;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::SendSuper;

namespace {

// NSEvent modifier flags.
constexpr uint64_t kShift = 1UL << 17, kControl = 1UL << 18,
                   kOption = 1UL << 19, kCommand = 1UL << 20;
constexpr uint64_t kFullScreenStyle = 1UL << 14;  // NSWindowStyleMaskFullScreen
constexpr uint16_t kKeyF = 3, kCapsLock = 0x39;   // kVK_ANSI_F, kVK_CapsLock

/// A NAL unit's type: H.264's low 5 bits, HEVC's bits 1-6.
uint8_t NalType(ByteView nal, bool hevc) {
  if (nal.empty()) return 0;
  return hevc ? static_cast<uint8_t>((nal[0] >> 1U) & 0x3FU)
              : static_cast<uint8_t>(nal[0] & 0x1FU);
}

/// Parameter sets (VPS, SPS, PPS) and access unit delimiters: not pictures.
bool NotPicture(uint8_t type, bool hevc) {
  return hevc ? type >= 32 && type <= 35 : type >= 7 && type <= 9;
}

/// An NSCursor with a transparent image (+1), for the view: the other
/// computer's own cursor is already in the picture.
Obj MakeBlankCursor() {
  Pool pool;
  Obj image =
      Send(Send(Cls("NSImage"), "alloc"), "initWithSize:", CGSizeMake(1, 1));
  Obj cursor = Send(Send(Cls("NSCursor"), "alloc"),
                    "initWithImage:hotSpot:", image, CGPointMake(0, 0));
  mac::Release(image);  // the cursor keeps it
  return cursor;
}

class MacViewerWindow : public ViewerWindow {
 public:
  MacViewerWindow(const std::string& title, Input input)
      : input_(std::move(input)) {
    Pool pool;
    queue_ =
        dispatch_queue_create("spanly.viewer-video", DISPATCH_QUEUE_SERIAL);
    CGRect frame = CGRectMake(0, 0, 1280, 800);
    window_ = Ref(Send(Send(Cls("NSWindow"), "alloc"),
                       "initWithContentRect:styleMask:backing:defer:", frame,
                       15UL /* titled, closable, miniaturizable, resizable */,
                       2UL /* buffered */, NO));
    Send<void>(window_.get(), "setTitle:", NsString(title));
    Send<void>(window_.get(), "setReleasedWhenClosed:", NO);
    Send<void>(window_.get(), "setAcceptsMouseMovedEvents:", YES);
    // Its own Space when full screen, as a second monitor would be.
    Send<void>(window_.get(), "setCollectionBehavior:", 1UL << 7);
    view_ =
        Ref(Send(Instance(ViewClass(), this, false), "initWithFrame:", frame));
    Send<void>(view_.get(), "setWantsLayer:", YES);
    Obj layer = Send(Cls("CALayer"), "layer");
    Send<void>(layer,
               "setBackgroundColor:", CGColorGetConstantColor(kCGColorBlack));
    Send<void>(view_.get(), "setLayer:", layer);
    display_ = Ref(Make("AVSampleBufferDisplayLayer"));
    Send<void>(display_.get(),
               "setVideoGravity:", NsString("AVLayerVideoGravityResizeAspect"));
    Send<void>(layer, "addSublayer:", display_.get());
    Send<void>(window_.get(), "setContentView:", view_.get());
    Send<void>(window_.get(), "setDelegate:", view_.get());
    Send<void>(window_.get(), "center");
  }

  ~MacViewerWindow() override {
    *alive_ = false;
    Send<void>(window_.get(), "setDelegate:", nullptr);
    Send<void>(window_.get(), "close");
    // Let the decode queue finish with this object.
    dispatch_sync(queue_, ^{
      ClearFormat();
    });
  }

  MacViewerWindow(const MacViewerWindow&) = delete;
  MacViewerWindow& operator=(const MacViewerWindow&) = delete;

  void Show(bool full_screen) override {
    Send<void>(Send(Cls("NSApplication"), "sharedApplication"),
               "activateIgnoringOtherApps:", YES);
    Send<void>(window_.get(), "makeKeyAndOrderFront:", nullptr);
    Send<BOOL>(window_.get(), "makeFirstResponder:", view_.get());
    SetFullScreen(full_screen);
  }

  void SetFullScreen(bool on) override {
    if (on != FullScreen())
      Send<void>(window_.get(), "toggleFullScreen:", nullptr);
  }

  bool FullScreen() const override {
    return (Send<uint64_t>(window_.get(), "styleMask") & kFullScreenStyle) != 0;
  }

  void SetTitle(const std::string& title) override {
    Pool pool;
    Send<void>(window_.get(), "setTitle:", NsString(title));
  }

  ScreenInfo Screen() const override {
    Pool pool;
    ScreenInfo info;
    Obj screen = Send(window_.get(), "screen");
    if (!screen) screen = Send(Cls("NSScreen"), "mainScreen");
    if (!screen) return info;
    auto f = Send<CGRect>(screen, "frame");
    auto scale = Send<double>(screen, "backingScaleFactor");
    info.width = static_cast<int>(f.size.width * scale);
    info.height = static_cast<int>(f.size.height * scale);
    auto number =
        Send<unsigned>(Send(Send(screen, "deviceDescription"),
                            "objectForKey:", NsString("NSScreenNumber")),
                       "unsignedIntValue");
    CGSize mm = CGDisplayScreenSize(number);
    info.dpi = mm.width > 0 ? static_cast<int>(info.width / (mm.width / 25.4))
                            : static_cast<int>(110 * scale);
    info.refresh = std::max<int>(
        30, static_cast<int>(Send<int64_t>(screen, "maximumFramesPerSecond")));
    return info;
  }

  void SetVideo(int width, int height, bool hevc) override {
    if (width <= 0 || height <= 0) return;
    video_w_ = width;
    video_h_ = height;
    dispatch_async(queue_, ^{
      ClearFormat();  // wait for the new parameter sets
      hevc_ = hevc;
    });
    auto alive = alive_;
    RunOnMain([this, alive, width, height] {
      if (!*alive || FullScreen()) return;
      // A window shaped like the other computer's display, 80% of the screen.
      Obj screen = Send(window_.get(), "screen");
      if (!screen) screen = Send(Cls("NSScreen"), "mainScreen");
      double max_w = 1280, max_h = 800;
      if (screen) {
        auto v = Send<CGRect>(screen, "visibleFrame");
        max_w = v.size.width * 0.8;
        max_h = v.size.height * 0.8;
      }
      double s = std::min(max_w / width, max_h / height);
      Send<void>(window_.get(),
                 "setContentSize:", CGSizeMake(width * s, height * s));
    });
  }

  void Config(const Bytes& annex_b) override {
    // The block needs its own.
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
    Bytes copy = annex_b;
    dispatch_async(queue_, ^{
      UpdateFormat(NalUnits(copy));
    });
  }

  void ShowFrame(const Bytes& annex_b, uint32_t frame_id) override {
    // The block needs its own.
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
    Bytes copy = annex_b;
    dispatch_async(queue_, ^{
      Decode(copy);
      if (input_.shown) input_.shown(frame_id);
    });
  }

  void Clear() override {
    dispatch_async(queue_, ^{
      Send<void>(Send(display_.get(), "sampleBufferRenderer"),
                 "flushWithRemovalOfDisplayedImage:completionHandler:", YES,
                 nullptr);
    });
  }

 private:
  // MARK: Decoding (decode queue)

  void ClearFormat() {
    if (format_) CFRelease(format_);
    format_ = nullptr;
  }

  void UpdateFormat(const std::vector<ByteView>& nals) {
    std::vector<uint8_t> wanted =
        hevc_ ? std::vector<uint8_t>{32, 33, 34} : std::vector<uint8_t>{7, 8};
    std::vector<const uint8_t*> sets;
    std::vector<size_t> sizes;
    for (uint8_t type : wanted) {
      auto it = std::ranges::find_if(
          nals, [&](ByteView n) { return NalType(n, hevc_) == type; });
      if (it == nals.end()) return;
      sets.push_back(it->data());
      sizes.push_back(it->size());
    }
    CMVideoFormatDescriptionRef fmt = nullptr;
    OSStatus s =
        hevc_ ? CMVideoFormatDescriptionCreateFromHEVCParameterSets(
                    nullptr, sets.size(), sets.data(), sizes.data(), 4, nullptr,
                    &fmt)
              : CMVideoFormatDescriptionCreateFromH264ParameterSets(
                    nullptr, sets.size(), sets.data(), sizes.data(), 4, &fmt);
    if (s != noErr) return;
    ClearFormat();
    format_ = fmt;
  }

  void Decode(const Bytes& annex_b) {
    auto nals = NalUnits(annex_b);
    if (std::ranges::any_of(nals, [&](ByteView n) {
          return NotPicture(NalType(n, hevc_), hevc_);
        }))
      UpdateFormat(nals);
    if (!format_) return;
    // Each NAL unit with its 4-byte length, as Core Media takes them.
    Bytes sized;
    for (ByteView nal : nals) {
      if (NotPicture(NalType(nal, hevc_), hevc_)) continue;
      PutU32(sized, static_cast<uint32_t>(nal.size()));
      sized.insert(sized.end(), nal.begin(), nal.end());
    }
    if (sized.empty()) return;
    CMBlockBufferRef block = nullptr;
    if (CMBlockBufferCreateWithMemoryBlock(
            nullptr, nullptr, sized.size(), nullptr, nullptr, 0, sized.size(),
            kCMBlockBufferAssureMemoryNowFlag, &block) != noErr) {
      return;
    }
    CMBlockBufferReplaceDataBytes(sized.data(), block, 0, sized.size());
    CMSampleBufferRef sb = nullptr;
    size_t size = sized.size();
    OSStatus s = CMSampleBufferCreateReady(nullptr, block, format_, 1, 0,
                                           nullptr, 1, &size, &sb);
    CFRelease(block);
    if (s != noErr || !sb) return;
    // Each frame as soon as it's decoded: there is no playback clock here.
    if (CFArrayRef atts = CMSampleBufferGetSampleAttachmentsArray(sb, true);
        atts && CFArrayGetCount(atts) > 0) {
      auto dict = static_cast<CFMutableDictionaryRef>(
          const_cast<void*>(CFArrayGetValueAtIndex(atts, 0)));
      CFDictionarySetValue(dict, kCMSampleAttachmentKey_DisplayImmediately,
                           kCFBooleanTrue);
    }
    Obj renderer = Send(display_.get(), "sampleBufferRenderer");
    if (Send<int64_t>(renderer, "status") == 2) Send<void>(renderer, "flush");
    Send<void>(renderer, "enqueueSampleBuffer:", sb);
    CFRelease(sb);
  }

  // MARK: Input (main thread)

  /// A position as fractions of the letterboxed picture.
  std::pair<float, float> Position(Obj event) const {
    auto p = Send<CGPoint>(view_.get(), "convertPoint:fromView:",
                           Send<CGPoint>(event, "locationInWindow"), nullptr);
    auto b = Send<CGRect>(view_.get(), "bounds");
    double vw = video_w_, vh = video_h_;
    double scale = std::min(b.size.width / vw, b.size.height / vh);
    double w = vw * scale, h = vh * scale;
    if (w <= 0 || h <= 0) return {0, 0};
    double x = (p.x - (b.size.width - w) / 2) / w;
    double y = 1 - (p.y - (b.size.height - h) / 2) / h;  // AppKit's y is up
    return {static_cast<float>(std::clamp(x, 0.0, 1.0)),
            static_cast<float>(std::clamp(y, 0.0, 1.0))};
  }

  void Mouse(uint8_t action, uint8_t button, Obj event) const {
    if (!input_.mouse) return;
    auto [x, y] = Position(event);
    input_.mouse(action, button, x, y);
  }

  /// NSEvent's buttonNumber: 2 middle, 3 back, 4 forward.
  void Other(uint8_t action, Obj event) const {
    auto n = Send<int64_t>(event, "buttonNumber");
    if (n >= 2 && n <= 4) Mouse(action, static_cast<uint8_t>(n), event);
  }

  void Wheel(Obj event) {
    if (!input_.wheel) return;
    // A trackpad scrolls in points; a wheel in lines, near enough one notch.
    double per_notch =
        Send<BOOL>(event, "hasPreciseScrollingDeltas") ? 10.0 : 1.0;
    auto [x, y] = Position(event);
    // Positive deltas show what is above and to the left (with the Mac's own
    // natural-scrolling choice already applied): the wheel's own directions.
    input_.wheel(
        x, y,
        static_cast<float>(-Send<double>(event, "scrollingDeltaX") / per_notch),
        static_cast<float>(Send<double>(event, "scrollingDeltaY") / per_notch));
  }

  void Key(bool pressed, uint16_t usage) {
    if (pressed) {
      held_.insert(usage);
    } else if (held_.erase(usage) == 0) {
      return;
    }
    if (input_.key) input_.key(pressed, usage);
  }

  void KeyDown(Obj event) {
    auto code = Send<uint16_t>(event, "keyCode");
    auto flags = Send<uint64_t>(event, "modifierFlags");
    if (code == kKeyF && (flags & (kControl | kOption | kShift)) ==
                             (kControl | kOption | kShift)) {
      if (input_.toggle_full_screen) input_.toggle_full_screen();
      return;
    }
    auto key = hid::ByMac(code);
    if (!key) return;
    Key(true, key->usage);
    // AppKit sends no key up while Command is down: let go at once.
    if (flags & kCommand) Key(false, key->usage);
  }

  void KeyUp(Obj event) {
    if (auto key = hid::ByMac(Send<uint16_t>(event, "keyCode")))
      Key(false, key->usage);
  }

  /// A modifier went down or up: the event says which key, not which way.
  void FlagsChanged(Obj event) {
    auto code = Send<uint16_t>(event, "keyCode");
    auto key = hid::ByMac(code);
    if (!key) return;
    if (code == kCapsLock) {  // a toggle: one press each time
      Key(true, key->usage);
      Key(false, key->usage);
      return;
    }
    Key(!held_.contains(key->usage), key->usage);
    // Command released: keys pressed with it got no key up of their own.
    if (!(Send<uint64_t>(event, "modifierFlags") & kCommand)) {
      for (uint16_t u : std::set<uint16_t>(held_)) {
        if (!hid::IsModifier(u)) Key(false, u);
      }
    }
  }

  void ReleaseAll() {
    for (uint16_t u : std::set<uint16_t>(held_)) Key(false, u);
  }

  static Class ViewClass();

  Input input_;
  dispatch_queue_t queue_;
  Ref blank_cursor_{MakeBlankCursor()};  // outlives the view, which uses it
  Ref window_, view_, display_;
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
  std::atomic<int> video_w_{16}, video_h_{10};
  std::set<uint16_t> held_;  // keys down now, by HID usage (main thread)
  // Decode queue only.
  CMVideoFormatDescriptionRef format_ = nullptr;
  bool hevc_ = false;
};

template <void (MacViewerWindow::*F)(Obj)>
void Forward(Obj o, SEL, Obj e) {
  (Owner<MacViewerWindow>(o)->*F)(e);
}

Class MacViewerWindow::ViewClass() {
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
          +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(0, 0, e); }, "v@:@")
      .AddMethod(
          "mouseDragged:",
          +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(0, 0, e); }, "v@:@")
      .AddMethod(
          "rightMouseDragged:",
          +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(0, 1, e); }, "v@:@")
      .AddMethod(
          "otherMouseDragged:",
          +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(0, 2, e); }, "v@:@")
      .AddMethod(
          "mouseDown:", +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(1, 0, e); },
          "v@:@")
      .AddMethod(
          "mouseUp:", +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(2, 0, e); },
          "v@:@")
      .AddMethod(
          "rightMouseDown:",
          +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(1, 1, e); }, "v@:@")
      .AddMethod(
          "rightMouseUp:",
          +[](Obj o, SEL, Obj e) { Owner<W>(o)->Mouse(2, 1, e); }, "v@:@")
      .AddMethod(
          "otherMouseDown:",
          +[](Obj o, SEL, Obj e) { Owner<W>(o)->Other(1, e); }, "v@:@")
      .AddMethod(
          "otherMouseUp:", +[](Obj o, SEL, Obj e) { Owner<W>(o)->Other(2, e); },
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
                Send<uint64_t>(e, "type") != 10 /* NSEventTypeKeyDown */) {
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
            Send<void>(Owner<W>(o)->display_.get(),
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
            if (w->input_.screen_changed) w->input_.screen_changed();
          },
          "v@:@")
      .AddMethod(
          "windowWillClose:",
          +[](Obj o, SEL, Obj) {
            auto* w = Owner<W>(o);
            w->ReleaseAll();
            if (w->input_.closed) w->input_.closed();
          },
          "v@:@")
      .Build();
}

}  // namespace

std::unique_ptr<ViewerWindow> ViewerWindow::Create(const std::string& title,
                                                   Input input) {
  return std::make_unique<MacViewerWindow>(title, std::move(input));
}

}  // namespace spanly::platform
