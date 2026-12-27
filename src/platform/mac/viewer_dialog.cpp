// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// What the Mac can do as a viewer of another computer's screen, beside its
// window (viewer_window.cpp): hardware HEVC, and asking for an address.
#include <CoreGraphics/CoreGraphics.h>
#include <CoreMedia/CoreMedia.h>
#include <VideoToolbox/VideoToolbox.h>

#include <optional>
#include <string>

#include "platform/mac/appkit.hpp"
#include "platform/mac/objc.hpp"
#include "platform/viewer.hpp"

namespace spanly::platform
{

using mac::Cls;
using mac::Make;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::ToString;

bool DecodesHevc()
{
  return VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC) != 0;
}

std::optional<std::string> AskText(const std::string& title,
                                   const std::string& message,
                                   const std::string& initial,
                                   const std::string& ok,
                                   const std::string& cancel)
{
  Pool pool;
  Send<void>(Send(Cls("NSApplication"), "sharedApplication"),
             "activateIgnoringOtherApps:", YES);
  Ref alert(Make("NSAlert"));
  Send<void>(alert.get(), "setMessageText:", NsString(title));
  Send<void>(alert.get(), "setInformativeText:", NsString(message));
  Send(alert.get(), "addButtonWithTitle:", NsString(ok));
  Send(alert.get(), "addButtonWithTitle:", NsString(cancel));
  // points
  constexpr double kFieldWidth = 300;
  constexpr double kFieldHeight = 24;
  Obj field =
      Send(Send(Send(Cls("NSTextField"), "alloc"),
                "initWithFrame:", CGRectMake(0, 0, kFieldWidth, kFieldHeight)),
           "autorelease");
  Send<void>(field, "setStringValue:", NsString(initial));
  // What VoiceOver reads for the text box: the dialog's title.
  Send<void>(field, "setAccessibilityLabel:", NsString(title));
  Send<void>(alert.get(), "setAccessoryView:", field);
  Send<void>(Send(alert.get(), "window"), "setInitialFirstResponder:", field);
  if (Send<int64_t>(alert.get(), "runModal") != mac::kFirstButton)
  {
    return std::nullopt;
  }
  return ToString(Send(field, "stringValue"));
}

}  // namespace spanly::platform
