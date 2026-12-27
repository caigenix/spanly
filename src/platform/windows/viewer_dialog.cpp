// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Asking for a line of text (the other computer's address) on Windows, which
// has no ready-made dialog for it: one built in memory, as a resource script
// would describe it, with a message, a text box, OK and Cancel.
#include <optional>
#include <string>
#include <vector>

#include "platform/viewer.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

namespace
{

constexpr WORD kEdit = 100;
// Predefined window classes in a dialog template.
constexpr WORD kButton = 0x0080;
constexpr WORD kEditClass = 0x0081;
constexpr WORD kStatic = 0x0082;

// In a dialog template: what follows is a predefined class; an item nobody
// asks for.
constexpr WORD kPredefined = 0xFFFF;
constexpr WORD kNoId = 0xFFFF;

// The layout, in dialog units (a quarter of a character wide, an eighth high):
// the message, the text box under it, the buttons under that on the right.
constexpr int16_t kMargin = 7;
constexpr int16_t kContentWidth = 266;
constexpr int16_t kMessageHeight = 56;
constexpr int16_t kEditTop = 68;
constexpr int16_t kButtonTop = 90;
constexpr int16_t kLineHeight = 14;
constexpr int16_t kButtonWidth = 50;
constexpr int16_t kButtonGap = 4;
constexpr int16_t kDialogWidth = kContentWidth + 2 * kMargin;
constexpr int16_t kDialogHeight = 112;
constexpr int16_t kCancelLeft = kDialogWidth - kMargin - kButtonWidth;
constexpr int16_t kOkLeft = kCancelLeft - kButtonGap - kButtonWidth;
constexpr WORD kFontPoints = 9;
constexpr WORD kItems = 4;

struct Question
{
  std::wstring title;
  std::wstring message;
  std::wstring text;
  std::wstring ok;
  std::wstring cancel;
};

/// The template in a buffer: WORD-sized fields, DWORD-aligned items.
class Template
{
 public:
  void Word(WORD w)
  {
    bytes_.push_back(LOBYTE(w));
    bytes_.push_back(HIBYTE(w));
  }
  void Text(const std::wstring& s)
  {
    for (wchar_t c : s)
    {
      Word(static_cast<WORD>(c));
    }
    Word(0);
  }
  void Align()
  {
    while (bytes_.size() % sizeof(DWORD) != 0)
    {
      bytes_.push_back(0);
    }
  }
  template <class T>
  void Raw(const T& v)
  {
    const auto* p = reinterpret_cast<const uint8_t*>(&v);
    bytes_.insert(bytes_.end(), p, p + sizeof v);
  }
  void Item(DWORD style, int16_t x, int16_t y, int16_t cx, int16_t cy, WORD id,
            WORD cls, const std::wstring& text)
  {
    Align();
    DLGITEMTEMPLATE item{style | WS_CHILD | WS_VISIBLE, 0, x, y, cx, cy, id};
    Raw(item);
    Word(kPredefined);
    Word(cls);
    Text(text);
    Word(0);  // no creation data
  }
  const DLGTEMPLATE* Data() const
  {
    return reinterpret_cast<const DLGTEMPLATE*>(bytes_.data());
  }

 private:
  std::vector<uint8_t> bytes_;
};

INT_PTR CALLBACK Proc(HWND dialog, UINT msg, WPARAM w, LPARAM l)
{
  switch (msg)
  {
    case WM_INITDIALOG:
    {
      auto* q = reinterpret_cast<Question*>(l);
      SetWindowLongPtrW(dialog, DWLP_USER, l);
      SetDlgItemTextW(dialog, kEdit, q->text.c_str());
      SetForegroundWindow(dialog);
      return TRUE;  // the text box (first tab stop) gets the focus
    }
    case WM_COMMAND:
      if (LOWORD(w) == IDOK)
      {
        auto* q =
            reinterpret_cast<Question*>(GetWindowLongPtrW(dialog, DWLP_USER));
        HWND edit = GetDlgItem(dialog, kEdit);
        std::wstring text(static_cast<size_t>(GetWindowTextLengthW(edit)) + 1,
                          L'\0');
        GetWindowTextW(edit, text.data(), static_cast<int>(text.size()));
        text.resize(text.size() - 1);
        q->text = text;
        EndDialog(dialog, IDOK);
        return TRUE;
      }
      if (LOWORD(w) == IDCANCEL)
      {
        EndDialog(dialog, IDCANCEL);
        return TRUE;
      }
      break;
    default:
      break;
  }
  return FALSE;
}

}  // namespace

std::optional<std::string> AskText(const std::string& title,
                                   const std::string& message,
                                   const std::string& initial,
                                   const std::string& ok,
                                   const std::string& cancel)
{
  Question q{win::Wide(title), win::Wide(message), win::Wide(initial),
             win::Wide(ok), win::Wide(cancel)};
  Template t;
  DLGTEMPLATE head{DS_MODALFRAME | DS_CENTER | DS_SETFONT | WS_POPUP |
                       WS_CAPTION | WS_SYSMENU,
                   0,
                   kItems,
                   0,
                   0,
                   kDialogWidth,
                   kDialogHeight};
  t.Raw(head);
  t.Word(0);  // no menu
  t.Word(0);  // the standard dialog class
  t.Text(q.title);
  t.Word(kFontPoints);
  t.Text(L"Segoe UI");
  t.Item(0, kMargin, kMargin, kContentWidth, kMessageHeight, kNoId, kStatic,
         q.message);
  t.Item(ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, kMargin, kEditTop,
         kContentWidth, kLineHeight, kEdit, kEditClass, L"");
  t.Item(BS_DEFPUSHBUTTON | WS_TABSTOP, kOkLeft, kButtonTop, kButtonWidth,
         kLineHeight, IDOK, kButton, q.ok);
  t.Item(BS_PUSHBUTTON | WS_TABSTOP, kCancelLeft, kButtonTop, kButtonWidth,
         kLineHeight, IDCANCEL, kButton, q.cancel);
  INT_PTR answer =
      DialogBoxIndirectParamW(GetModuleHandleW(nullptr), t.Data(), nullptr,
                              Proc, reinterpret_cast<LPARAM>(&q));
  if (answer != IDOK)
  {
    return std::nullopt;
  }
  return win::Utf8(q.text);
}

}  // namespace spanly::platform
