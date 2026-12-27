// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on Windows showing the device's own screen (the reverse direction):
// H.264 from the device decoded by Media Foundation on a worker thread and
// drawn letterboxed, and mouse and keyboard input there turned into taps,
// swipes and typing on the device.
#include <mfapi.h>
#include <windowsx.h>  // GET_X_LPARAM
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/protocol/remote_key.hpp"
#include "platform/platform.hpp"
#include "platform/windows/h264_decoder.hpp"
#include "platform/windows/picture_queue.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

using Microsoft::WRL::ComPtr;

namespace
{

constexpr const wchar_t* kClass = L"SpanlyDevice";
// Window pixels one mouse-wheel notch scrolls.
constexpr double kWheelStep = 40;

// Virtual keys, and what each is on Android.
constexpr auto kKeys = std::to_array<std::pair<WPARAM, uint16_t>>({
    {VK_RETURN, remote_key::kEnter},
    {VK_BACK, remote_key::kBackspace},
    {VK_DELETE, remote_key::kForwardDelete},
    {VK_TAB, remote_key::kTab},
    {VK_LEFT, remote_key::kLeft},
    {VK_RIGHT, remote_key::kRight},
    {VK_DOWN, remote_key::kDown},
    {VK_UP, remote_key::kUp},
});

constexpr int kFirstWidth = 900;
constexpr int kFirstHeight = 600;
constexpr double kScreenShare = 0.8;  // of the work area's height
constexpr WORD kBitsPerPixel = 32;

class WinVideoWindow : public VideoWindow
{
 public:
  WinVideoWindow(const std::string& title, Input input)
      : input_(std::move(input)), title_(win::Wide(title))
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
    HMENU menu = CreateMenu();  // its commands: what Android is to do
    for (auto [action, label] :
         {std::pair{remote_key::Action::kBack, L"Back"},
          std::pair{remote_key::Action::kHome, L"Home"},
          std::pair{remote_key::Action::kRecents, L"Recents"}})
    {
      AppendMenuW(menu, MF_STRING, std::to_underlying(action), label);
    }
    hwnd_ =
        CreateWindowExW(0, kClass, title_.c_str(), WS_OVERLAPPEDWINDOW,
                        CW_USEDEFAULT, CW_USEDEFAULT, kFirstWidth, kFirstHeight,
                        nullptr, menu, GetModuleHandleW(nullptr), this);
    decoder_ = std::thread([this] { DecodeLoop(); });
  }

  ~WinVideoWindow() override
  {
    pictures_.Stop();
    decoder_.join();
    if (hwnd_)
    {
      // No more callbacks into this object.
      SetWindowLongPtrW(hwnd_, GWLP_USERDATA, 0);
      DestroyWindow(hwnd_);
    }
  }

  WinVideoWindow(const WinVideoWindow&) = delete;
  WinVideoWindow& operator=(const WinVideoWindow&) = delete;

  void Show() override
  {
    ShowWindow(hwnd_, SW_SHOW);
    SetForegroundWindow(hwnd_);
  }

  void Close() override
  {
    ShowWindow(hwnd_, SW_HIDE);
    if (input_.closed)
    {
      input_.closed();
    }
  }

  void SetControlHint(const std::string& hint) override
  {
    std::wstring t = title_;
    if (!hint.empty())
    {
      t += L" — " + win::Wide(hint);
    }
    SetWindowTextW(hwnd_, t.c_str());
  }

