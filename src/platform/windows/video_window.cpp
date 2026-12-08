// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// A window on Windows showing the tablet's own screen (the reverse direction):
// H.264 from the tablet decoded by Media Foundation on a worker thread and
// drawn letterboxed, and mouse and keyboard input there turned into taps,
// swipes and typing on the tablet.
#include <mfapi.h>
#include <windowsx.h>  // GET_X_LPARAM
#include <wrl/client.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/platform.hpp"
#include "platform/windows/h264_decoder.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform {

using Microsoft::WRL::ComPtr;

namespace {

constexpr const wchar_t* kClass = L"SpanlyTablet";
// Menu commands = REMOTE_KEY global actions.
constexpr UINT kBack = 1, kHome = 2, kRecents = 3;
// Window pixels one mouse-wheel notch scrolls.
constexpr double kWheelStep = 40;
constexpr const char* kControlHint =
    " — to control it from here, turn on “Spanly: control from computer” in "
    "the device's Settings › Accessibility";

// Virtual keys that map to Android key codes.
constexpr std::pair<WPARAM, uint16_t> kKeys[] = {
    {VK_RETURN, 66}, {VK_BACK, 67},  {VK_DELETE, 112}, {VK_TAB, 61},
    {VK_LEFT, 21},   {VK_RIGHT, 22}, {VK_DOWN, 20},    {VK_UP, 19},
};

class WinVideoWindow : public VideoWindow {
 public:
  WinVideoWindow(const std::string& title, Input input)
      : input_(std::move(input)), title_(win::Wide(title)) {
    static bool registered = [] {
      WNDCLASSW c{};
      c.lpfnWndProc = Proc;
      c.hInstance = GetModuleHandleW(nullptr);
      c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
      c.hIcon = win::AppIcon(false);
      c.lpszClassName = kClass;
      return RegisterClassW(&c) != 0;
    }();
    (void)registered;
    HMENU menu = CreateMenu();
    AppendMenuW(menu, MF_STRING, kBack, L"Back");
    AppendMenuW(menu, MF_STRING, kHome, L"Home");
    AppendMenuW(menu, MF_STRING, kRecents, L"Recents");
    hwnd_ = CreateWindowExW(0, kClass, title_.c_str(), WS_OVERLAPPEDWINDOW,
                            CW_USEDEFAULT, CW_USEDEFAULT, 900, 600, nullptr,
                            menu, GetModuleHandleW(nullptr), this);
    decoder_ = std::thread([this] { DecodeLoop(); });
  }

  ~WinVideoWindow() override {
    {
      std::scoped_lock l(m_);
      stopping_ = true;
    }
    wake_.notify_all();
    decoder_.join();
    if (hwnd_) {
      // No more callbacks into this object.
      SetWindowLongPtrW(hwnd_, GWLP_USERDATA, 0);
      DestroyWindow(hwnd_);
    }
  }

  WinVideoWindow(const WinVideoWindow&) = delete;
  WinVideoWindow& operator=(const WinVideoWindow&) = delete;

  void Show() override {
    ShowWindow(hwnd_, SW_SHOW);
    SetForegroundWindow(hwnd_);
  }

  void Close() override {
    ShowWindow(hwnd_, SW_HIDE);
    if (input_.closed) input_.closed();
  }

  void SetControlAvailable(bool available) override {
    std::wstring t = title_ + (available ? L"" : win::Wide(kControlHint));
    SetWindowTextW(hwnd_, t.c_str());
  }

