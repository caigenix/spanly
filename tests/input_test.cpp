// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Input from the device (PROTOCOL.md, "Input"): the byte layouts both apps
// write, the key table, and the menu's translations.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <format>
#include <initializer_list>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "app/i18n.hpp"
#include "core/link/link.hpp"
#include "core/protocol/hid.hpp"
#include "core/protocol/protocol.hpp"
#include "core/protocol/remote_key.hpp"
#include "tests/bytes.hpp"

namespace spanly
{
namespace
{

uint8_t Type(Msg m)
{
  return static_cast<uint8_t>(m);
}

TEST(InputTest, PenCarriesPressureTiltAndEraser)
{
  PenEvent e{PenEvent::Action::kMove,
             PenEvent::kEraser,
             0.25F,
             0.5F,
             0.75F,
             -30.F,
             45.F};
  auto p = e.Encode();
  ASSERT_EQ(p.size(), kPenLength);
  ASSERT_TRUE(Plausible(Type(Msg::kPen), p.size()));
  EXPECT_FALSE(Plausible(Type(Msg::kPen), 14));  // the old layout
  // Big-endian floats, after action and buttons: x = 0.25 is 0x3E800000.
  EXPECT_EQ(p[0], 2);  // move
  EXPECT_EQ(p[1], PenEvent::kEraser);
  EXPECT_EQ(U32At(p, 2), 0x3E800000U);
  auto back = PenEvent::Parse(p);
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back->action, PenEvent::Action::kMove);
  EXPECT_FLOAT_EQ(back->pressure, 0.75F);
  EXPECT_FLOAT_EQ(back->tilt_x, -30.F);
  EXPECT_FLOAT_EQ(back->tilt_y, 45.F);
}

TEST(InputTest, MouseAndWheel)
{
  MouseEvent m{MouseEvent::Action::kDown, MouseEvent::Button::kBack, 0.5F, 1.F};
  auto p = m.Encode();
  ASSERT_TRUE(Plausible(Type(Msg::kMouse), p.size()));
  EXPECT_EQ(p[0], 1);  // down
  EXPECT_EQ(p[1], 3);  // back
  auto back = MouseEvent::Parse(p);
  ASSERT_TRUE(back.has_value());
  EXPECT_EQ(back->action, MouseEvent::Action::kDown);
  EXPECT_EQ(back->button, MouseEvent::Button::kBack);
  EXPECT_FLOAT_EQ(back->y, 1.F);
  EXPECT_TRUE(Plausible(Type(Msg::kWheel), 16));
  EXPECT_FALSE(Plausible(Type(Msg::kWheel), 12));
}

TEST(InputTest, TouchesCarryEveryFinger)
{
  std::vector<Finger> fingers = {{3, Finger::Action::kDown, 0.1F, 0.2F},
                                 {7, Finger::Action::kMove, 0.3F, 0.4F}};
  auto p = EncodeTouches(fingers);
  ASSERT_EQ(p.size(), 21U);
  ASSERT_TRUE(Plausible(Type(Msg::kTouches), p.size()));
  EXPECT_FALSE(Plausible(Type(Msg::kTouches), 20));  // not whole fingers
  EXPECT_FALSE(Plausible(Type(Msg::kTouches), 1 + 10 * 11));  // > 10
  auto back = ParseTouches(p);
  ASSERT_EQ(back.size(), 2U);
  EXPECT_EQ(back[1].id, 7);
  EXPECT_EQ(back[1].action, Finger::Action::kMove);
  EXPECT_FLOAT_EQ(back[0].y, 0.2F);
  // A count larger than the fingers sent reads only those there.
  p[0] = 9;
  EXPECT_EQ(ParseTouches(p).size(), 2U);
}

TEST(InputTest, KeysAsHidUsagesAndText)
{
  KeyEvent k{KeyEvent::Kind::kHid, true, 0x04, {}};  // A, down
  auto p = k.Encode();
  EXPECT_EQ(ToBytes(p), (Bytes{3, 1, 0x00, 0x04}));
  auto back = KeyEvent::Parse(p);
  ASSERT_TRUE(back.has_value());
  EXPECT_TRUE(back->pressed);
  EXPECT_EQ(back->usage, 0x04);
  EXPECT_FALSE(KeyEvent::Parse(Bytes{3, 1, 0}).has_value());  // too short
  KeyEvent text{KeyEvent::Kind::kText, false, 0, "héllo"};
  auto typed = KeyEvent::Parse(text.Encode());
  ASSERT_TRUE(typed.has_value());
  EXPECT_EQ(typed->text, "héllo");
}

/// A link fed the bytes a device sent.
class FedLink : public Link
{
 public:
  void Feed(const Bytes& wire)
  {
    reader_.Push(wire);
    Drain(reader_);
  }

