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

namespace spanly::platform {

namespace {

constexpr WORD kEdit = 100;
// Predefined window classes in a dialog template.
constexpr WORD kButton = 0x0080, kEditClass = 0x0081, kStatic = 0x0082;

struct Question {
  std::wstring title, message, text, ok, cancel;
};

/// The template in a buffer: WORD-sized fields, DWORD-aligned items.
class Template {
 public:
  void Word(WORD w) {
    bytes_.push_back(static_cast<uint8_t>(w & 0xFF));
    bytes_.push_back(static_cast<uint8_t>(w >> 8));
  }
  void Text(const std::wstring& s) {
    for (wchar_t c : s) Word(static_cast<WORD>(c));
    Word(0);
  }
  void Align() {
    while (bytes_.size() % 4 != 0) bytes_.push_back(0);
  }
  template <class T>
  void Raw(const T& v) {
    const auto* p = reinterpret_cast<const uint8_t*>(&v);
    bytes_.insert(bytes_.end(), p, p + sizeof v);
  }
  void Item(DWORD style, int16_t x, int16_t y, int16_t cx, int16_t cy, WORD id,
            WORD cls, const std::wstring& text) {
    Align();
    DLGITEMTEMPLATE item{style | WS_CHILD | WS_VISIBLE, 0, x, y, cx, cy, id};
    Raw(item);
    Word(0xFFFF);
    Word(cls);
    Text(text);
    Word(0);  // no creation data
  }
  const DLGTEMPLATE* Data() const {
    return reinterpret_cast<const DLGTEMPLATE*>(bytes_.data());
  }

 private:
  std::vector<uint8_t> bytes_;
};

INT_PTR CALLBACK Proc(HWND dialog, UINT msg, WPARAM w, LPARAM l) {
  switch (msg) {
    case WM_INITDIALOG: {
      auto* q = reinterpret_cast<Question*>(l);
      SetWindowLongPtrW(dialog, DWLP_USER, l);
      SetDlgItemTextW(dialog, kEdit, q->text.c_str());
      SetForegroundWindow(dialog);
      return TRUE;  // the text box (first tab stop) gets the focus
    }
    case WM_COMMAND:
      if (LOWORD(w) == IDOK) {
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
      if (LOWORD(w) == IDCANCEL) {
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
                                   const std::string& cancel) {
  Question q{win::Wide(title), win::Wide(message), win::Wide(initial),
             win::Wide(ok), win::Wide(cancel)};
  Template t;
  DLGTEMPLATE head{DS_MODALFRAME | DS_CENTER | DS_SETFONT | WS_POPUP |
                       WS_CAPTION | WS_SYSMENU,
                   0,
                   4,
                   0,
                   0,
                   280,
                   112};
  t.Raw(head);
  t.Word(0);  // no menu
  t.Word(0);  // the standard dialog class
  t.Text(q.title);
  t.Word(9);  // the font, in points
  t.Text(L"Segoe UI");
  t.Item(0, 7, 7, 266, 56, 0xFFFF, kStatic, q.message);
  t.Item(ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 7, 68, 266, 14, kEdit,
         kEditClass, L"");
  t.Item(BS_DEFPUSHBUTTON | WS_TABSTOP, 169, 90, 50, 14, IDOK, kButton, q.ok);
  t.Item(BS_PUSHBUTTON | WS_TABSTOP, 223, 90, 50, 14, IDCANCEL, kButton,
         q.cancel);
  INT_PTR answer =
      DialogBoxIndirectParamW(GetModuleHandleW(nullptr), t.Data(), nullptr,
                              Proc, reinterpret_cast<LPARAM>(&q));
  if (answer != IDOK) return std::nullopt;
  return win::Utf8(q.text);
}

}  // namespace spanly::platform