  /// New stream geometry: shape the window like the tablet's screen, and start
  /// a new decoder.
  void SetVideoSize(int w, int h) override {
    if (w <= 0 || h <= 0) return;
    {
      std::scoped_lock l(m_);
      video_w_ = w;
      video_h_ = h;
      reset_ = true;
      queue_.clear();
    }
    MONITORINFO mi{sizeof mi, {}, {}, 0};
    GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY), &mi);
    double height = std::min((mi.rcWork.bottom - mi.rcWork.top) * 0.8,
                             static_cast<double>(h));
    RECT r{0, 0, static_cast<LONG>(height * w / h), static_cast<LONG>(height)};
    AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, TRUE, 0);
    SetWindowPos(hwnd_, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
                 SWP_NOMOVE | SWP_NOZORDER);
  }

  void Config(const Bytes& annex_b) override {
    std::scoped_lock l(m_);
    config_ = annex_b;  // goes in front of the next picture
  }

  void ShowFrame(const Bytes& annex_b) override {
    {
      std::scoped_lock l(m_);
      Bytes au = std::exchange(config_, {});
      au.insert(au.end(), annex_b.begin(), annex_b.end());
      queue_.push_back(std::move(au));
    }
    wake_.notify_one();
  }

 private:
  void DecodeLoop() {
    win::ComScope com;
    MFStartup(MF_VERSION, MFSTARTUP_LITE);
    {
      std::unique_ptr<win::H264Decoder> decoder;
      bool failed = false;
      for (;;) {
        Bytes au;
        {
          std::unique_lock l(m_);
          wake_.wait(l, [this] { return stopping_ || !queue_.empty(); });
          if (stopping_) break;
          au = std::move(queue_.front());
          queue_.pop_front();
          if (std::exchange(reset_, false)) {
            decoder.reset();
            failed = false;
          }
        }
        if (!decoder && !failed) {
          decoder = std::make_unique<win::H264Decoder>();
          if (!decoder->Open()) {
            Log("device window: no H.264 decoder (Media Foundation)");
            decoder.reset();
            failed = true;
          }
        }
        if (!decoder) continue;
        decoder->Decode(au, [this](std::vector<uint32_t>& bgra, int w, int h) {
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
  RECT VideoRect() const {
    RECT c{};
    GetClientRect(hwnd_, &c);
    int vw = 16, vh = 10;
    {
      std::scoped_lock l(m_);
      vw = video_w_;
      vh = video_h_;
    }
    double scale = std::min(static_cast<double>(c.right) / vw,
                            static_cast<double>(c.bottom) / vh);
    auto w = static_cast<LONG>(vw * scale), h = static_cast<LONG>(vh * scale);
    LONG x = (c.right - w) / 2, y = (c.bottom - h) / 2;
    return {x, y, x + w, y + h};
  }

  std::pair<float, float> Position(LPARAM l) const {
    RECT r = VideoRect();
    if (r.right <= r.left || r.bottom <= r.top) return {0.0F, 0.0F};
    auto x = static_cast<float>(static_cast<double>(GET_X_LPARAM(l) - r.left) /
                                (r.right - r.left));
    auto y = static_cast<float>(static_cast<double>(GET_Y_LPARAM(l) - r.top) /
                                (r.bottom - r.top));
    return {std::clamp(x, 0.0F, 1.0F), std::clamp(y, 0.0F, 1.0F)};
  }

  void SendPointer(uint8_t action, LPARAM l) const {
    auto [x, y] = Position(l);
    if (input_.pointer) input_.pointer(action, x, y);
  }

  void Action(uint8_t a) const {
    if (input_.key) input_.key({2, a});
  }

  void Paint() {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd_, &ps);
    RECT c{};
    GetClientRect(hwnd_, &c);
    RECT v = VideoRect();
    auto black = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    const RECT bars[] = {{0, 0, c.right, v.top},
                         {0, v.bottom, c.right, c.bottom},
                         {0, v.top, v.left, v.bottom},
                         {v.right, v.top, c.right, v.bottom}};
    for (const RECT& b : bars) FillRect(dc, &b, black);
    std::scoped_lock l(picture_);
    if (pixels_.empty()) {
      FillRect(dc, &v, black);
    } else {
      BITMAPINFO bi{};
      bi.bmiHeader.biSize = sizeof bi.bmiHeader;
      bi.bmiHeader.biWidth = pixels_w_;
      bi.bmiHeader.biHeight = -pixels_h_;  // top-down
      bi.bmiHeader.biPlanes = 1;
      bi.bmiHeader.biBitCount = 32;
      bi.bmiHeader.biCompression = BI_RGB;
      SetStretchBltMode(dc, HALFTONE);
      StretchDIBits(dc, v.left, v.top, v.right - v.left, v.bottom - v.top, 0, 0,
                    pixels_w_, pixels_h_, pixels_.data(), &bi, DIB_RGB_COLORS,
                    SRCCOPY);
    }
    EndPaint(hwnd_, &ps);
  }

  /// REMOTE_KEY: kind 0 text, 1 Android key code, 2 global action (1 back, 2
  /// home, 3 recents).
  bool KeyDown(WPARAM vk) {
    if (!input_.key || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0)
      return false;  // shortcuts stay
    if (vk == VK_ESCAPE) {
      Action(1);  // Back
      return true;
    }
    const auto* it =
        std::ranges::find(kKeys, vk, &std::pair<WPARAM, uint16_t>::first);
    // Typed characters come as WM_CHAR.
    if (it == std::end(kKeys)) return false;
    input_.key({1, static_cast<uint8_t>(it->second >> 8U),
                static_cast<uint8_t>(it->second & 0xFFU)});
    return true;
  }

  void Character(wchar_t c) {
    if (IS_HIGH_SURROGATE(c)) {
      surrogate_ = c;
      return;
    }
    std::wstring text = IS_LOW_SURROGATE(c) && surrogate_
                            ? std::wstring{surrogate_, c}
                            : std::wstring(1, c);
    surrogate_ = 0;
    if (!input_.key || c < 32 || c == 127 || GetKeyState(VK_CONTROL) < 0)
      return;
    std::string utf8 = win::Utf8(text);
    Bytes k{0};
    k.insert(k.end(), utf8.begin(), utf8.end());
    input_.key(k);
  }

  static LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_NCCREATE) {
      auto* cs = reinterpret_cast<CREATESTRUCTW*>(l);
      SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                        reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto* self = reinterpret_cast<WinVideoWindow*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self) return DefWindowProcW(hwnd, msg, w, l);
    switch (msg) {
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
        self->SendPointer(0, l);
        return 0;
      case WM_MOUSEMOVE:
        if (w & MK_LBUTTON) self->SendPointer(1, l);
        return 0;
      case WM_LBUTTONUP:
        ReleaseCapture();
        self->SendPointer(2, l);
        return 0;
      case WM_RBUTTONDOWN:
        self->SendPointer(3, l);
        return 0;  // long press
      case WM_XBUTTONDOWN:
        // A mouse's back button.
        if (GET_XBUTTON_WPARAM(w) == XBUTTON1) self->Action(1);
        return TRUE;
      case WM_MOUSEWHEEL:
      case WM_MOUSEHWHEEL: {
        RECT r = self->VideoRect();
        if (r.right <= r.left || r.bottom <= r.top || !self->input_.scroll)
          return 0;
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
        if (self->KeyDown(w)) return 0;
        break;
      case WM_CHAR:
        self->Character(static_cast<wchar_t>(w));
        return 0;
      case WM_COMMAND:
        if (HIWORD(w) == 0 && LOWORD(w) >= kBack && LOWORD(w) <= kRecents)
          self->Action(static_cast<uint8_t>(LOWORD(w)));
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

  // Guards the fields below, shared with the decoder thread.
  mutable std::mutex m_;
  std::condition_variable wake_;
  std::deque<Bytes> queue_;
  Bytes config_;
  int video_w_ = 16, video_h_ = 10;
  bool reset_ = false, stopping_ = false;
  std::thread decoder_;

  std::mutex picture_;  // the last decoded picture, painted on the main thread
  std::vector<uint32_t> pixels_;
  int pixels_w_ = 0, pixels_h_ = 0;
};

}  // namespace

std::unique_ptr<VideoWindow> VideoWindow::Create(const std::string& title,
                                                 Input input) {
  return std::make_unique<WinVideoWindow>(title, std::move(input));
}

}  // namespace spanly::platform
