// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on the Mac showing the tablet's own screen (the reverse direction):
// H.264 from the tablet shown by an AVSampleBufferDisplayLayer (hardware
// decoding), and mouse and keyboard input turned into taps, swipes and typing
// on the tablet.
#include <CoreGraphics/CoreGraphics.h>
#include <CoreMedia/CoreMedia.h>
#include <dispatch/dispatch.h>

#include <algorithm>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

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
using mac::Sel;
using mac::Send;
using mac::SendSuper;
using mac::ToString;

namespace {

class MacVideoWindow;

// Mac key codes that map to Android key codes.
constexpr std::pair<uint16_t, uint16_t> kKeys[] = {
    {36, 66},   {76, 66},  // return, enter -> KEYCODE_ENTER
    {51, 67},              // delete -> KEYCODE_DEL
    {117, 112},            // forward delete
    {48, 61},              // tab
    {123, 21},  {124, 22}, {125, 20}, {126, 19},  // arrows
};

uint8_t NalType(ByteView nal) {
  return nal.empty() ? 0 : static_cast<uint8_t>(nal[0] & 0x1FU);
}

class MacVideoWindow : public VideoWindow {
 public:
  MacVideoWindow(const std::string& title, Input input)
      : input_(std::move(input)) {
    Pool pool;
    queue_ =
        dispatch_queue_create("spanly.tablet-video", DISPATCH_QUEUE_SERIAL);
    CGRect frame = CGRectMake(0, 0, 900, 563);
    window_ = Ref(Send(Send(Cls("NSWindow"), "alloc"),
                       "initWithContentRect:styleMask:backing:defer:", frame,
                       15UL /* titled, closable, miniaturizable, resizable */,
                       2UL /* buffered */, NO));
    Send<void>(window_.get(), "setTitle:", NsString(title));
    Send<void>(window_.get(), "setReleasedWhenClosed:", NO);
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
    AddNavigationButtons();
    Send<void>(window_.get(), "center");
  }

  ~MacVideoWindow() override {
    Send<void>(window_.get(), "setDelegate:", nullptr);
    Send<void>(window_.get(), "close");
  }

  void Show() override {
    Send<void>(Send(Cls("NSApplication"), "sharedApplication"),
               "activateIgnoringOtherApps:", YES);
    Send<void>(window_.get(), "makeKeyAndOrderFront:", nullptr);
    Send<BOOL>(window_.get(), "makeFirstResponder:", view_.get());
  }

  void Close() override { Send<void>(window_.get(), "close"); }

  void SetControlAvailable(bool available) override {
    Pool pool;
    Send<void>(window_.get(), "setSubtitle:",
               NsString(available ? ""
                                  : "To control it from here, turn on “Spanly: "
                                    "control from computer” in the "
                                    "device's Settings › Accessibility"));
  }

