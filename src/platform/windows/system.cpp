// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Windows: the message loop (main thread), paths, power and display events, the
// login item and running helper programs.
// <shellapi.h> and <commctrl.h> need <windows.h> before them.
// clang-format off
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
// clang-format on

#include <array>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/env.hpp"
#include "core/log.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

namespace fs = std::filesystem;

// kAppSound: not yet (it needs taking one app's sound off the speakers).
// kMicrophone: only with a virtual audio cable the user installed (VB-Audio's
// VB-CABLE): Spanly has no audio driver of its own on Windows (one would need
// Microsoft's signature), so the menu offers nothing without it.
bool Supports(Feature f)
{
  if (f == Feature::kMicrophone)
  {
    return MicrophoneInstalled();
  }
  // Synthetic pen and touch input: Windows 10 1809 and later.
  if (f == Feature::kNativeTouch || f == Feature::kPenPressure)
  {
    return win::SyntheticPointerAvailable();
  }
  // The Virtual Display Driver's monitor runs at 60 Hz. The cursor stays where
  // a touch left it.
  return f != Feature::kAppSound && f != Feature::kHighFrameRate &&
         f != Feature::kReturnPointer;
}

namespace win
{

namespace
{

// instance.cpp finds the running copy's main window by its class.
constexpr const wchar_t* kMainClass = L"SpanlyMain";

/// What the main window keeps, for as long as it exists (the app's whole
/// run). The window owns it, in its user data, so none of it is global.
struct MainState
{
  std::array<HICON, 2> icons{};  // AppIcon's: large, small
  std::map<UINT, std::vector<std::function<void(WPARAM, LPARAM)>>> handlers;
  std::map<UINT_PTR, std::function<void()>> timers;  // RunAfter's, by id
  UINT_PTR next_timer = 1;
};

MainState* StateOf(HWND hwnd)
{
  return reinterpret_cast<MainState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

/// Main thread, apart from the icons (set before the window is made).
MainState& State()
{
  return *StateOf(MainWindow());
}

LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM w, LPARAM l)
{
  if (msg == WM_NCCREATE)  // CreateMainWindow's state: the window's now
  {
    const auto* create = reinterpret_cast<const CREATESTRUCTW*>(l);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                      reinterpret_cast<LONG_PTR>(create->lpCreateParams));
  }
  MainState* state = StateOf(hwnd);
  if (!state)
  {
    return DefWindowProcW(hwnd, msg, w, l);  // before WM_NCCREATE
  }
  if (msg == WM_NCDESTROY)
  {
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
    delete state;
    return DefWindowProcW(hwnd, msg, w, l);
  }
  if (msg == kRunMessage)
  {
    std::unique_ptr<std::function<void()>> fn(
        reinterpret_cast<std::function<void()>*>(l));
    (*fn)();
    return 0;
  }
  if (msg == WM_TIMER)
  {
    KillTimer(hwnd, w);
    auto it = state->timers.find(w);
    if (it != state->timers.end())
    {
      auto fn = std::move(it->second);
      state->timers.erase(it);
      fn();
    }
    return 0;
  }
  if (auto it = state->handlers.find(msg); it != state->handlers.end())
  {
    for (auto& h : it->second)
    {
      h(w, l);
    }
    if (msg == WM_POWERBROADCAST)
    {
      return TRUE;
    }
  }
  return DefWindowProcW(hwnd, msg, w, l);
}

HICON LoadAppIcon(bool small_size)
{
  // LoadImageW picks the .ico's image closest to the size asked for.
  int side = GetSystemMetrics(small_size ? SM_CXSMICON : SM_CXICON);
  auto* icon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),
                                             MAKEINTRESOURCEW(1), IMAGE_ICON,
                                             side, side, LR_DEFAULTCOLOR));
  return icon ? icon : LoadIconW(nullptr, IDI_APPLICATION);
}

