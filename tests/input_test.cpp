// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Input from the tablet (PROTOCOL.md, "Input"): the byte layouts both apps
// write, the key table, and the menu's translations.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstring>
#include <format>
#include <initializer_list>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

#include "app/i18n.hpp"
#include "core/hid.hpp"
#include "core/link.hpp"
#include "core/protocol.hpp"

namespace spanly {
namespace {

uint8_t Type(Msg m) { return static_cast<uint8_t>(m); }

TEST(InputTest, PenCarriesPressureTiltAndEraser) {
  PenEvent e{
      PenEvent::kMove, PenEvent::kEraser, 0.25F, 0.5F, 0.75F, -30.F, 45.F};
  Bytes p = e.Encode();
  ASSERT_EQ(p.size(), kPenSize);
  ASSERT_TRUE(Plausible(Type(Msg::kPen), p.size()));
  EXPECT_FALSE(Plausible(Type(Msg::kPen), 14));  // the old layout
  // Big-endian floats, after action and buttons: x = 0.25 is 0x3E800000.
  EXPECT_EQ(p[0], PenEvent::kMove);
  EXPECT_EQ(p[1], PenEvent::kEraser);
  EXPECT_EQ(U32At(p, 2), 0x3E800000U);
  PenEvent back = PenEvent::Parse(p);
  EXPECT_FLOAT_EQ(back.pressure, 0.75F);
  EXPECT_FLOAT_EQ(back.tilt_x, -30.F);
  EXPECT_FLOAT_EQ(back.tilt_y, 45.F);
}

TEST(InputTest, MouseAndWheel) {
  MouseEvent m{MouseEvent::kDown, MouseEvent::kBack, 0.5F, 1.F};
  Bytes p = m.Encode();
  ASSERT_TRUE(Plausible(Type(Msg::kMouse), p.size()));
  MouseEvent back = MouseEvent::Parse(p);
  EXPECT_EQ(back.action, MouseEvent::kDown);
  EXPECT_EQ(back.button, MouseEvent::kBack);
  EXPECT_FLOAT_EQ(back.y, 1.F);
  EXPECT_TRUE(Plausible(Type(Msg::kWheel), 16));
  EXPECT_FALSE(Plausible(Type(Msg::kWheel), 12));
}

TEST(InputTest, TouchesCarryEveryFinger) {
  std::vector<Finger> fingers = {{3, Finger::kDown, 0.1F, 0.2F},
                                 {7, Finger::kMove, 0.3F, 0.4F}};
  Bytes p = EncodeTouches(fingers);
  ASSERT_EQ(p.size(), 21U);
  ASSERT_TRUE(Plausible(Type(Msg::kTouches), p.size()));
  EXPECT_FALSE(Plausible(Type(Msg::kTouches), 20));  // not whole fingers
  EXPECT_FALSE(Plausible(Type(Msg::kTouches), 1 + 10 * 11));  // > 10
  auto back = ParseTouches(p);
  ASSERT_EQ(back.size(), 2U);
  EXPECT_EQ(back[1].id, 7);
  EXPECT_EQ(back[1].action, Finger::kMove);
  EXPECT_FLOAT_EQ(back[0].y, 0.2F);
  // A count larger than the fingers sent reads only those there.
  p[0] = 9;
  EXPECT_EQ(ParseTouches(p).size(), 2U);
}

TEST(InputTest, KeysAsHidUsagesAndText) {
  KeyEvent k{KeyEvent::kHid, true, 0x04, {}};  // A, down
  Bytes p = k.Encode();
  EXPECT_EQ(p, (Bytes{3, 1, 0x00, 0x04}));
  auto back = KeyEvent::Parse(p);
  ASSERT_TRUE(back.has_value());
  EXPECT_TRUE(back->pressed);
  EXPECT_EQ(back->usage, 0x04);
  EXPECT_FALSE(KeyEvent::Parse(Bytes{3, 1, 0}).has_value());  // too short
  KeyEvent text{KeyEvent::kText, false, 0, "héllo"};
  auto typed = KeyEvent::Parse(text.Encode());
  ASSERT_TRUE(typed.has_value());
  EXPECT_EQ(typed->text, "héllo");
}

/// A link fed the bytes a device sent.
class FedLink : public Link {
 public:
  void Feed(const Bytes& wire) {
    reader_.Push(wire);
    Drain(reader_);
  }