  /// New stream geometry: shape the window like the tablet's screen.
  void SetVideoSize(int w, int h) override {
    video_w_ = w;
    video_h_ = h;
    Send<void>(window_.get(), "setContentAspectRatio:", CGSizeMake(w, h));
    Obj screen = Send(window_.get(), "screen");
    if (!screen) screen = Send(Cls("NSScreen"), "mainScreen");
    double max_h =
        screen ? Send<CGRect>(screen, "visibleFrame").size.height * 0.8 : 700;
    double height = std::min(max_h, static_cast<double>(h));
    Send<void>(window_.get(),
               "setContentSize:", CGSizeMake(height * w / h, height));
    dispatch_async(queue_, ^{
      ClearFormat();  // wait for the new parameter sets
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

  void ShowFrame(const Bytes& annex_b) override {
    // The block needs its own.
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
    Bytes copy = annex_b;
    dispatch_async(queue_, ^{
      Decode(copy);
    });
  }

 private:
  void ClearFormat() {
    if (format_) CFRelease(format_);
    format_ = nullptr;
  }

  void UpdateFormat(const std::vector<ByteView>& nals) {
    auto sps =
        std::ranges::find_if(nals, [](ByteView n) { return NalType(n) == 7; });
    auto pps =
        std::ranges::find_if(nals, [](ByteView n) { return NalType(n) == 8; });
    if (sps == nals.end() || pps == nals.end()) return;
    const uint8_t* sets[] = {sps->data(), pps->data()};
    size_t sizes[] = {sps->size(), pps->size()};
    CMVideoFormatDescriptionRef fmt = nullptr;
    if (CMVideoFormatDescriptionCreateFromH264ParameterSets(
            nullptr, 2, sets, sizes, 4, &fmt) != noErr) {
      return;
    }
    ClearFormat();
    format_ = fmt;
  }

  void Decode(const Bytes& annex_b) {
    auto nals = NalUnits(annex_b);
    if (std::ranges::any_of(nals, [](ByteView n) { return NalType(n) == 7; }))
      UpdateFormat(nals);
    if (!format_) return;
    // AVCC: each NAL unit with its 4-byte length; parameter sets and delimiters
    // dropped.
    Bytes avcc;
    for (ByteView nal : nals) {
      uint8_t t = NalType(nal);
      if (t == 7 || t == 8 || t == 9) continue;
      PutU32(avcc, static_cast<uint32_t>(nal.size()));
      avcc.insert(avcc.end(), nal.begin(), nal.end());
    }
    if (avcc.empty()) return;
    CMBlockBufferRef block = nullptr;
    if (CMBlockBufferCreateWithMemoryBlock(
            nullptr, nullptr, avcc.size(), nullptr, nullptr, 0, avcc.size(),
            kCMBlockBufferAssureMemoryNowFlag, &block) != noErr) {
      return;
    }
    CMBlockBufferReplaceDataBytes(avcc.data(), block, 0, avcc.size());
    CMSampleBufferRef sb = nullptr;
    size_t size = avcc.size();
    OSStatus s = CMSampleBufferCreateReady(nullptr, block, format_, 1, 0,
                                           nullptr, 1, &size, &sb);
    CFRelease(block);
    if (s != noErr || !sb) return;
    // Show each frame as soon as it's decoded; there is no playback clock here.
    if (CFArrayRef atts = CMSampleBufferGetSampleAttachmentsArray(sb, true);
        atts && CFArrayGetCount(atts) > 0) {
      auto dict = static_cast<CFMutableDictionaryRef>(
          const_cast<void*>(CFArrayGetValueAtIndex(atts, 0)));
      CFDictionarySetValue(dict, kCMSampleAttachmentKey_DisplayImmediately,
                           kCFBooleanTrue);
    }
    Obj renderer = Send(display_.get(), "sampleBufferRenderer");
    // Failed.
    if (Send<int64_t>(renderer, "status") == 2) Send<void>(renderer, "flush");
    Send<void>(renderer, "enqueueSampleBuffer:", sb);
    CFRelease(sb);
  }

  /// Position within the letterboxed video as fractions of the tablet's screen.
  std::pair<float, float> Position(Obj event) const {
    auto p = Send<CGPoint>(view_.get(), "convertPoint:fromView:",
                           Send<CGPoint>(event, "locationInWindow"), nullptr);
    CGRect r = VideoRect();
    if (r.size.width <= 0 || r.size.height <= 0) return {0, 0};
    auto x = static_cast<float>((p.x - r.origin.x) / r.size.width);
    // AppKit's y axis points up.
    auto y = static_cast<float>(1 - (p.y - r.origin.y) / r.size.height);
    return {std::clamp(x, 0.0F, 1.0F), std::clamp(y, 0.0F, 1.0F)};
  }

  CGRect VideoRect() const {
    auto b = Send<CGRect>(view_.get(), "bounds");
    if (video_w_ <= 0 || video_h_ <= 0) return b;
    double scale = std::min(b.size.width / video_w_, b.size.height / video_h_);
    double w = video_w_ * scale, h = video_h_ * scale;
    return CGRectMake(b.origin.x + (b.size.width - w) / 2,
                      b.origin.y + (b.size.height - h) / 2, w, h);
  }

  void SendPointer(uint8_t action, Obj event) const {
    auto [x, y] = Position(event);
    if (input_.pointer) input_.pointer(action, x, y);
  }

  void Scroll(Obj event) const {
    CGRect r = VideoRect();
    if (r.size.width <= 0 || !input_.scroll) return;
    // Mouse wheels scroll in lines.
    double line = Send<BOOL>(event, "hasPreciseScrollingDeltas") ? 1 : 12;
    auto [x, y] = Position(event);
    input_.scroll(x, y,
                  static_cast<float>(Send<double>(event, "scrollingDeltaX") *
                                     line / r.size.width),
                  static_cast<float>(Send<double>(event, "scrollingDeltaY") *
                                     line / r.size.height));
  }

  /// REMOTE_KEY: kind 0 text, 1 Android key code, 2 global action (1 back, 2
  /// home, 3 recents).
  bool SendKey(Obj event) const {
    // Command: Mac shortcuts stay here.
    if (Send<uint64_t>(event, "modifierFlags") & (1UL << 20)) return false;
    auto code = Send<uint16_t>(event, "keyCode");
    if (code == 53) return Action(1), true;  // esc -> Back
    if (const auto* it = std::ranges::find(
            kKeys, code, &std::pair<uint16_t, uint16_t>::first);
        it != std::end(kKeys)) {
      input_.key({1, static_cast<uint8_t>(it->second >> 8U),
                  static_cast<uint8_t>(it->second & 0xFFU)});
      return true;
    }
    std::string text = ToString(Send(event, "characters"));
    if (text.empty() || std::ranges::any_of(text, [](char c) {
          return static_cast<unsigned char>(c) < 32;
        })) {
      return true;
    }
    Bytes k{0};
    k.insert(k.end(), text.begin(),
             text.begin() +
                 static_cast<ptrdiff_t>(std::min<size_t>(text.size(), 255)));
    input_.key(k);
    return true;
  }

  void Action(uint8_t a) const {
    if (input_.key) input_.key({2, a});
  }

  void AddNavigationButtons() {
    Obj stack = Send(Cls("NSStackView"),
                     "stackViewWithViews:", Send(Cls("NSArray"), "array"));
    const std::pair<const char*, const char*> buttons[] = {
        {"chevron.backward", "Back"},
        {"circle", "Home"},
        {"square.on.square", "Recents"}};
    int64_t tag = 1;
    for (auto [symbol, label] : buttons) {
      Obj image = Send(Cls("NSImage"),
                       "imageWithSystemSymbolName:accessibilityDescription:",
                       NsString(symbol), NsString(label));
      Obj b = Send(Cls("NSButton"), "buttonWithImage:target:action:", image,
                   view_.get(), Sel("navigate:"));
      Send<void>(b, "setTag:", tag++);
      Send<void>(b, "setBezelStyle:", 7UL);  // textured rounded
      Send<void>(b, "setToolTip:", NsString(label));
      Send<void>(stack, "addArrangedSubview:", b);
    }
    // Zero would hide it.
    Send<void>(stack, "setFrameSize:", Send<CGSize>(stack, "fittingSize"));
    Obj vc = Send(Make("NSTitlebarAccessoryViewController"), "autorelease");
    Send<void>(vc, "setView:", stack);
    Send<void>(vc, "setLayoutAttribute:", 2L);  // trailing
    Send<void>(window_.get(), "addTitlebarAccessoryViewController:", vc);
  }

  static Class ViewClass() {
    static Class c = [] {
      return ClassBuilder("SpanlyTabletView", "NSView")
          .AddProtocol("NSWindowDelegate")
          .AddMethod(
              "acceptsFirstResponder", +[](Obj, SEL) -> BOOL { return YES; },
              "c@:")
          .AddMethod(
              "mouseDown:",
              +[](Obj o, SEL, Obj e) {
                Owner<MacVideoWindow>(o)->SendPointer(0, e);
              },
              "v@:@")
          .AddMethod(
              "mouseDragged:",
              +[](Obj o, SEL, Obj e) {
                Owner<MacVideoWindow>(o)->SendPointer(1, e);
              },
              "v@:@")
          .AddMethod(
              "mouseUp:",
              +[](Obj o, SEL, Obj e) {
                Owner<MacVideoWindow>(o)->SendPointer(2, e);
              },
              "v@:@")
          .AddMethod(
              "rightMouseDown:",
              +[](Obj o, SEL, Obj e) {
                Owner<MacVideoWindow>(o)->SendPointer(3, e);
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
                  SendSuper(o, "keyDown:", e);
              },
              "v@:@")
          .AddMethod(
              "navigate:",
              +[](Obj o, SEL, Obj sender) {
                Owner<MacVideoWindow>(o)->Action(
                    static_cast<uint8_t>(Send<int64_t>(sender, "tag")));
              },
              "v@:@")
          .AddMethod(
              "layout",
              +[](Obj o, SEL) {
                SendSuper(o, "layout");
                auto* w = Owner<MacVideoWindow>(o);
                Send<void>(w->display_.get(),
                           "setFrame:", Send<CGRect>(o, "bounds"));
              },
              "v@:")
          .AddMethod(
              "windowWillClose:",
              +[](Obj o, SEL, Obj) {
                auto* w = Owner<MacVideoWindow>(o);
                if (w->input_.closed) w->input_.closed();
              },
              "v@:@")
          .Build();
    }();
    return c;
  }

  Input input_;
  dispatch_queue_t queue_;
  Ref window_, view_, display_;
  CMVideoFormatDescriptionRef format_ = nullptr;  // decode queue only
  int video_w_ = 16, video_h_ = 10;
};

}  // namespace

std::unique_ptr<VideoWindow> VideoWindow::Create(const std::string& title,
                                                 Input input) {
  return std::make_unique<MacVideoWindow>(title, std::move(input));
}

}  // namespace spanly::platform