HWND CreateMainWindow()
{
  // The window takes it at WM_NCCREATE and deletes it at WM_NCDESTROY.
  auto* state = new MainState;
  state->icons[0] = LoadAppIcon(false);
  state->icons[1] = LoadAppIcon(true);
  WNDCLASSW c{};
  c.lpfnWndProc = Proc;
  c.hInstance = GetModuleHandleW(nullptr);
  c.hIcon = state->icons[0];
  c.lpszClassName = kMainClass;
  RegisterClassW(&c);
  return CreateWindowExW(0, kMainClass, L"Spanly", WS_OVERLAPPED, 0, 0, 0, 0,
                         nullptr, nullptr, c.hInstance, state);  // never shown
}

}  // namespace

HICON AppIcon(bool small_size)
{
  return State().icons[small_size ? 1 : 0];
}

HWND MainWindow()
{
  // One per process: the one thing any thread must find (RunOnMain posts to
  // it); all the rest is the window's own.
  static const HWND kWindow = CreateMainWindow();
  return kWindow;
}

void OnMessage(UINT message, std::function<void(WPARAM, LPARAM)> handler)
{
  State().handlers[message].push_back(std::move(handler));
}

std::wstring Wide(const std::string& s)
{
  if (s.empty())
  {
    return {};
  }
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()),
                              nullptr, 0);
  std::wstring w(static_cast<size_t>(n), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()),
                      w.data(), n);
  return w;
}

std::string Utf8(const std::wstring& w)
{
  if (w.empty())
  {
    return {};
  }
  int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                              nullptr, 0, nullptr, nullptr);
  std::string s(static_cast<size_t>(n), '\0');
  WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                      s.data(), n, nullptr, nullptr);
  return s;
}

}  // namespace win

// MARK: Main thread

int RunApp(const std::function<void()>& start)
{
  // Pixels, not scaled points.
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  HWND window = win::MainWindow();  // made here, on the main thread
  // A run that stopped mid-session (a crash, a restart) left it on.
  win::DetachVirtualMonitor();
  RunOnMain(start);
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0)
  {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  SendMessageW(window, win::kQuitMessage, 0, 0);
  return 0;
}

void Quit()
{
  RunOnMain([] { PostQuitMessage(0); });
}

void RunOnMain(std::function<void()> fn)
{
  PostMessageW(
      win::MainWindow(), win::kRunMessage, 0,
      reinterpret_cast<LPARAM>(new std::function<void()>(std::move(fn))));
}

void RunAfter(double seconds, std::function<void()> fn)
{
  RunOnMain([seconds, fn = std::move(fn)]() mutable {
    win::MainState& state = win::State();
    UINT_PTR id = state.next_timer++;
    state.timers[id] = std::move(fn);
    constexpr double kMilliseconds = 1000;
    SetTimer(win::MainWindow(), id, static_cast<UINT>(seconds * kMilliseconds),
             nullptr);
  });
}

// MARK: Permissions (none needed on Windows)

bool ScreenRecordingAllowed()
{
  return true;
}
void RequestScreenRecording() {}
bool AccessibilityAllowed()
{
  return true;
}
void RequestAccessibility() {}

// MARK: Names and paths

std::string ComputerName()
{
  std::array<wchar_t, MAX_COMPUTERNAME_LENGTH + 1> name{};
  DWORD size = MAX_COMPUTERNAME_LENGTH + 1;
  GetComputerNameW(name.data(), &size);
  return win::Utf8(name.data());
}

std::vector<std::string> PreferredLanguages()
{
  ULONG count = 0;
  ULONG size = 0;
  if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &size))
  {
    return {};
  }
  std::wstring names(size, L'\0');
  if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, names.data(),
                                   &size))
  {
    return {};
  }
  std::vector<std::string> out;  // "de-DE\0fr-FR\0\0"
  for (const wchar_t* p = names.c_str(); *p; p += wcslen(p) + 1)
  {
    out.push_back(win::Utf8(p));
  }
  return out;
}

namespace
{
std::string KnownDir(const char* var)
{
  std::string dir = Env(var).value_or(".") + "\\Spanly";
  std::error_code ec;
  fs::create_directories(dir, ec);
  return dir;
}
}  // namespace

