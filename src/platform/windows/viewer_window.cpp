// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on Windows showing another computer's screen (this computer is the
// viewer): H.264 decoded by Media Foundation on a worker thread and drawn
// letterboxed, full screen as a borderless window covering its monitor by
// default, and this PC's mouse and keyboard sent to the other computer as
// they are (keys by scan code, so by their place on the keyboard: the other
// computer applies its own layout). The Windows key and Alt+Tab stay with
// Windows.
#include <mfapi.h>
#include <windowsx.h>  // GET_X_LPARAM

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/protocol/hid.hpp"
#include "platform/platform.hpp"
#include "platform/viewer.hpp"
#include "platform/windows/h264_decoder.hpp"
#include "platform/windows/picture_queue.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

namespace
{

constexpr const wchar_t* kClass = L"SpanlyViewer";
constexpr UINT kScanF = 0x21;  // F's scan code, for the full-screen chord
// Where a key message's lParam has the scan code; and how hid.hpp's table has
// that of an extended key.
constexpr unsigned kScanShift = 16;
constexpr LPARAM kScanMask = 0xFF;
constexpr unsigned kExtendedScan = 0xE000;

constexpr int kFirstWidth = 1280;
constexpr int kFirstHeight = 800;
constexpr double kScreenShare = 0.8;  // of the work area
constexpr WORD kBitsPerPixel = 32;

/// MOUSE's button for a button message.
MouseEvent::Button ButtonOf(UINT msg)
{
  if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP)
  {
    return MouseEvent::Button::kLeft;
  }
  if (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP)
  {
    return MouseEvent::Button::kRight;
  }
  return MouseEvent::Button::kMiddle;
}

