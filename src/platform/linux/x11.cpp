// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/linux/x11.hpp"

#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
#include <X11/extensions/Xrandr.h>
#include <X11/keysym.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <format>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "core/env.hpp"
#include "core/log.hpp"

namespace spanly::platform::x11
{

namespace
{

constexpr uint32_t kId = 1;   // the one X11 display: the main monitor
constexpr int kEvdevToX = 8;  // an X key code is the evdev code plus 8
/// A swipe's pixels per wheel click, as on Windows (2 wheel units a pixel, 120
/// a notch): X has whole clicks only.
constexpr double kPixelsPerClick = 60;
/// Keys without symbols kept for characters the layout can't type.
constexpr size_t kSpareKeys = 10;

// X's buttons, in the order of screen::kMouseButtons; the wheel is buttons too,
// a click a notch.
constexpr std::array kButtons = {1U, 3U, 2U, 8U, 9U};
constexpr unsigned kWheelUp = 4;
constexpr unsigned kWheelDown = 5;
constexpr unsigned kWheelLeft = 6;
constexpr unsigned kWheelRight = 7;

/// X's button for one of evdev's; 0 for others.
unsigned XButton(int evdev_code)
{
  const auto* it = std::ranges::find(screen::kMouseButtons, evdev_code);
  if (it == std::end(screen::kMouseButtons))
  {
    return 0;
  }
  return kButtons[std::distance(std::begin(screen::kMouseButtons), it)];
}

/// A key that types a character: its code, and the Shift key to hold with it
/// (0: none).
struct Typed
{
  unsigned code = 0;
  unsigned shift = 0;
};

/// The key with `keysym` on its first or second level in `group`, and that
/// level. `lock` says whether Caps Lock also picks the level (a letter's key).
struct Found
{
  unsigned code = 0;
  int level = 0;
  bool lock = false;
};

std::optional<Found> FindKey(XkbDescPtr xkb, int group, KeySym keysym)
{
  const int first = xkb->min_key_code;
  const int last = xkb->max_key_code;
  for (int code = first; code <= last; ++code)
  {
    int groups = XkbKeyNumGroups(xkb, code);
    if (groups == 0)
    {
      continue;
    }
    int g = group % groups;  // XKB's default for groups a key lacks: wrap
    int levels = std::min<int>(XkbKeyGroupWidth(xkb, code, g), 2);
    for (int level = 0; level < levels; ++level)
    {
      if (XkbKeySymEntry(xkb, code, level, g) == keysym)
      {
        bool lock = (XkbKeyKeyType(xkb, code, g)->mods.mask & LockMask) != 0;
        return Found{static_cast<unsigned>(code), level, lock};
      }
    }
  }
  return std::nullopt;
}

struct Area
{
  int x = 0;
  int y = 0;
  int w = 0;
  int h = 0;
  bool operator==(const Area&) const = default;
};

class X11Session : public screen::Session
{
 public:
  /// Takes `display`.
  X11Session(Display* display, std::shared_ptr<screen::Screens> screens)
      : screens_(std::move(screens)), display_(display)
  {
    XDisplayKeycodes(display_, &min_key_, &max_key_);
    constexpr int kMonitorsSince = 5;  // RandR 1.5
    int event = 0;
    int error = 0;
    int major = 0;
    int minor = 0;
    randr_monitors_ = XRRQueryExtension(display_, &event, &error) != 0 &&
                      XRRQueryVersion(display_, &major, &minor) != 0 &&
                      (major > 1 || (major == 1 && minor >= kMonitorsSince));
    major = XkbMajorVersion;
    minor = XkbMinorVersion;
    if (XkbUseExtension(display_, &major, &minor) == 0)
    {
      return;
    }
    if (XkbDescPtr xkb =
            XkbGetMap(display_, XkbAllClientInfoMask, XkbUseCoreKbd))
    {
      const int first = xkb->min_key_code;
      const int last = xkb->max_key_code;
      for (int code = last; code >= first && spare_.size() < kSpareKeys; --code)
      {
        if (XkbKeyNumGroups(xkb, code) == 0)
        {
          spare_.push_back(static_cast<unsigned>(code));
        }
      }
      XkbFreeKeyboard(xkb, 0, True);
    }
  }

  ~X11Session() override
  {
    screens_->Remove(*this);
    // The spare keys get no symbols again.
    KeySym none = NoSymbol;
    for (unsigned code : bound_)
    {
      XChangeKeyboardMapping(display_, static_cast<int>(code), 1, &none, 1);
    }
    XCloseDisplay(display_);  // flushes
  }