  /// New stream geometry: shape the window like the device's screen, and start
  /// a new decoder.
  void SetVideoSize(int w, int h) override
  {
    if (w <= 0 || h <= 0)
    {
      return;
    }
    video_w_ = w;
    video_h_ = h;
    pictures_.Reset();
    MONITORINFO mi{sizeof mi, {}, {}, 0};
    GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY), &mi);
    double height = std::min((mi.rcWork.bottom - mi.rcWork.top) * kScreenShare,
                             static_cast<double>(h));
    RECT r{0, 0, static_cast<LONG>(height * w / h), static_cast<LONG>(height)};
    AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, TRUE, 0);
    SetWindowPos(hwnd_, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
                 SWP_NOMOVE | SWP_NOZORDER);
  }

  void Config(ByteView annex_b) override { pictures_.Config(annex_b); }
  void ShowFrame(ByteView annex_b) override { pictures_.Push(annex_b); }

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
            Log("device window: no H.264 decoder (Media Foundation)");
            decoder.reset();
            failed = true;
          }
        }
        if (!decoder)
        {
          continue;
        }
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

  std::pair<float, float> Position(LPARAM l) const
  {
    RECT r = VideoRect();
    if (r.right <= r.left || r.bottom <= r.top)
    {
      return {0.0F, 0.0F};
    }
    auto x = static_cast<float>(static_cast<double>(GET_X_LPARAM(l) - r.left) /
                                (r.right - r.left));
    auto y = static_cast<float>(static_cast<double>(GET_Y_LPARAM(l) - r.top) /
                                (r.bottom - r.top));
    return {std::clamp(x, 0.0F, 1.0F), std::clamp(y, 0.0F, 1.0F)};
  }

  void SendPointer(TouchAction action, LPARAM l) const
  {
    auto [x, y] = Position(l);
    if (input_.pointer)
    {
      input_.pointer(action, x, y);
    }
  }

  void Action(remote_key::Action a) const
  {
    if (input_.key)
    {
      input_.key(remote_key::Global(a));
    }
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

  bool KeyDown(WPARAM vk)
  {
    if (!input_.key || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0)
    {
      return false;  // shortcuts stay
    }
    if (vk == VK_ESCAPE)
    {
      Action(remote_key::Action::kBack);
      return true;
    }
    auto it = std::ranges::find(kKeys, vk, &std::pair<WPARAM, uint16_t>::first);
    // Typed characters come as WM_CHAR.
    if (it == std::end(kKeys))
    {
      return false;
    }
    input_.key(remote_key::AndroidKey(it->second));
    return true;
  }

  void Character(wchar_t c)
  {
    if (IS_HIGH_SURROGATE(c))
    {
      surrogate_ = c;
      return;
    }
    std::wstring text = IS_LOW_SURROGATE(c) && surrogate_
                            ? std::wstring{surrogate_, c}
                            : std::wstring(1, c);
    surrogate_ = 0;
    if (!input_.key || remote_key::IsControl(c) || GetKeyState(VK_CONTROL) < 0)
    {
      return;
    }
    input_.key(remote_key::Text(win::Utf8(text)));
  }

  static LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM w, LPARAM l)
  {
    if (msg == WM_NCCREATE)
    {
      auto* cs = reinterpret_cast<CREATESTRUCTW*>(l);
      SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                        reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* self = reinterpret_cast<WinVideoWindow*>(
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
        return 1;  // paint() covers everything
      case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
      case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        self->SendPointer(TouchAction::kDown, l);
        return 0;
      case WM_MOUSEMOVE:
        if ((w & MK_LBUTTON) != 0)
        {
          self->SendPointer(TouchAction::kMove, l);
        }
        return 0;
      case WM_LBUTTONUP:
        ReleaseCapture();
        self->SendPointer(TouchAction::kUp, l);
        return 0;
      case WM_RBUTTONDOWN:
        self->SendPointer(TouchAction::kLongPress, l);
        return 0;
      case WM_XBUTTONDOWN:
        // A mouse's back button.
        if (GET_XBUTTON_WPARAM(w) == XBUTTON1)
        {
          self->Action(remote_key::Action::kBack);
        }
        return TRUE;
      case WM_MOUSEWHEEL:
      case WM_MOUSEHWHEEL:
      {
        RECT r = self->VideoRect();
        if (r.right <= r.left || r.bottom <= r.top || !self->input_.scroll)
        {
          return 0;
        }
        // Screen coordinates for wheel messages.
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(hwnd, &p);
        auto [x, y] = self->Position(MAKELPARAM(p.x, p.y));
        double notches =
            static_cast<double>(GET_WHEEL_DELTA_WPARAM(w)) / WHEEL_DELTA;
        // Wheel up shows what's above: the content moves down. Tilting right
        // moves it left.
        float dx =
            msg == WM_MOUSEHWHEEL
                ? static_cast<float>(-notches * kWheelStep / (r.right - r.left))
                : 0;
        float dy =
            msg == WM_MOUSEWHEEL
                ? static_cast<float>(notches * kWheelStep / (r.bottom - r.top))
                : 0;
        self->input_.scroll(x, y, dx, dy);
        return 0;
      }
      case WM_KEYDOWN:
        if (self->KeyDown(w))
        {
          return 0;
        }
        break;
      case WM_CHAR:
        self->Character(static_cast<wchar_t>(w));
        return 0;
      case WM_COMMAND:
        if (HIWORD(w) == 0)  // from the menu
        {
          auto action = static_cast<remote_key::Action>(LOWORD(w));
          if (Known(action))
          {
            self->Action(action);
          }
        }
        return 0;
      case WM_CLOSE:
        self->Close();
        return 0;  // destroyed with this object
      default:
        break;
    }
    return DefWindowProcW(hwnd, msg, w, l);
  }

  Input input_;
  std::wstring title_;
  HWND hwnd_ = nullptr;
  wchar_t surrogate_ = 0;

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

std::unique_ptr<VideoWindow> VideoWindow::Create(const std::string& title,
                                                 Input input)
{
  return std::make_unique<WinVideoWindow>(title, std::move(input));
}

}  // namespace spanly::platform
