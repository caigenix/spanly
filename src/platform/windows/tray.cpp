// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The notification-area (tray) icon on Windows, with the app's menu built each
// time it opens.
// <shellapi.h> needs <windows.h> before it.
// clang-format off
#include <windows.h>
#include <shellapi.h>
// clang-format on

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

namespace
{

class WinTray : public Tray
{
 public:
  explicit WinTray(std::function<std::vector<MenuItem>()> build)
      : build_(std::move(build))
  {
    icon_.cbSize = sizeof icon_;
    icon_.hWnd = win::MainWindow();
    icon_.uID = 1;
    icon_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    icon_.uCallbackMessage = win::kTrayMessage;
    icon_.hIcon = win::AppIcon(true);
    wcscpy_s(icon_.szTip, L"Spanly");
    Shell_NotifyIconW(NIM_ADD, &icon_);
    win::OnMessage(win::kTrayMessage, [this](WPARAM, LPARAM l) {
      if (LOWORD(l) == WM_LBUTTONUP || LOWORD(l) == WM_RBUTTONUP)
      {
        Show();
      }
    });
  }

  ~WinTray() override { Shell_NotifyIconW(NIM_DELETE, &icon_); }

  void SetState(TrayState state, const std::string& tip) override
  {
    icon_.hIcon = state == TrayState::kWarning ? LoadIconW(nullptr, IDI_WARNING)
                                               : win::AppIcon(true);
    // Cut to what szTip holds, rather than failing on a long one.
    wcsncpy_s(icon_.szTip, win::Wide("Spanly\n" + tip).c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &icon_);
  }

 private:
  void Show()
  {
    actions_.clear();
    HMENU menu = CreatePopupMenu();
    Fill(menu, build_());
    POINT p;
    GetCursorPos(&p);
    // So the menu closes when clicking elsewhere.
    SetForegroundWindow(win::MainWindow());
    UINT id = static_cast<UINT>(
        TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0,
                       win::MainWindow(), nullptr));
    PostMessageW(win::MainWindow(), WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (id > 0 && id <= actions_.size() && actions_[id - 1])
    {
      auto action = actions_[id - 1];
      action();
    }
  }

  /// A menu's text: '&' marks the next letter as the item's key, so a name's
  /// own (“Tom & Ann's tablet”) is doubled to show as itself.
  static std::wstring MenuText(const std::string& title)
  {
    std::wstring text;
    for (wchar_t c : win::Wide(title))
    {
      text += c == L'&' ? std::wstring(L"&&") : std::wstring(1, c);
    }
    return text;
  }

  void Fill(HMENU menu, const std::vector<MenuItem>& items)
  {
    for (const auto& it : items)
    {
      std::wstring title = MenuText(it.title);
      switch (it.kind)
      {
        case MenuItem::Kind::kSeparator:
          AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
          break;
        case MenuItem::Kind::kLabel:
          AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, title.c_str());
          break;
        case MenuItem::Kind::kSubmenu:
        {
          HMENU sub = CreatePopupMenu();
          Fill(sub, it.children);
          AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(sub),
                      title.c_str());
          break;
        }
        case MenuItem::Kind::kAction:
          actions_.push_back(it.action);
          AppendMenuW(menu,
                      MF_STRING | (it.checked ? MF_CHECKED : 0U) |
                          (it.enabled ? 0U : MF_GRAYED),
                      actions_.size(), title.c_str());
          break;
      }
    }
  }

  std::function<std::vector<MenuItem>()> build_;
  std::vector<std::function<void()>> actions_;
  NOTIFYICONDATAW icon_{};
};

}  // namespace

std::unique_ptr<Tray> Tray::Create(std::function<std::vector<MenuItem>()> build)
{
  return std::make_unique<WinTray>(std::move(build));
}

}  // namespace spanly::platform
