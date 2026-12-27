// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The menu bar item on macOS (NSStatusItem + NSMenu), built from the app's
// MenuItem model each time it opens; and the modal alert.
#include <CoreGraphics/CoreGraphics.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "platform/mac/appkit.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

using mac::ClassBuilder;
using mac::Cls;
using mac::Instance;
using mac::Make;
using mac::NsString;
using mac::Obj;
using mac::Owner;
using mac::Pool;
using mac::Ref;
using mac::Retain;
using mac::Sel;
using mac::Send;

namespace
{

class MacTray : public Tray
{
 public:
  explicit MacTray(std::function<std::vector<MenuItem>()> build)
      : build_(std::move(build))
  {
    Pool pool;
    target_ = Ref(Instance(TargetClass(), this));
    item_ = Ref(Retain(Send(Send(Cls("NSStatusBar"), "systemStatusBar"),
                            "statusItemWithLength:", -2.0)));
    menu_ = Ref(Make("NSMenu"));
    Send<void>(menu_.get(), "setAutoenablesItems:", NO);
    Send<void>(menu_.get(), "setDelegate:", target_.get());
    Send<void>(item_.get(), "setMenu:", menu_.get());
    // No subclass exists yet while constructing.
    MacTray::SetState(TrayState::kIdle, "");
  }

  MacTray(const MacTray&) = delete;
  MacTray& operator=(const MacTray&) = delete;
  ~MacTray() override
  {
    Send<void>(Send(Cls("NSStatusBar"), "systemStatusBar"),
               "removeStatusItem:", item_.get());
  }

  void SetState(TrayState state, const std::string& tip) override
  {
    bool first = !has_icon_;
    if (state == state_ && tip == tip_ && !first)
    {
      return;
    }
    Pool pool;
    Obj button = Send(item_.get(), "button");
    if (tip != tip_ || first)
    {
      tip_ = tip;
      std::string text = tip.empty() ? "Spanly" : "Spanly\n" + tip;
      Send<void>(button, "setToolTip:", NsString(text));
      // What VoiceOver reads for the icon, not just "Spanly".
      Send<void>(button, "setAccessibilityLabel:", NsString(text));
    }
    if (state == state_ && !first)
    {
      return;
    }
    state_ = state;
    has_icon_ = true;
    const char* symbol =
        state == TrayState::kWarning     ? "exclamationmark.triangle"
        : state == TrayState::kStreaming ? "rectangle.fill.on.rectangle.fill"
                                         : "rectangle.on.rectangle";
    Obj image = Send(Cls("NSImage"),
                     "imageWithSystemSymbolName:accessibilityDescription:",
                     NsString(symbol), NsString("Spanly"));
    Send<void>(image, "setTemplate:", YES);
    Send<void>(button, "setImage:", image);
  }

 private:
  void Rebuild()
  {
    Pool pool;
    Send<void>(menu_.get(), "removeAllItems");
    actions_.clear();
    Fill(menu_.get(), build_());
  }

  // NOLINTNEXTLINE(misc-no-recursion): as deep as the menu
  void Fill(Obj menu, const std::vector<MenuItem>& items)
  {
    for (const auto& it : items)
    {
      if (it.kind == MenuItem::Kind::kSeparator)
      {
        Send<void>(menu, "addItem:", Send(Cls("NSMenuItem"), "separatorItem"));
        continue;
      }
      bool action = it.kind == MenuItem::Kind::kAction;
      Obj item =
          Send(Send(Send(Cls("NSMenuItem"), "alloc"),
                    "initWithTitle:action:keyEquivalent:", NsString(it.title),
                    action ? Sel("fire:") : nullptr, NsString(it.key)),
               "autorelease");
      if (action)
      {
        Send<void>(item, "setTarget:", target_.get());
        Send<void>(item, "setTag:", static_cast<int64_t>(actions_.size()));
        actions_.push_back(it.action);
      }
      Send<void>(item, "setState:", static_cast<int64_t>(it.checked ? 1 : 0));
      Send<void>(item, "setEnabled:", static_cast<BOOL>(action && it.enabled));
      if (it.bold)
      {
        constexpr double kMenuFontSize = 13;  // points
        Obj font = Send(Cls("NSFont"), "boldSystemFontOfSize:", kMenuFontSize);
        Obj attrs =
            Send(Cls("NSDictionary"), "dictionaryWithObject:forKey:", font,
                 NsString("NSFont"));
        Obj title =
            Send(Send(Send(Cls("NSAttributedString"), "alloc"),
                      "initWithString:attributes:", NsString(it.title), attrs),
                 "autorelease");
        Send<void>(item, "setAttributedTitle:", title);
      }
      if (it.kind == MenuItem::Kind::kSubmenu)
      {
        Obj sub = Send(Make("NSMenu"), "autorelease");
        Send<void>(sub, "setAutoenablesItems:", NO);
        Fill(sub, it.children);
        Send<void>(item, "setSubmenu:", sub);
        Send<void>(item, "setEnabled:", YES);
      }
      Send<void>(menu, "addItem:", item);
    }
  }

