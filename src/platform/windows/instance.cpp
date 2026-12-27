// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// One running copy per user on Windows, and spanly:// links. The link scheme is
// registered for this user (no administrator rights) and starts spanly.exe with
// the link; that second copy hands it to the first one with WM_COPYDATA and
// exits.
#include <array>
#include <functional>
#include <memory>
#include <string>
#include <utility>

#include "core/log.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

namespace
{

// Per sign-in session. A setup that updates Spanly waits for it to be gone
// (packaging/windows/setup.nsi).
constexpr const wchar_t* kMutex = L"Local\\Spanly-SingleInstance";
constexpr ULONG_PTR kUrlTag = 0x53504C59;  // "SPLY": our WM_COPYDATA
constexpr const wchar_t* kSchemeKey = L"Software\\Classes\\spanly";
constexpr const wchar_t* kCommandKey =
    L"Software\\Classes\\spanly\\shell\\open\\command";

void SetValue(const wchar_t* key, const wchar_t* name,
              const std::wstring& value)
{
  RegSetKeyValueW(HKEY_CURRENT_USER, key, name, REG_SZ, value.c_str(),
                  static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
}

/// spanly:// opens this spanly.exe; rewritten only when it points at another
/// copy (e.g. moved).
void RegisterScheme()
{
  std::array<wchar_t, MAX_PATH> exe{};
  GetModuleFileNameW(nullptr, exe.data(), MAX_PATH);
  std::wstring command = L"\"" + std::wstring(exe.data()) + L"\" \"%1\"";
  constexpr size_t kAround = 16;  // the quotes and "%1"
  std::array<wchar_t, MAX_PATH + kAround> current{};
  DWORD size = sizeof current;
  if (RegGetValueW(HKEY_CURRENT_USER, kCommandKey, nullptr, RRF_RT_REG_SZ,
                   nullptr, current.data(), &size) == ERROR_SUCCESS &&
      command == current.data())
  {
    return;
  }
  SetValue(kSchemeKey, nullptr, L"URL:Spanly");
  SetValue(kSchemeKey, L"URL Protocol", L"");
  SetValue(kCommandKey, nullptr, command);
}

}  // namespace

bool HandOffToRunningApp(const std::string& url)
{
  // Never closed: the first copy holds it until the process ends.
  HANDLE mutex = CreateMutexW(nullptr, FALSE, kMutex);
  if (!mutex || GetLastError() != ERROR_ALREADY_EXISTS)
  {
    return false;
  }
  // Its hidden main window (see system.cpp)
  HWND first = FindWindowW(L"SpanlyMain", nullptr);
  if (url.empty())
  {
    MessageBoxW(nullptr,
                L"Spanly is already running: its menu is under the icon in the "
                L"notification area.",
                L"Spanly", MB_OK | MB_ICONINFORMATION);
  }
  else if (first)
  {
    COPYDATASTRUCT data{kUrlTag, static_cast<DWORD>(url.size()),
                        const_cast<char*>(url.data())};
    constexpr UINT kLongest = 5000;  // ms
    DWORD_PTR result = 0;
    SendMessageTimeoutW(first, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&data),
                        SMTO_ABORTIFHUNG, kLongest, &result);
  }
  return true;
}

/// The main window's WM_COPYDATA handler keeps `handler`.
void OnOpenUrl(std::function<void(const std::string&)> handler)
{
  RegisterScheme();
  auto open = std::make_shared<std::function<void(const std::string&)>>(
      std::move(handler));
  win::OnMessage(WM_COPYDATA, [open](WPARAM, LPARAM l) {
    const auto* data = reinterpret_cast<const COPYDATASTRUCT*>(l);
    if (!data || data->dwData != kUrlTag || !data->lpData)
    {
      return;
    }
    // Only valid during the message.
    std::string url(static_cast<const char*>(data->lpData), data->cbData);
    RunOnMain([open, url] {
      if (*open)
      {
        (*open)(url);
      }
    });
  });
}

}  // namespace spanly::platform