std::string ConfigDirectory()
{
  return KnownDir("APPDATA");
}

std::string LogFilePath()
{
  return KnownDir("LOCALAPPDATA") + "\\spanly.log";
}

// MARK: Events and power

/// The events live in the main window's handlers, as long as the window.
void WatchSystem(SystemEvents events)
{
  auto watched = std::make_shared<const SystemEvents>(std::move(events));
  win::OnMessage(WM_POWERBROADCAST, [watched](WPARAM w, LPARAM) {
    if (!watched->display_power)
    {
      return;
    }
    if (w == PBT_APMSUSPEND)
    {
      watched->display_power(false);
    }
    if (w == PBT_APMRESUMEAUTOMATIC)
    {
      watched->display_power(true);
    }
  });
  win::OnMessage(WM_DISPLAYCHANGE, [watched](WPARAM, LPARAM) {
    if (watched->screens_changed)
    {
      watched->screens_changed();
    }
  });
  win::OnMessage(win::kQuitMessage, [watched](WPARAM, LPARAM) {
    if (watched->will_quit)
    {
      watched->will_quit();
    }
  });
}

bool OnBattery()
{
  SYSTEM_POWER_STATUS s{};
  return GetSystemPowerStatus(&s) && s.ACLineStatus == 0;
}

// MARK: Login item (HKCU\...\Run), kept running

namespace
{
constexpr const wchar_t* kRunKey =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

std::wstring ThisExe()
{
  std::array<wchar_t, MAX_PATH> exe{};
  GetModuleFileNameW(nullptr, exe.data(), MAX_PATH);
  return exe.data();
}

/// How a crashed Spanly ends: an exception, or abort(). A quit, a hand-off to
/// a running copy (0) or the end of the session doesn't count.
bool Crashed(DWORD code)
{
  // STATUS_*
  constexpr DWORD kAbort = 3;
  constexpr DWORD kFirstError = 0xC0000000;
  return code == kAbort || code >= kFirstError;
}

// Too many crashes: this many in this long. Started again after a while.
constexpr size_t kTooMany = 5;
constexpr auto kInThisLong = std::chrono::minutes(10);
constexpr DWORD kBeforeRestart = 3000;  // ms

/// Set for the Spanly that KeepRunning starts, which then runs as usual.
constexpr const char* kKeptRunning = "SPANLY_KEPT_RUNNING";
}  // namespace

/// Every Spanly starts this way: this process starts Spanly again, as its
/// child with the same command line, and again after a crash, until there are
/// too many. It has no window, and ends when
/// Spanly ends any other way (a quit, or a hand-off to a running copy).
/// (Windows' own application restart only happens after its crash dialog, so
/// it isn't relied on.)
std::optional<int> KeepRunning()
{
  if (Env(kKeptRunning))
  {
    return std::nullopt;  // the child
  }
  // Held until this process ends: a setup that updates Spanly waits until no
  // one holds it, nor Spanly's own (instance.cpp), before it replaces
  // spanly.exe (packaging/windows/setup.nsi).
  CreateMutexW(nullptr, FALSE, L"Local\\Spanly-KeepRunning");
  // For the child only: this changes the environment that the programs it
  // starts inherit, not the one getenv reads.
  SetEnvironmentVariableA(kKeptRunning, "1");
  std::wstring exe = ThisExe();
  std::wstring command = GetCommandLineW();  // its options and link
  std::vector<std::chrono::steady_clock::time_point> crashes;
  for (;;)
  {
    STARTUPINFOW si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi = {};
    std::wstring line = command;  // CreateProcessW may write to it
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, nullptr, &si, &pi))
    {
      return 1;
    }
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    if (!Crashed(code))
    {
      return 0;
    }
    auto now = std::chrono::steady_clock::now();
    std::erase_if(crashes, [&](auto t) { return now - t > kInThisLong; });
    crashes.push_back(now);
    if (crashes.size() >= kTooMany)
    {
      return 1;
    }
    Sleep(kBeforeRestart);
  }
}