  X11Session(const X11Session&) = delete;
  X11Session& operator=(const X11Session&) = delete;

  uint32_t Id() const override { return kId; }
  int Width() const override { return area_.w; }
  int Height() const override { return area_.h; }
  Rect Bounds() const override
  {
    return {static_cast<double>(area_.x), static_cast<double>(area_.y),
            static_cast<double>(area_.w), static_cast<double>(area_.h)};
  }

  std::optional<Point> CursorPosition() const override
  {
    Window root = 0;
    Window child = 0;
    int x = 0;
    int y = 0;
    int window_x = 0;
    int window_y = 0;
    unsigned mask = 0;
    if (XQueryPointer(display_, XDefaultRootWindow(display_), &root, &child, &x,
                      &y, &window_x, &window_y, &mask) == 0)
    {
      return std::nullopt;  // on another X screen
    }
    return Point{static_cast<double>(x), static_cast<double>(y)};
  }

  /// The primary monitor, else the first; the whole screen without RandR 1.5.
  void Update() override
  {
    int screen = XDefaultScreen(display_);
    Area area{0, 0, XDisplayWidth(display_, screen),
              XDisplayHeight(display_, screen)};
    std::string name = "the whole screen";
    int count = 0;
    XRRMonitorInfo* monitors =
        randr_monitors_ ? XRRGetMonitors(display_, XDefaultRootWindow(display_),
                                         True, &count)
                        : nullptr;
    if (monitors && count > 0)
    {
      std::span all(monitors, static_cast<size_t>(count));
      auto main = std::ranges::find_if(
          all, [](const XRRMonitorInfo& m) { return m.primary != 0; });
      if (main == all.end())
      {
        main = all.begin();
      }
      area = {main->x, main->y, main->width, main->height};
      if (char* atom =
              main->name != None ? XGetAtomName(display_, main->name) : nullptr)
      {
        name = atom;
        XFree(atom);
      }
    }
    if (monitors)
    {
      XRRFreeMonitors(monitors);
    }
    if (area != area_)
    {
      Log("X11: mirroring {}, {}x{} at {},{}", name, area.w, area.h, area.x,
          area.y);
    }
    area_ = area;
  }

  /// Without XDamage: one copy of the whole monitor a frame costs less than
  /// many small ones.
  std::string Source(int fps) const override
  {
    return std::format(
        "ximagesrc name=src use-damage=false startx={} starty={} endx={} "
        "endy={} ! video/x-raw,framerate={}/1",
        area_.x, area_.y, area_.x + area_.w - 1, area_.y + area_.h - 1, fps);
  }
  const char* SourcePackage() const override
  {
    return "gstreamer1.0-plugins-good";
  }

  void PointerTo(double x, double y) override
  {
    auto at = [](double v, int size) {
      return std::clamp(static_cast<int>(std::lround(v)), 0,
                        std::max(size - 1, 0));
    };
    XTestFakeMotionEvent(display_, XDefaultScreen(display_),
                         area_.x + at(x, area_.w), area_.y + at(y, area_.h),
                         CurrentTime);
    XFlush(display_);
  }

  void Button(int evdev_code, bool pressed) override
  {
    unsigned button = XButton(evdev_code);
    if (button == 0)
    {
      return;
    }
    XTestFakeButtonEvent(display_, button, pressed ? True : False, CurrentTime);
    XFlush(display_);
  }

  /// Fractions add up to clicks.
  void Wheel(double dx, double dy) override
  {
    wheel_y_ += dy;
    wheel_x_ += dx;
    Clicks(wheel_y_, kWheelUp, kWheelDown);
    Clicks(wheel_x_, kWheelLeft, kWheelRight);
    XFlush(display_);
  }

  void Swipe(double dx, double dy) override
  {
    Wheel(dx / kPixelsPerClick, dy / kPixelsPerClick);
  }

  void SendKey(int evdev_code, bool pressed) override
  {
    int code = evdev_code + kEvdevToX;
    if (code < min_key_ || code > max_key_)
    {
      return;
    }
    XTestFakeKeyEvent(display_, static_cast<unsigned>(code),
                      pressed ? True : False, CurrentTime);
    XFlush(display_);
  }

