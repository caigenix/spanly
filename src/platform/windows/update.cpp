// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Updates on Windows (app/updater.hpp): downloads through WinHTTP (the
// system's proxy settings and certificates), and the new version's setup
// program run over the copy in Program Files. Windows asks the user to let it
// make changes (UAC); started with /S /UPDATE, it waits for Spanly to quit,
// installs the new version with Windows Installer (a progress bar, nothing to
// answer) and opens it (packaging/windows/setup.nsi). A copy elsewhere (the
// .zip, a build) only gets the download page.
// <shellapi.h> and <shlobj.h> need <windows.h> before them.
// clang-format off
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winhttp.h>
// clang-format on

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <system_error>
#include <utility>

#include "core/log.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

namespace fs = std::filesystem;

namespace
{

#if defined(_M_ARM64) || defined(__aarch64__)
constexpr const char* kDownload = "spanly-windows-arm64-setup.exe";
#else
constexpr const char* kDownload = "spanly-windows-x86_64-setup.exe";
#endif

/// A WinHTTP handle, closed when this goes away.
class Internet
{
 public:
  explicit Internet(HINTERNET h) : h_(h) {}
  ~Internet()
  {
    if (h_)
    {
      WinHttpCloseHandle(h_);
    }
  }
  Internet(const Internet&) = delete;
  Internet& operator=(const Internet&) = delete;
  HINTERNET get() const { return h_; }
  explicit operator bool() const { return h_ != nullptr; }

 private:
  HINTERNET h_;
};

std::wstring KnownFolder(const KNOWNFOLDERID& id)
{
  PWSTR path = nullptr;
  std::wstring out;
  if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &path)))
  {
    out = path;
  }
  CoTaskMemFree(path);
  return out;
}

std::wstring ThisExe()
{
  constexpr size_t kLongestPath = 32768;
  std::wstring exe(kLongestPath, L'\0');
  DWORD n =
      GetModuleFileNameW(nullptr, exe.data(), static_cast<DWORD>(exe.size()));
  exe.resize(n);
  return exe;
}

}  // namespace

std::optional<std::string> Fetch(const std::string& url, size_t max_bytes)
{
  std::wstring address = win::Wide(url);
  URL_COMPONENTS parts{};
  parts.dwStructSize = sizeof parts;
  parts.dwSchemeLength = static_cast<DWORD>(-1);
  parts.dwHostNameLength = static_cast<DWORD>(-1);
  parts.dwUrlPathLength = static_cast<DWORD>(-1);
  parts.dwExtraInfoLength = static_cast<DWORD>(-1);
  if (!WinHttpCrackUrl(address.c_str(), 0, 0, &parts) ||
      parts.nScheme != INTERNET_SCHEME_HTTPS)
  {
    Log("updates: {}: not an https:// address", url);
    return std::nullopt;
  }
  std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
  // The path and the query after it.
  std::wstring path(parts.lpszUrlPath,
                    parts.dwUrlPathLength + parts.dwExtraInfoLength);
  // Redirects (GitHub's downloads have one) are followed by WinHTTP itself.
  Internet session(WinHttpOpen(L"Spanly", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                               WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS,
                               0));
  // ms
  constexpr int kConnect = 30'000;
  constexpr int kAnswer = 60'000;
  if (session)
  {
    WinHttpSetTimeouts(session.get(), 0, kConnect, kConnect, kAnswer);
  }
  Internet connection(
      session ? WinHttpConnect(session.get(), host.c_str(), parts.nPort, 0)
              : nullptr);
  Internet request(
      connection
          ? WinHttpOpenRequest(connection.get(), L"GET", path.c_str(), nullptr,
                               WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                               WINHTTP_FLAG_SECURE)
          : nullptr);
  DWORD status = 0;
  DWORD size = sizeof status;
  if (!request ||
      !WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                          WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
      !WinHttpReceiveResponse(request.get(), nullptr) ||
      !WinHttpQueryHeaders(
          request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
          WINHTTP_HEADER_NAME_BY_INDEX, &status, &size,
          WINHTTP_NO_HEADER_INDEX))
  {
    Log("updates: {}: WinHTTP error {}", url, GetLastError());
    return std::nullopt;
  }
  if (status != DWORD{kHttpOk})
  {
    Log("updates: {}: HTTP {}", url, status);
    return std::nullopt;
  }
  std::string body;
  for (;;)
  {
    DWORD available = 0;
    if (!WinHttpQueryDataAvailable(request.get(), &available))
    {
      Log("updates: {}: WinHTTP error {}", url, GetLastError());
      return std::nullopt;
    }
    if (available == 0)
    {
      return body;
    }
    if (body.size() + available > max_bytes)
    {
      Log("updates: {}: more than {} bytes", url, max_bytes);
      return std::nullopt;
    }
    size_t at = body.size();
    body.resize(at + available);
    DWORD read = 0;
    if (!WinHttpReadData(request.get(), body.data() + at, available, &read))
    {
      Log("updates: {}: WinHTTP error {}", url, GetLastError());
      return std::nullopt;
    }
    body.resize(at + read);
  }
}

void OpenLink(const std::string& url)
{
  ShellExecuteW(nullptr, L"open", win::Wide(url).c_str(), nullptr, nullptr,
                SW_SHOWNORMAL);
}

std::string UpdateDirectory()
{
  fs::path dir =
      fs::path(KnownFolder(FOLDERID_LocalAppData)) / L"Spanly" / L"Updates";
  std::error_code ec;
  fs::create_directories(dir, ec);
  return win::Utf8(dir.wstring());
}

/// Only the copy the setup installed (`Program Files\Spanly`): another one
/// (the .zip's, a build) would be left as it is by the setup.
std::string UpdateDownload()
{
  std::error_code ec;
  fs::path installed = fs::path(KnownFolder(FOLDERID_ProgramFiles)) / L"Spanly";
  fs::path here = fs::path(ThisExe()).parent_path();
  return fs::equivalent(here, installed, ec) ? kDownload : "";
}

void InstallUpdate(const std::string& path,
                   std::function<void(bool cancelled)> failed)
{
  std::wstring file = win::Wide(path);
  SHELLEXECUTEINFOW info{};
  info.cbSize = sizeof info;
  info.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
  info.lpVerb = L"runas";  // the setup needs an administrator (UAC asks)
  info.lpFile = file.c_str();
  info.lpParameters = L"/S /UPDATE";
  info.nShow = SW_SHOWNORMAL;
  if (!ShellExecuteExW(&info))
  {
    DWORD error = GetLastError();
    Log("updates: could not start {} (error {})", path, error);
    RunOnMain([failed = std::move(failed), error] {
      failed(error == ERROR_CANCELLED);
    });
    return;
  }
  // It waits for this copy (and KeepRunning's) to be gone before it starts.
  Log("updates: the setup is installing the new version; quitting");
  Quit();
}

}  // namespace spanly::platform