bool LoginItemEnabled()
{
  return RegGetValueW(HKEY_CURRENT_USER, kRunKey, L"Spanly", RRF_RT_REG_SZ,
                      nullptr, nullptr, nullptr) == ERROR_SUCCESS;
}

void SetLoginItem(bool enabled)
{
  HKEY key = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) !=
      ERROR_SUCCESS)
  {
    return;
  }
  if (enabled)
  {
    std::wstring value = L"\"" + ThisExe() + L"\"";
    RegSetValueExW(key, L"Spanly", 0, REG_SZ,
                   reinterpret_cast<const BYTE*>(value.c_str()),
                   static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
  }
  else
  {
    RegDeleteValueW(key, L"Spanly");
  }
  RegCloseKey(key);
}

// MARK: Dialogs and files

bool Ask(const std::string& title, const std::string& message,
         const std::string& ok, const std::string& cancel)
{
  return Confirm(title, message, ok, cancel);
}

namespace
{

// A task dialog's events. `data` is the HWND that holds its window while it
// is open, for `close` to find.
HRESULT CALLBACK OnDialog(HWND hwnd, UINT event, WPARAM, LPARAM, LONG_PTR data)
{
  auto* box = reinterpret_cast<HWND*>(data);
  if (event == TDN_CREATED)
  {
    *box = hwnd;
    // In front of the window being worked in, as Spanly lives in the tray.
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    SetForegroundWindow(hwnd);
    // The taskbar's button for it.
    SendMessageW(hwnd, WM_SETICON, ICON_SMALL,
                 reinterpret_cast<LPARAM>(win::AppIcon(true)));
    SendMessageW(hwnd, WM_SETICON, ICON_BIG,
                 reinterpret_cast<LPARAM>(win::AppIcon(false)));
  }
  else if (event == TDN_DESTROYED)
  {
    *box = nullptr;
  }
  return S_OK;
}

}  // namespace

// A task dialog, not a message box: its buttons say what they do, and it
// tells its callback (OnDialog) its window, with no hook or global to find it.
bool Confirm(const std::string& title, const std::string& message,
             const std::string& ok, const std::string& cancel,
             const std::shared_ptr<std::function<void()>>& close)
{
  std::wstring heading = win::Wide(title);
  std::wstring text = win::Wide(message);
  std::wstring yes = win::Wide(ok);
  std::wstring no = win::Wide(cancel);
  const auto buttons = std::to_array<TASKDIALOG_BUTTON>(
      {{IDOK, yes.c_str()}, {IDCANCEL, no.c_str()}});
  // Its window while it is open; `close` keeps it too, and may outlive this.
  auto box = std::make_shared<HWND>(nullptr);
  TASKDIALOGCONFIG c{};
  c.cbSize = sizeof c;
  c.hInstance = GetModuleHandleW(nullptr);
  // Esc, the title bar's X and `close` answer Cancel, also with one button.
  c.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
  c.pszWindowTitle = L"Spanly";
  c.pszMainIcon = MAKEINTRESOURCEW(1);  // the app's (spanly.rc.in)
  c.pszMainInstruction = heading.c_str();
  c.pszContent = text.c_str();
  c.pButtons = buttons.data();
  c.cButtons = cancel.empty() ? 1u : 2u;
  c.nDefaultButton = IDOK;
  c.pfCallback = OnDialog;
  c.lpCallbackData = reinterpret_cast<LONG_PTR>(box.get());
  if (close)
  {
    *close = [box] {
      if (*box)
      {
        PostMessageW(*box, WM_CLOSE, 0, 0);
      }
    };
  }
  int button = IDCANCEL;
  HRESULT result = TaskDialogIndirect(&c, &button, nullptr, nullptr);
  if (close)
  {
    *close = nullptr;
  }
  return SUCCEEDED(result) && button == IDOK;
}

void OpenFile(const std::string& path)
{
  ShellExecuteW(nullptr, L"open", win::Wide(path).c_str(), nullptr, nullptr,
                SW_SHOWNORMAL);
}

}  // namespace spanly::platform