 private:
  Reader reader_;
};

Bytes Floats(std::initializer_list<float> values)
{
  Bytes p;
  for (float f : values)
  {
    uint32_t bits = 0;
    std::memcpy(&bits, &f, sizeof bits);
    PutU32(p, bits);
  }
  return p;
}

// Each system turns positions and deltas into whole pixels and wheel steps: a
// NaN or a huge value there overflows an integer, and a NaN kept as a wheel's
// remainder would spoil every later turn.
TEST(InputTest, InputFloatsAreFiniteAndBounded)
{
  constexpr float kNan = std::numeric_limits<float>::quiet_NaN();
  constexpr float kInf = std::numeric_limits<float>::infinity();
  Bytes mouse{0, 0};  // move, left
  Bytes xy = Floats({kNan, -kInf});
  mouse.insert(mouse.end(), xy.begin(), xy.end());
  auto m = MouseEvent::Parse(mouse);
  ASSERT_TRUE(m.has_value());
  EXPECT_EQ(m->x, 0.F);
  EXPECT_EQ(m->y, -kMaxInputValue);

  PenEvent pen{PenEvent::Action::kDown, 0, 0.5F, kInf, kNan, 1e30F, -1e30F};
  auto p = PenEvent::Parse(pen.Encode());
  ASSERT_TRUE(p.has_value());
  EXPECT_FLOAT_EQ(p->x, 0.5F);
  EXPECT_EQ(p->y, kMaxInputValue);
  EXPECT_EQ(p->pressure, 0.F);
  EXPECT_EQ(p->tilt_x, kMaxInputValue);
  EXPECT_EQ(p->tilt_y, -kMaxInputValue);

  const Finger far{1, Finger::Action::kDown, kNan, 2e9F};
  auto fingers = ParseTouches(EncodeTouches({&far, 1}));
  ASSERT_EQ(fingers.size(), 1U);
  EXPECT_EQ(fingers[0].x, 0.F);
  EXPECT_EQ(fingers[0].y, kMaxInputValue);

  FedLink link;
  std::vector<float> got;
  link.on_wheel = [&](float x, float y, float dx, float dy) {
    got = {x, y, dx, dy};
  };
  link.on_touch = [&](TouchAction, float x, float y) { got = {x, y}; };
  link.on_scroll = [&](ScrollKind, ScrollPhase, bool, float x, float y,
                       float dx, float dy) { got = {x, y, dx, dy}; };
  link.on_zoom = [&](ZoomStep, float x, float y) { got = {x, y}; };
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

/// `first`, then as many zeros as make `size` bytes.
Bytes Padded(Bytes first, size_t size)
{
  first.resize(size);
  return first;
}

// What a field with a fixed set of choices says over the network is looked at
// before it becomes an enum: a message with any other number does nothing.
TEST(InputTest, ChoicesThatDontExistAreIgnored)
{
  FedLink link;
  int heard = 0;
  size_t fingers = 0;
  link.on_touch = [&](TouchAction, float, float) { ++heard; };
  link.on_scroll = [&](ScrollKind, ScrollPhase, bool, float, float, float,
                       float) { ++heard; };
  link.on_zoom = [&](ZoomStep, float, float) { ++heard; };
  link.on_pen = [&](const PenEvent&) { ++heard; };
  link.on_mouse = [&](const MouseEvent&) { ++heard; };
  link.on_key = [&](const KeyEvent&) { ++heard; };
  link.on_touches = [&](std::span<const Finger> f) { fingers = f.size(); };
  link.on_share_status = [&](ShareState, bool) { ++heard; };
  link.on_set_mode = [&](Mode) { ++heard; };
  link.on_set_display_options = [&](Quality, int, int) { ++heard; };
  struct Case
  {
    Msg type;
    size_t length;
    Bytes known;
    Bytes unknown;
  };
  const auto cases = std::to_array<Case>({
      {Msg::kTouch, kTouchLength, {3}, {4}},
      {Msg::kScroll, kScrollLength, {1, 4}, {2, 4}},
      {Msg::kScroll, kScrollLength, {0, 2}, {0, 3}},
      {Msg::kScroll, kScrollLength, {0, 1}, {0, 0}},
      {Msg::kZoom, kZoomLength, {0xFF}, {0}},  // -1: out
      {Msg::kPen, kPenLength, {4}, {5}},
      {Msg::kMouse, kMouseLength, {2, 4}, {3, 4}},
      {Msg::kMouse, kMouseLength, {0, 0}, {0, 5}},
      {Msg::kKey, 2, {0}, {4}},
      {Msg::kShareStatus, kShareStatusLength, {2}, {3}},
      {Msg::kSetMode, 1, {1}, {2}},
      {Msg::kSetDisplayOptions, kSetDisplayOptionsLength, {2}, {0xFF}},
  });
  for (const Case& c : cases)
  {
    heard = 0;
    link.Feed(Encode(c.type, Padded(c.unknown, c.length)));
    EXPECT_EQ(heard, 0) << int{Type(c.type)};
    link.Feed(Encode(c.type, Padded(c.known, c.length)));
    EXPECT_EQ(heard, 1) << int{Type(c.type)};
  }
  // Of several fingers, only the one it says nothing known about is left out.
  auto p = EncodeTouches(std::vector<Finger>{{.id = 1}, {.id = 2}});
  p[2] = 4;  // the first finger's action
  link.Feed(Encode(Msg::kTouches, p));
  EXPECT_EQ(fingers, 1U);
}

// Both apps go by these numbers (PROTOCOL.md).
TEST(InputTest, ChoicesKeepTheirNumbers)
{
  Bytes sent;
  auto say = [&sent](auto... choices) {
    FixedBytes<8> p;
    (p.U8(choices), ...);
    sent = ToBytes(p);
  };
  say(TouchAction::kDown, TouchAction::kMove, TouchAction::kUp,
      TouchAction::kLongPress);
  EXPECT_EQ(sent, (Bytes{0, 1, 2, 3}));
  say(ScrollKind::kFingers, ScrollKind::kMomentum);
  EXPECT_EQ(sent, (Bytes{0, 1}));
  say(ScrollPhase::kBegan, ScrollPhase::kChanged, ScrollPhase::kEnded);
  EXPECT_EQ(sent, (Bytes{1, 2, 4}));
  say(ZoomStep::kIn, ZoomStep::kOut);
  EXPECT_EQ(sent, (Bytes{1, 0xFF}));
  using Pen = PenEvent::Action;
  say(Pen::kHover, Pen::kDown, Pen::kMove, Pen::kUp, Pen::kOut);
  EXPECT_EQ(sent, (Bytes{0, 1, 2, 3, 4}));
  using Mouse = MouseEvent::Action;
  say(Mouse::kMove, Mouse::kDown, Mouse::kUp);
  EXPECT_EQ(sent, (Bytes{0, 1, 2}));
  using Button = MouseEvent::Button;
  say(Button::kLeft, Button::kRight, Button::kMiddle, Button::kBack,
      Button::kForward);
  EXPECT_EQ(sent, (Bytes{0, 1, 2, 3, 4}));
  using Touch = Finger::Action;
  say(Touch::kDown, Touch::kMove, Touch::kUp, Touch::kCancel);
  EXPECT_EQ(sent, (Bytes{0, 1, 2, 3}));
  using Kind = KeyEvent::Kind;
  say(Kind::kText, Kind::kAndroidKey, Kind::kGlobal, Kind::kHid);
  EXPECT_EQ(sent, (Bytes{0, 1, 2, 3}));
  using Global = remote_key::Action;
  say(Global::kBack, Global::kHome, Global::kRecents);
  EXPECT_EQ(sent, (Bytes{1, 2, 3}));
  say(ShareState::kStopped, ShareState::kOn, ShareState::kDeclined);
  EXPECT_EQ(sent, (Bytes{0, 1, 2}));
  say(Mode::kExtend, Mode::kMirror);
  EXPECT_EQ(sent, (Bytes{0, 1}));
  say(Quality::kAuto, Quality::kRetina, Quality::kStandard);
  EXPECT_EQ(sent, (Bytes{0, 1, 2}));
}

TEST(InputTest, ViewerSideHeaderChecks)
{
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
TEST(InputTest, ScreenSizesAreOnesADeviceCanHave)
{
  FedLink link;
  std::vector<std::vector<int>> hellos;
  std::vector<std::vector<int>> shares;
  link.on_hello = [&](const Hello& h) { hellos.push_back({h.w, h.h, h.dpi}); };
  link.on_share_size = [&](int w, int h) { shares.push_back({w, h}); };
  auto say_hello = [&](uint32_t w, uint32_t h, uint32_t dpi) {
    Hello sent;
    sent.w = static_cast<int>(w);
    sent.h = static_cast<int>(h);
    sent.dpi = static_cast<int>(dpi);
    link.Feed(Encode(Msg::kHello, sent.Encode()));
  };
  say_hello(2560, 1600, 320);
  say_hello(0x80000000U, 1600, 320);
  say_hello(2560, 16385, 320);
  say_hello(2560, 1600, 0xFFFFFFFFU);
  say_hello(16384, 16384, 16384);
  EXPECT_EQ(hellos, (std::vector<std::vector<int>>{{2560, 1600, 320},
                                                   {16384, 16384, 16384}}));
  auto share = [&](uint32_t w, uint32_t h) {
    Bytes p;
    for (uint32_t v : {w, h, 0U})
    {
      PutU32(p, v);
    }
    link.Feed(Encode(Msg::kShareSize, p));
  };
  share(1080, 2400);
  share(1080, 0);  // the Mac's window divides by it
  share(0xFFFFFFFFU, 2400);
  share(1080, 16385);
  EXPECT_EQ(shares, (std::vector<std::vector<int>>{{1080, 2400}}));
}

TEST(HidTest, MapsEachSystemsKeyCodes)
{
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
  for (uint16_t usage = 0; usage < 0x100; ++usage)
  {
    auto k = hid::ByUsage(usage);
    if (!k || usage == 0x32)
    {
      continue;
    }
    if (k->mac != 0xFFFF && usage != 0x90)
    {
      EXPECT_EQ(hid::ByMac(k->mac)->usage, usage) << usage;
    }
    if (k->windows != 0)
    {
      EXPECT_EQ(hid::ByWindows(k->windows)->usage, usage);
    }
    EXPECT_EQ(hid::ByEvdev(k->evdev)->usage, usage) << usage;
  }
}

/// The {} placeholders in a text: a translation must keep every one.
size_t Placeholders(std::string_view s)
{
  size_t n = 0;
  for (size_t at = s.find('{'); at != std::string_view::npos;
       at = s.find('{', at + 1))
  {
    ++n;
  }
  return n;
}

TEST(I18nTest, TranslationsKeepTheirPlaceholders)
{
  for (const Catalog& c : Catalogs())
  {
    for (size_t i = 0; i < c.count; ++i)
    {
      const Translation& t = c.entries[i];
      EXPECT_FALSE(t.text.empty()) << c.language << ": " << t.english;
      EXPECT_EQ(Placeholders(t.text), Placeholders(t.english))
          << c.language << ": " << t.english;
      // It formats with as many values as the English takes ({} and {0}
      // can't mix, and none may point past them).
      std::string a = "a";
      std::string b = "b";
      std::string d = "d";
      EXPECT_NO_THROW(
          (void)std::vformat(t.text, std::make_format_args(a, b, d)))
          << c.language << ": " << t.text;
      for (size_t j = 0; j < i; ++j)
      {
        EXPECT_FALSE(c.entries[j].english == t.english &&
                     c.entries[j].context == t.context)
            << c.language << ": " << t.english;
      }
    }
  }
}

TEST(I18nTest, EachContextHasItsOwnTranslation)
{
  for (const Catalog& c : Catalogs())
  {
    const Language language(&c);
    for (size_t i = 0; i < c.count; ++i)
    {
      const Translation& t = c.entries[i];
      EXPECT_EQ(language.TrC(t.context, t.english), t.text)
          << c.language << ": " << t.context << " " << t.english;
    }
    // Not another context's translation: the English.
    EXPECT_EQ(language.TrC("no such context", "Automatic"), "Automatic")
        << c.language;
  }
}

TEST(I18nTest, PicksTheBestLanguage)
{
  EXPECT_EQ(BestCatalog({}), nullptr);
  EXPECT_EQ(BestCatalog({"en-US", "de-DE"}), nullptr);  // English first
  for (const Catalog& c : Catalogs())
  {
    std::string tag(c.language);
    EXPECT_EQ(BestCatalog({tag}), &c);
    EXPECT_EQ(BestCatalog({"xx", tag}), &c);  // skips what it doesn't have
  }
  auto has = [](std::string_view code) {
    return std::ranges::any_of(
        Catalogs(), [&](const Catalog& c) { return c.language == code; });
  };
  if (has("zh-Hant"))
  {
    EXPECT_STREQ(BestCatalog({"zh-TW"})->language, "zh-Hant");
    EXPECT_STREQ(BestCatalog({"zh_HK.UTF-8"})->language, "zh-Hant");
  }
  if (has("zh-Hans"))
  {
    EXPECT_STREQ(BestCatalog({"zh-CN"})->language, "zh-Hans");
  }
  if (has("de"))
  {
    EXPECT_STREQ(BestCatalog({"de_AT.UTF-8"})->language, "de");
  }
  if (has("pt-BR"))
  {
    EXPECT_STREQ(BestCatalog({"pt-PT"})->language, "pt-BR");
  }
  // Untranslated texts show as they are.
  const Language german(BestCatalog({"de"}));
  EXPECT_EQ(german.Tr("No such text in any catalog"),
            "No such text in any catalog");
  EXPECT_EQ(Language().Tr("Mode"), "Mode");
}

}  // namespace
}  // namespace spanly