 private:
  Reader reader_;
};

Bytes Floats(std::initializer_list<float> values) {
  Bytes p;
  for (float f : values) {
    uint32_t bits = 0;
    std::memcpy(&bits, &f, sizeof bits);
    PutU32(p, bits);
  }
  return p;
}

// Each system turns positions and deltas into whole pixels and wheel steps: a
// NaN or a huge value there overflows an integer, and a NaN kept as a wheel's
// remainder would spoil every later turn.
TEST(InputTest, InputFloatsAreFiniteAndBounded) {
  constexpr float kNan = std::numeric_limits<float>::quiet_NaN();
  constexpr float kInf = std::numeric_limits<float>::infinity();
  Bytes mouse{MouseEvent::kMove, MouseEvent::kLeft};
  Bytes xy = Floats({kNan, -kInf});
  mouse.insert(mouse.end(), xy.begin(), xy.end());
  MouseEvent m = MouseEvent::Parse(mouse);
  EXPECT_EQ(m.x, 0.F);
  EXPECT_EQ(m.y, -kMaxInputValue);

  PenEvent pen{PenEvent::kDown, 0, 0.5F, kInf, kNan, 1e30F, -1e30F};
  PenEvent p = PenEvent::Parse(pen.Encode());
  EXPECT_FLOAT_EQ(p.x, 0.5F);
  EXPECT_EQ(p.y, kMaxInputValue);
  EXPECT_EQ(p.pressure, 0.F);
  EXPECT_EQ(p.tilt_x, kMaxInputValue);
  EXPECT_EQ(p.tilt_y, -kMaxInputValue);

  auto fingers = ParseTouches(EncodeTouches({{1, Finger::kDown, kNan, 2e9F}}));
  ASSERT_EQ(fingers.size(), 1U);
  EXPECT_EQ(fingers[0].x, 0.F);
  EXPECT_EQ(fingers[0].y, kMaxInputValue);

  FedLink link;
  std::vector<float> got;
  link.on_wheel = [&](float x, float y, float dx, float dy) {
    got = {x, y, dx, dy};
  };
  link.on_touch = [&](uint8_t, float x, float y) { got = {x, y}; };
  link.on_scroll = [&](uint8_t, uint8_t, bool, float x, float y, float dx,
                       float dy) { got = {x, y, dx, dy}; };
  link.on_zoom = [&](int8_t, float x, float y) { got = {x, y}; };
  link.Feed(Encode(Msg::kWheel, Floats({0.5F, kNan, kInf, -3e38F})));
  EXPECT_EQ(got,
            (std::vector<float>{0.5F, 0.F, kMaxInputValue, -kMaxInputValue}));
  Bytes touch{0};
  Bytes at = Floats({kNan, kInf});
  touch.insert(touch.end(), at.begin(), at.end());
  link.Feed(Encode(Msg::kTouch, touch));
  EXPECT_EQ(got, (std::vector<float>{0.F, kMaxInputValue}));
  Bytes scroll{0, 1, 0};
  Bytes moved = Floats({0.25F, 0.75F, kNan, -kInf});
  scroll.insert(scroll.end(), moved.begin(), moved.end());
  link.Feed(Encode(Msg::kScroll, scroll));
  EXPECT_EQ(got, (std::vector<float>{0.25F, 0.75F, 0.F, -kMaxInputValue}));
  Bytes zoom{1};
  zoom.insert(zoom.end(), at.begin(), at.end());
  link.Feed(Encode(Msg::kZoom, zoom));
  EXPECT_EQ(got, (std::vector<float>{0.F, kMaxInputValue}));
}

TEST(InputTest, ViewerSideHeaderChecks) {
  EXPECT_TRUE(PlausibleToViewer(Type(Msg::kDisplayOptions), 5));
  EXPECT_FALSE(PlausibleToViewer(Type(Msg::kDisplayOptions), 4));
  EXPECT_TRUE(PlausibleToViewer(Type(Msg::kFrame), 6));
  EXPECT_TRUE(PlausibleToViewer(Type(Msg::kDenied), 0));
  EXPECT_FALSE(PlausibleToViewer(Type(Msg::kHello), 44));  // goes the other way
  EXPECT_TRUE(Plausible(Type(Msg::kSetDisplayOptions), 4));
  EXPECT_FALSE(Plausible(Type(Msg::kSetDisplayOptions), 3));
}

// A HELLO's screen shapes a display of the device's own, and SHARE_SIZE a
// window: as ints and pixels, a size no screen has would overflow (a width
// read as a u32 above 2^31 is negative), so neither reaches the session.
TEST(InputTest, ScreenSizesAreOnesADeviceCanHave) {
  FedLink link;
  std::vector<int> hello, share;
  link.on_hello = [&](const Hello& h) { hello = {h.w, h.h, h.dpi}; };
  link.on_share_size = [&](int w, int h) { share = {w, h}; };
  auto said_hello = [&](uint32_t w, uint32_t h, uint32_t dpi) {
    hello.clear();
    Hello sent;
    sent.w = static_cast<int>(w);
    sent.h = static_cast<int>(h);
    sent.dpi = static_cast<int>(dpi);
    link.Feed(Encode(Msg::kHello, sent.Encode()));
    return !hello.empty();
  };
  EXPECT_TRUE(said_hello(2560, 1600, 320));
  EXPECT_EQ(hello, (std::vector<int>{2560, 1600, 320}));
  EXPECT_TRUE(said_hello(16384, 16384, 16384));
  EXPECT_FALSE(said_hello(0x80000000U, 1600, 320));
  EXPECT_FALSE(said_hello(2560, 16385, 320));
  EXPECT_FALSE(said_hello(2560, 1600, 0xFFFFFFFFU));
  auto shared = [&](uint32_t w, uint32_t h) {
    share.clear();
    Bytes p;
    for (uint32_t v : {w, h, 0U}) PutU32(p, v);
    link.Feed(Encode(Msg::kShareSize, p));
    return !share.empty();
  };
  EXPECT_TRUE(shared(1080, 2400));
  EXPECT_EQ(share, (std::vector<int>{1080, 2400}));
  EXPECT_FALSE(shared(1080, 0));  // the Mac's window divides by it
  EXPECT_FALSE(shared(0xFFFFFFFFU, 2400));
  EXPECT_FALSE(shared(1080, 16385));
}

TEST(HidTest, MapsEachSystemsKeyCodes) {
  auto a = hid::ByUsage(0x04);
  ASSERT_TRUE(a.has_value());
  EXPECT_EQ(a->mac, 0x00);                            // kVK_ANSI_A
  EXPECT_EQ(a->windows, 0x1E);                        // scan code
  EXPECT_EQ(a->evdev, 30);                            // KEY_A
  EXPECT_EQ(hid::ByMac(0x37)->usage, hid::kLeftGui);  // Command
  EXPECT_EQ(hid::ByWindows(0xE04D)->usage, 0x4F);     // Right arrow
  EXPECT_EQ(hid::ByEvdev(28)->usage, 0x28);           // Enter
  EXPECT_FALSE(hid::ByUsage(0x01).has_value());       // an error code
  EXPECT_TRUE(hid::IsModifier(hid::kRightAlt));
  EXPECT_FALSE(hid::IsModifier(0x2C));
  // Every key maps back to itself from each system it exists on (the first
  // of two that share a code: non-US # is backslash's key).
  for (uint16_t usage = 0; usage < 0x100; ++usage) {
    auto k = hid::ByUsage(usage);
    if (!k || usage == 0x32) continue;
    if (k->mac != 0xFFFF && usage != 0x90) {
      EXPECT_EQ(hid::ByMac(k->mac)->usage, usage) << usage;
    }
    if (k->windows != 0) {
      EXPECT_EQ(hid::ByWindows(k->windows)->usage, usage);
    }
    EXPECT_EQ(hid::ByEvdev(k->evdev)->usage, usage) << usage;
  }
}

/// The {} placeholders in a text: a translation must keep every one.
size_t Placeholders(std::string_view s) {
  size_t n = 0;
  for (size_t at = s.find('{'); at != std::string_view::npos;
       at = s.find('{', at + 1)) {
    ++n;
  }
  return n;
}

TEST(I18nTest, TranslationsKeepTheirPlaceholders) {
  for (const Catalog& c : Catalogs()) {
    for (size_t i = 0; i < c.count; ++i) {
      const Translation& t = c.entries[i];
      EXPECT_FALSE(t.text.empty()) << c.language << ": " << t.english;
      EXPECT_EQ(Placeholders(t.text), Placeholders(t.english))
          << c.language << ": " << t.english;
      // It formats with as many values as the English takes ({} and {0}
      // can't mix, and none may point past them).
      std::string a = "a", b = "b", d = "d";
      EXPECT_NO_THROW(
          (void)std::vformat(t.text, std::make_format_args(a, b, d)))
          << c.language << ": " << t.text;
      for (size_t j = 0; j < i; ++j) {
        EXPECT_FALSE(c.entries[j].english == t.english &&
                     c.entries[j].context == t.context)
            << c.language << ": " << t.english;
      }
    }
  }
}

TEST(I18nTest, EachContextHasItsOwnTranslation) {
  for (const Catalog& c : Catalogs()) {
    SetLanguage(c.language);
    for (size_t i = 0; i < c.count; ++i) {
      const Translation& t = c.entries[i];
      EXPECT_EQ(TrC(t.context, t.english), t.text)
          << c.language << ": " << t.context << " " << t.english;
    }
    // Not another context's translation: the English.
    EXPECT_EQ(TrC("no such context", "Automatic"), "Automatic") << c.language;
  }
  SetLanguage("");
}

TEST(I18nTest, PicksTheBestLanguage) {
  EXPECT_EQ(BestCatalog({}), nullptr);
  EXPECT_EQ(BestCatalog({"en-US", "de-DE"}), nullptr);  // English first
  for (const Catalog& c : Catalogs()) {
    std::string tag(c.language);
    EXPECT_EQ(BestCatalog({tag}), &c);
    EXPECT_EQ(BestCatalog({"xx", tag}), &c);  // skips what it doesn't have
  }
  auto has = [](std::string_view code) {
    return std::ranges::any_of(
        Catalogs(), [&](const Catalog& c) { return c.language == code; });
  };
  if (has("zh-Hant")) {
    EXPECT_STREQ(BestCatalog({"zh-TW"})->language, "zh-Hant");
    EXPECT_STREQ(BestCatalog({"zh_HK.UTF-8"})->language, "zh-Hant");
  }
  if (has("zh-Hans")) {
    EXPECT_STREQ(BestCatalog({"zh-CN"})->language, "zh-Hans");
  }
  if (has("de")) {
    EXPECT_STREQ(BestCatalog({"de_AT.UTF-8"})->language, "de");
  }
  if (has("pt-BR")) {
    EXPECT_STREQ(BestCatalog({"pt-PT"})->language, "pt-BR");
  }
  // Untranslated texts show as they are.
  SetLanguage("de");
  EXPECT_EQ(Tr("No such text in any catalog"), "No such text in any catalog");
  SetLanguage("");
  EXPECT_EQ(Tr("Mode"), "Mode");
}

}  // namespace
}  // namespace spanly