class WinViewerWindow : public ViewerWindow
{
 public:
  WinViewerWindow(const std::string& title, Input input)
      : input_(std::move(input))
  {
    // Windows keeps the class until the process ends: for a later window,
    // registering it again just fails.
    WNDCLASSW c{};
    c.lpfnWndProc = Proc;
    c.hInstance = GetModuleHandleW(nullptr);
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    c.hIcon = win::AppIcon(false);
    c.lpszClassName = kClass;
    RegisterClassW(&c);
    hwnd_ = CreateWindowExW(0, kClass, win::Wide(title).c_str(),
                            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                            kFirstWidth, kFirstHeight, nullptr, nullptr,
                            GetModuleHandleW(nullptr), this);
    monitor_ = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY);
    decoder_ = std::thread([this] { DecodeLoop(); });
  }

  ~WinViewerWindow() override
  {
    *alive_ = false;
    pictures_.Stop();
    decoder_.join();
    if (hwnd_)
    {
      // No more callbacks into this object.
      SetWindowLongPtrW(hwnd_, GWLP_USERDATA, 0);
      DestroyWindow(hwnd_);
    }
  }

  WinViewerWindow(const WinViewerWindow&) = delete;
  WinViewerWindow& operator=(const WinViewerWindow&) = delete;

  void Show(bool full_screen) override
  {
    ShowWindow(hwnd_, SW_SHOW);
    SetFullScreen(full_screen);
    SetForegroundWindow(hwnd_);
    SetFocus(hwnd_);
  }

  void SetFullScreen(bool on) override
  {
    if (on == full_)
    {
      return;
    }
    if (on)
    {
      placement_.length = sizeof placement_;
      GetWindowPlacement(hwnd_, &placement_);
      MONITORINFO mi{sizeof mi, {}, {}, 0};
      GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &mi);
      SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_POPUP | WS_VISIBLE);
      SetWindowPos(hwnd_, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                   mi.rcMonitor.right - mi.rcMonitor.left,
                   mi.rcMonitor.bottom - mi.rcMonitor.top,
                   SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    }
    else
    {
      SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
      SetWindowPlacement(hwnd_, &placement_);
      SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                   SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER |
                       SWP_FRAMECHANGED);
    }
    full_ = on;
  }

  bool FullScreen() const override { return full_; }

  void SetTitle(const std::string& title) override
  {
    SetWindowTextW(hwnd_, win::Wide(title).c_str());
  }

  /// The monitor in its real pixels (Spanly is per-monitor DPI aware), its
  /// scaling as the DPI, and its refresh rate.
  ScreenInfo Screen() const override
  {
    ScreenInfo info;
    MONITORINFOEXW mi{};
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY),
                         &mi))
    {
      return info;
    }
    info.width = mi.rcMonitor.right - mi.rcMonitor.left;
    info.height = mi.rcMonitor.bottom - mi.rcMonitor.top;
    DEVMODEW mode{};
    mode.dmSize = sizeof mode;
    if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &mode))
    {
      info.width = static_cast<int>(mode.dmPelsWidth);
      info.height = static_cast<int>(mode.dmPelsHeight);
      if (mode.dmDisplayFrequency > 1)
      {
        info.refresh = static_cast<int>(mode.dmDisplayFrequency);
      }
    }
    info.dpi = static_cast<int>(GetDpiForWindow(hwnd_));
    return info;
  }

  void SetVideo(int width, int height, bool) override
  {
    if (width <= 0 || height <= 0)
    {
      return;
    }
    video_w_ = width;
    video_h_ = height;
    pictures_.Reset();
    auto alive = alive_;
    RunOnMain([this, alive, width, height] {
      if (!*alive || full_)
      {
        return;
      }
      // Shaped like the other computer's display.
      MONITORINFO mi{sizeof mi, {}, {}, 0};
      GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY), &mi);
      double s =
          std::min((mi.rcWork.right - mi.rcWork.left) * kScreenShare / width,
                   (mi.rcWork.bottom - mi.rcWork.top) * kScreenShare / height);
      RECT r{0, 0, static_cast<LONG>(width * s), static_cast<LONG>(height * s)};
      AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0,
                               GetDpiForWindow(hwnd_));
      SetWindowPos(hwnd_, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
                   SWP_NOMOVE | SWP_NOZORDER);
    });
  }

  void Config(ByteView annex_b) override { pictures_.Config(annex_b); }
  void ShowFrame(ByteView annex_b, uint32_t frame_id) override
  {
    pictures_.Push(annex_b, frame_id);
  }

  void Clear() override
  {
    {
      std::scoped_lock l(picture_);
      pixels_.clear();
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
  }

 private:
  void DecodeLoop()
  {
    win::ComScope com;
    MFStartup(MF_VERSION, MFSTARTUP_LITE);
    {
      std::unique_ptr<win::H264Decoder> decoder;
      bool failed = false;
      win::PictureQueue::Unit unit;
      for (;;)
      {
        bool reset = false;
        if (!pictures_.Pop(unit, reset))
        {
          break;
        }
        if (reset)
        {
          decoder.reset();
          failed = false;
        }
        if (!decoder && !failed)
        {
          decoder = std::make_unique<win::H264Decoder>();
          if (!decoder->Open())
          {
            Log("viewer: no H.264 decoder (Media Foundation)");
            decoder.reset();
            failed = true;
          }
        }
        if (decoder)
        {
          decoder->Decode(unit.au,
                          [this](std::vector<uint32_t>& bgra, int w, int h) {
                            {
                              std::scoped_lock l(picture_);
                              std::swap(pixels_, bgra);
                              pixels_w_ = w;
                              pixels_h_ = h;
                            }
                            InvalidateRect(hwnd_, nullptr, FALSE);
                          });
        }
        // Acknowledged once decoded (or dropped): the other computer keeps
        // only a few frames in flight, so a slow decoder slows it down.
        if (input_.shown)
        {
          input_.shown(unit.id);
        }
      }
    }
    MFShutdown();
  }

  /// The letterboxed picture in the client area.
  RECT VideoRect() const
  {
    RECT c{};
    GetClientRect(hwnd_, &c);
    int vw = video_w_;
    int vh = video_h_;
    double scale = std::min(static_cast<double>(c.right) / vw,
                            static_cast<double>(c.bottom) / vh);
    auto w = static_cast<LONG>(vw * scale);
    auto h = static_cast<LONG>(vh * scale);
    LONG x = (c.right - w) / 2;
    LONG y = (c.bottom - h) / 2;
    return {x, y, x + w, y + h};
  }

  std::pair<float, float> Position(POINT p) const
  {
    RECT r = VideoRect();
    if (r.right <= r.left || r.bottom <= r.top)
    {
      return {0.0F, 0.0F};
    }
    auto x = static_cast<float>(static_cast<double>(p.x - r.left) /
                                (r.right - r.left));
    auto y = static_cast<float>(static_cast<double>(p.y - r.top) /
                                (r.bottom - r.top));
    return {std::clamp(x, 0.0F, 1.0F), std::clamp(y, 0.0F, 1.0F)};
  }

  void Mouse(MouseEvent::Action action, MouseEvent::Button button,
             LPARAM l) const
  {
    if (!input_.mouse)
    {
      return;
    }
    auto [x, y] = Position({GET_X_LPARAM(l), GET_Y_LPARAM(l)});
    input_.mouse(action, button, x, y);
  }

  void Wheel(bool horizontal, WPARAM w, LPARAM l) const
  {
    if (!input_.wheel)
    {
      return;
    }
    POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};  // screen coordinates
    ScreenToClient(hwnd_, &p);
    auto [x, y] = Position(p);
    // Forward and tilting right are positive here as on the wire.
    float notches = static_cast<float>(GET_WHEEL_DELTA_WPARAM(w)) / WHEEL_DELTA;
    input_.wheel(x, y, horizontal ? notches : 0, horizontal ? 0 : notches);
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

  /// WM_KEYDOWN and friends.
  void KeyMessage(bool pressed, LPARAM l)
  {
    auto scan = static_cast<uint16_t>((l >> kScanShift) & kScanMask);
    if (HIWORD(l) & KF_EXTENDED)
    {
      scan = static_cast<uint16_t>(scan | kExtendedScan);
    }
    if (pressed && scan == kScanF && GetKeyState(VK_CONTROL) < 0 &&
        GetKeyState(VK_MENU) < 0 && GetKeyState(VK_SHIFT) < 0)
    {
      if (input_.toggle_full_screen)
      {
        input_.toggle_full_screen();
      }
      return;
    }
    if (auto key = hid::ByWindows(scan))
    {
      Key(pressed, key->usage);
    }
  }

  void ReleaseAll()
  {
    held_.ForEach([this](uint16_t usage) { Key(false, usage); });
  }

  void Paint()
  {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd_, &ps);
    RECT c{};
    GetClientRect(hwnd_, &c);
    RECT v = VideoRect();
    auto black = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    const auto bars =
        std::to_array<RECT>({{0, 0, c.right, v.top},
                             {0, v.bottom, c.right, c.bottom},
                             {0, v.top, v.left, v.bottom},
                             {v.right, v.top, c.right, v.bottom}});
    for (const RECT& b : bars)
    {
      FillRect(dc, &b, black);
    }
    std::scoped_lock l(picture_);
    if (pixels_.empty())
    {
      FillRect(dc, &v, black);
    }
    else
    {
      BITMAPINFO bi{};
      bi.bmiHeader.biSize = sizeof bi.bmiHeader;
      bi.bmiHeader.biWidth = pixels_w_;
      bi.bmiHeader.biHeight = -pixels_h_;  // top-down
      bi.bmiHeader.biPlanes = 1;
      bi.bmiHeader.biBitCount = kBitsPerPixel;
      bi.bmiHeader.biCompression = BI_RGB;
      SetStretchBltMode(dc, HALFTONE);
      StretchDIBits(dc, v.left, v.top, v.right - v.left, v.bottom - v.top, 0, 0,
                    pixels_w_, pixels_h_, pixels_.data(), &bi, DIB_RGB_COLORS,
                    SRCCOPY);
    }
    EndPaint(hwnd_, &ps);
  }

  /// Moved to another monitor: the other computer may want to reshape.
  void Moved()
  {
    HMONITOR now = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY);
    if (now == monitor_)
    {
      return;
    }
    monitor_ = now;
    if (input_.screen_changed)
    {
      input_.screen_changed();
    }
  }

  static LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM w, LPARAM l)
  {
    if (msg == WM_NCCREATE)
    {
      auto* cs = reinterpret_cast<CREATESTRUCTW*>(l);
      SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                        reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* self = reinterpret_cast<WinViewerWindow*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self)
    {
      return DefWindowProcW(hwnd, msg, w, l);
    }
    switch (msg)
    {
      case WM_PAINT:
        self->Paint();
        return 0;
      case WM_ERASEBKGND:
        return 1;  // Paint() covers everything
      case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
      case WM_MOVE:
      case WM_DISPLAYCHANGE:
        self->Moved();
        break;
      case WM_SETCURSOR:
        // The other computer's own cursor is in the picture: none of ours.
        if (LOWORD(l) == HTCLIENT)
        {
          SetCursor(nullptr);
          return TRUE;
        }
        break;
      case WM_MOUSEMOVE:
        self->Mouse(MouseEvent::Action::kMove, MouseEvent::Button::kLeft, l);
        return 0;
      case WM_LBUTTONDOWN:
      case WM_RBUTTONDOWN:
      case WM_MBUTTONDOWN:
        SetCapture(hwnd);
        self->Mouse(MouseEvent::Action::kDown, ButtonOf(msg), l);
        return 0;
      case WM_LBUTTONUP:
      case WM_RBUTTONUP:
      case WM_MBUTTONUP:
        ReleaseCapture();
        self->Mouse(MouseEvent::Action::kUp, ButtonOf(msg), l);
        return 0;
      case WM_XBUTTONDOWN:
      case WM_XBUTTONUP:
        self->Mouse(msg == WM_XBUTTONDOWN ? MouseEvent::Action::kDown
                                          : MouseEvent::Action::kUp,
                    GET_XBUTTON_WPARAM(w) == XBUTTON1
                        ? MouseEvent::Button::kBack
                        : MouseEvent::Button::kForward,
                    l);
        return TRUE;
      case WM_MOUSEWHEEL:
      case WM_MOUSEHWHEEL:
        self->Wheel(msg == WM_MOUSEHWHEEL, w, l);
        return 0;
      // Alt and F10 too (WM_SYS*): they are the other computer's, not this
      // window's menu; Alt+F4 included.
      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
        self->KeyMessage(true, l);
        return 0;
      case WM_KEYUP:
      case WM_SYSKEYUP:
        self->KeyMessage(false, l);
        return 0;
      case WM_SYSCHAR:
        return 0;  // no beep for Alt+key
      case WM_KILLFOCUS:
        self->ReleaseAll();
        return 0;
      case WM_CLOSE:
        self->ReleaseAll();
        ShowWindow(hwnd, SW_HIDE);
        if (self->input_.closed)
        {
          self->input_.closed();
        }
        return 0;  // destroyed with this object
      default:
        break;
    }
    return DefWindowProcW(hwnd, msg, w, l);
  }

  Input input_;
  HWND hwnd_ = nullptr;
  HMONITOR monitor_ = nullptr;
  bool full_ = false;
  WINDOWPLACEMENT placement_{};
  hid::KeySet held_;  // main thread
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);

  // until the first stream
  std::atomic<int> video_w_{1};
  std::atomic<int> video_h_{1};
  win::PictureQueue pictures_;
  std::thread decoder_;

  std::mutex picture_;  // the last decoded picture, painted on the main thread
  std::vector<uint32_t> pixels_;
  int pixels_w_ = 0;
  int pixels_h_ = 0;
};

}  // namespace

std::unique_ptr<ViewerWindow> ViewerWindow::Create(const std::string& title,
                                                   Input input)
{
  return std::make_unique<WinViewerWindow>(title, std::move(input));
}

/// The Media Foundation decoder used here is H.264 only.
bool DecodesHevc()
{
  return false;
}

}  // namespace spanly::platform