  /// The key that types it in the layout in use (with Shift on its second
  /// level), else a spare key given that character. Released as pressed.
  void SendKeysym(int keysym, bool pressed) override
  {
    if (!pressed)
    {
      auto it = held_.find(keysym);
      if (it == held_.end())
      {
        return;
      }
      Typed key = it->second;
      held_.erase(it);
      XTestFakeKeyEvent(display_, key.code, False, CurrentTime);
      if (key.shift != 0)
      {
        XTestFakeKeyEvent(display_, key.shift, False, CurrentTime);
      }
      XFlush(display_);
      return;
    }
    auto key = Type(static_cast<KeySym>(keysym));
    if (!key)
    {
      Log("X11: no key types keysym 0x{:x}", keysym);
      return;
    }
    if (key->shift != 0)
    {
      XTestFakeKeyEvent(display_, key->shift, True, CurrentTime);
    }
    XTestFakeKeyEvent(display_, key->code, True, CurrentTime);
    XFlush(display_);
    held_[keysym] = *key;
  }

 private:
  /// The whole clicks in `rest`, on `back` (negative) or `forward`; the
  /// fraction stays for next time.
  void Clicks(double& rest, unsigned back, unsigned forward)
  {
    auto n = static_cast<int>(std::trunc(rest));
    rest -= n;
    unsigned button = n < 0 ? back : forward;
    for (int i = 0; i < std::abs(n); ++i)
    {
      XTestFakeButtonEvent(display_, button, True, CurrentTime);
      XTestFakeButtonEvent(display_, button, False, CurrentTime);
    }
  }

  /// Read fresh each time: the layout (and its group) may have changed.
  std::optional<Typed> Type(KeySym keysym)
  {
    XkbDescPtr xkb = XkbGetMap(display_, XkbAllClientInfoMask, XkbUseCoreKbd);
    if (!xkb)
    {
      return std::nullopt;
    }
    XkbStateRec state{};
    XkbGetState(display_, XkbUseCoreKbd, &state);
    std::optional<Typed> typed;
    if (auto found = FindKey(xkb, state.group, keysym))
    {
      bool shift = found->level == 1;
      // Caps Lock turns a letter's levels around: Shift gives the small one.
      KeySym lower = 0;
      KeySym upper = 0;
      XConvertCase(keysym, &lower, &upper);
      if (found->lock && (state.locked_mods & LockMask) != 0 && lower != upper)
      {
        shift = !shift;
      }
      auto shift_key = FindKey(xkb, state.group, XK_Shift_L);
      if (!shift)
      {
        typed = Typed{found->code, 0};
      }
      else if (shift_key)
      {
        typed = Typed{found->code, shift_key->code};
      }
    }
    XkbFreeKeyboard(xkb, 0, True);
    if (!typed)
    {
      if (unsigned code = Bind(keysym))
      {
        typed = Typed{code, 0};
      }
    }
    return typed;
  }

  /// Gives the next spare key, in turn, `keysym`: so a character just typed
  /// keeps its key until apps have read it. 0 if there is none.
  unsigned Bind(KeySym keysym)
  {
    if (spare_.empty())
    {
      return 0;
    }
    unsigned code = spare_[next_spare_++ % spare_.size()];
    std::array<KeySym, 2> syms{keysym, keysym};  // with or without Shift
    XChangeKeyboardMapping(display_, static_cast<int>(code),
                           static_cast<int>(syms.size()), syms.data(), 1);
    XSync(display_, False);  // the new mapping is out before the key
    bound_.insert(code);
    return code;
  }

  const std::shared_ptr<screen::Screens> screens_;
  Display* display_;
  Area area_;
  bool randr_monitors_ = false;  // RandR 1.5, which lists monitors
  // set by XDisplayKeycodes
  int min_key_ = 0;
  int max_key_ = 0;
  // fractions of a click not yet sent
  double wheel_x_ = 0;
  double wheel_y_ = 0;
  std::vector<unsigned> spare_;  // keys with no symbols, from the top
  size_t next_spare_ = 0;
  std::set<unsigned> bound_;   // spare keys given a symbol
  std::map<int, Typed> held_;  // characters' keys down, by keysym
};

}  // namespace

std::unique_ptr<screen::Session> OpenMain(
    const std::shared_ptr<screen::Screens>& screens)
{
  Display* display = XOpenDisplay(nullptr);
  if (!display)
  {
    Log("X11: could not open the display {}", Env("DISPLAY").value_or("?"));
    return nullptr;
  }
  int event = 0;
  int error = 0;
  int major = 0;
  int minor = 0;
  if (XTestQueryExtension(display, &event, &error, &major, &minor) == 0)
  {
    Log("X11: the X server has no XTEST extension, which input needs");
    XCloseDisplay(display);
    return nullptr;
  }
  auto s = std::make_unique<X11Session>(display, screens);
  s->Update();
  screens->Add(*s);
  return s;
}

}  // namespace spanly::platform::x11