  static Class TargetClass()
  {
    return ClassBuilder("SpanlyMenuTarget")
        .AddProtocol("NSMenuDelegate")
        .AddMethod(
            "menuNeedsUpdate:",
            +[](Obj self, SEL, Obj) { Owner<MacTray>(self)->Rebuild(); },
            "v@:@")
        .AddMethod(
            "fire:",
            +[](Obj self, SEL, Obj sender) {
              auto* t = Owner<MacTray>(self);
              auto tag = static_cast<size_t>(Send<int64_t>(sender, "tag"));
              if (tag < t->actions_.size() && t->actions_[tag])
              {
                // The menu may be rebuilt by the action.
                auto action = t->actions_[tag];
                action();
              }
            },
            "v@:@")
        .Build();
  }

  std::function<std::vector<MenuItem>()> build_;
  std::vector<std::function<void()>> actions_;
  Ref target_;
  Ref item_;
  Ref menu_;
  TrayState state_ = TrayState::kIdle;
  std::string tip_;  // the tooltip's text, under "Spanly"
  bool has_icon_ = false;
};

}  // namespace

std::unique_ptr<Tray> Tray::Create(std::function<std::vector<MenuItem>()> build)
{
  return std::make_unique<MacTray>(std::move(build));
}

bool Ask(const std::string& title, const std::string& message,
         const std::string& ok, const std::string& cancel)
{
  return Confirm(title, message, ok, cancel);
}

bool Confirm(const std::string& title, const std::string& message,
             const std::string& ok, const std::string& cancel,
             const std::shared_ptr<std::function<void()>>& close)
{
  Pool pool;
  Obj app = Send(Cls("NSApplication"), "sharedApplication");
  Send<void>(app, "activateIgnoringOtherApps:", YES);
  Ref alert(Make("NSAlert"));
  Send<void>(alert.get(), "setMessageText:", NsString(title));
  Send<void>(alert.get(), "setInformativeText:", NsString(message));
  Send(alert.get(), "addButtonWithTitle:", NsString(ok));
  if (!cancel.empty())
  {
    // AppKit gives Esc only to a button titled “Cancel” in its own language;
    // “Not Now”, “Later” and every translation answer it too.
    Obj no = Send(alert.get(), "addButtonWithTitle:", NsString(cancel));
    Send<void>(no, "setKeyEquivalent:", NsString("\033"));
  }
  // Blocks queued for the main thread still run while the alert is up, so one
  // of them can end it.
  if (close)
  {
    *close = [app] { Send<void>(app, "abortModal"); };
  }
  bool yes = Send<int64_t>(alert.get(), "runModal") == mac::kFirstButton;
  if (close)
  {
    *close = nullptr;
  }
  return yes;
}

void OpenFile(const std::string& path)
{
  Pool pool;
  Obj url = Send(Cls("NSURL"), "fileURLWithPath:", NsString(path));
  Send<BOOL>(Send(Cls("NSWorkspace"), "sharedWorkspace"), "openURL:", url);
}

}  // namespace spanly::platform
