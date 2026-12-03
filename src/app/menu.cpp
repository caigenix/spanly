// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/menu.hpp"

#include <algorithm>
#include <format>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "app/controller.hpp"
#include "app/session.hpp"
#include "platform/platform.hpp"
#include "spanly/version.hpp"

namespace spanly {

using platform::MenuItem;

namespace {

std::vector<MenuItem> Choices(
    const std::vector<std::pair<std::string, std::string>>& options,
    const std::string& current,
    const std::function<void(const std::string&)>& choose) {
  std::vector<MenuItem> items;
  items.reserve(options.size());
  for (const auto& [value, title] : options) {
    // Std::function owns it (analyzer false positive)
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    std::function<void()> pick = [choose, value] { choose(value); };
    // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    items.push_back(MenuItem::Item(title, std::move(pick), value == current));
  }
  return items;
}

const char* ModeValue(Mode m) {
  return m == Mode::kMirror ? "mirror" : "extend";
}

Mode ModeOf(const std::string& value) {
  return value == "mirror" ? Mode::kMirror : Mode::kExtend;
}

const std::vector<std::pair<std::string, std::string>>& Modes() {
  static const std::vector<std::pair<std::string, std::string>> kModes = {
      {"extend", "Extend (separate second screen)"},
      {"mirror", "Mirror (same as the main screen)"}};
  return kModes;
}

}  // namespace

Menu::Menu(Controller& controller) : c_(controller) {
  tray_ = platform::Tray::Create([this] { return Build(); });
  Tick();
}

void Menu::Tick() {
  bool permissions =
      platform::ScreenRecordingAllowed() && platform::AccessibilityAllowed();
  tray_->SetState(!permissions ? platform::TrayState::kWarning
                  : c_.StreamStatus().empty()
                      ? platform::TrayState::kIdle
                      : platform::TrayState::kStreaming);
  // With no tablet chosen, offer the first Android device that shows up.
  if (c_.ChosenSerial().empty()) {
    for (const auto& t : c_.Tablets()) {
      if (!offered_.insert(t.serial).second) continue;
      if (platform::Ask(std::format("Use “{}” as a second screen?", t.name),
                        "Spanly will switch it into USB accessory mode and "
                        "show a second screen on it. Install "
                        "the Spanly app on the device first. You can change "
                        "the device later from the menu.",
                        "Use as Second Screen", "Not Now")) {
        c_.ChooseTablet(t);
      }
      break;
    }
  }
  platform::RunAfter(2, [this] { Tick(); });
}

void Menu::OnboardIfNeeded() {
  auto& store = platform::Store::Shared();
  if (!store.Boolean("onboarded").value_or(false)) {
    store.Set("onboarded", true);
    // Open at login by default; toggle in the menu.
    platform::SetLoginItem(true);
  }
  bool screen = platform::ScreenRecordingAllowed(),
       access = platform::AccessibilityAllowed();
  if (screen && access) return;
  std::string missing;
  if (!screen)
    missing += "• Screen Recording: to show your screen on the tablet\n";
  if (!access) {
    missing +=
        "• Accessibility: to turn touches on the tablet into clicks and "
        "scrolls\n";
  }
  platform::RunAfter(0.5, [missing, screen, access] {
    if (!platform::Ask("Spanly needs your permission",
                       missing +
                           "\nTurn Spanly on in the System Settings pages that "
                           "open next. If macOS asks "
                           "to quit and reopen Spanly, choose Quit & Reopen.",
                       "Open System Settings", "Later")) {
      return;
    }
    if (!screen) platform::RequestScreenRecording();
    if (!access) platform::RequestAccessibility();
  });
}

std::vector<MenuItem> Menu::Build() {
  const auto& s = c_.settings();
  std::vector<MenuItem> m;

  // Status
  auto streams = c_.StreamStatus();
  for (const auto& [tablet, detail] : streams) {
    m.push_back(MenuItem::Label("Streaming to " + tablet, true));
    m.push_back(MenuItem::Label(detail));
  }
  for (const auto& session : c_.Sessions()) {
    if (!session->Paused()) continue;
    std::weak_ptr<TabletSession> weak = session;
    m.push_back(
        MenuItem::Label("Sharing to " + session->Name() + " stopped", true));
    m.push_back(MenuItem::Item("Resume Sharing", [weak] {
      if (auto s = weak.lock()) s->Resume();
    }));
  }
  bool paused = std::ranges::any_of(c_.Sessions(),
                                    [](const auto& s) { return s->Paused(); });
  if (streams.empty() && !paused && !c_.ChosenSerial().empty()) {
    m.push_back(MenuItem::Label(
        "Waiting for " + s.device_name().value_or("the tablet"), true));
    m.push_back(
        MenuItem::Label("Connect it with USB; Spanly opens on it by itself"));
  } else if (streams.empty() && !paused) {
    m.push_back(MenuItem::Label("No tablet chosen", true));
    m.push_back(MenuItem::Label("Connect an Android tablet with USB"));
  }

  // Permissions
  if (!platform::ScreenRecordingAllowed() || !platform::AccessibilityAllowed())
    m.push_back(MenuItem::Separator());
  if (!platform::ScreenRecordingAllowed()) {
    m.push_back(MenuItem::Item("⚠︎ Allow Screen Recording…",
                               [] { platform::RequestScreenRecording(); }));
  }
  if (!platform::AccessibilityAllowed()) {
    m.push_back(MenuItem::Item("⚠︎ Allow Accessibility (for touch)…",
                               [] { platform::RequestAccessibility(); }));
  }

  if (auto p = c_.Primary();
      p && p->link()->Connected() &&
      platform::Supports(platform::Feature::kTabletWindow)) {
    m.push_back(MenuItem::Separator());
    m.push_back(c_.Sharing()
                    ? MenuItem::Item("Hide Tablet Screen",
                                     [this] { c_.HideTabletScreen(); })
                    : MenuItem::Item("Show Tablet Screen on Computer…",
                                     [this] { c_.ShowTabletScreen(); }));
  }
  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Submenu("Tablet", TabletItems()));
  m.push_back(MenuItem::Submenu("Mode", ModeItems()));
  std::string quality = s.quality() == Quality::kRetina     ? "retina"
                        : s.quality() == Quality::kStandard ? "standard"
                                                            : "auto";
  m.push_back(MenuItem::Submenu(
      "Resolution", Choices({{"auto", "Automatic"},
                             {"retina", "Retina (sharpest)"},
                             {"standard", "Standard (lightest)"}},
                            quality, [this, quality](const std::string& v) {
                              if (v == quality) return;
                              c_.settings().set_quality(
                                  v == "retina"     ? Quality::kRetina
                                  : v == "standard" ? Quality::kStandard
                                                    : Quality::kAuto);
                              c_.ApplySettings(true);
                            })));
  m.push_back(MenuItem::Submenu(
      "Position", Choices({{"right", "Right"},
                           {"left", "Left"},
                           {"above", "Above"},
                           {"below", "Below"},
                           {"keep", "Don't Move (arrange in System Settings)"}},
                          s.position(), [this](const std::string& v) {
                            c_.settings().set_position(v);
                            c_.ApplySettings(false);
                          })));
  m.push_back(MenuItem::Item(
      "Allow Wi-Fi Connection", [this] { c_.SetWifi(!c_.settings().wifi()); },
      s.wifi()));
  if (s.wifi()) {
    m.push_back(MenuItem::Label(
        "  Tablets plugged in once can then connect wirelessly"));
    m.push_back(MenuItem::Item("  Forget Paired Tablets",
                               [this] { c_.ForgetPairedTablets(); }));
  }
  std::string sound = s.sound() == Sound::kTablet ? "tablet"
                      : s.sound() == Sound::kBoth ? "both"
                                                  : "mac";
  if (platform::Supports(platform::Feature::kSound)) {
    m.push_back(MenuItem::Submenu(
        "Sound", Choices({{"mac", "Computer Only"},
                          {"both", "Computer and Tablet"},
                          {"tablet", "Tablet Only (mutes the computer)"}},
                         sound, [this, sound](const std::string& v) {
                           // Sound capture on/off.
                           bool capture = (sound == "mac") != (v == "mac");
                           c_.settings().set_sound(v == "tablet"
                                                       ? Sound::kTablet
                                                   : v == "both" ? Sound::kBoth
                                                                 : Sound::kMac);
                           c_.UpdateSpeakers();
                           if (capture) c_.RestartCapture();
                         })));
  }
  if (!platform::Supports(platform::Feature::kMicrophone)) {
  } else if (platform::MicrophoneInstalled()) {
    m.push_back(MenuItem::Item(
        "Use Tablet as Microphone",
        [this] {
          c_.settings().set_tablet_microphone(
              !c_.settings().tablet_microphone());
          c_.UpdateMicrophone();
        },
        s.tablet_microphone()));
  } else {
    m.push_back(MenuItem::Item("Install Spanly Microphone…",
                               [] { platform::InstallMicrophone(); }));
  }
  m.push_back(MenuItem::Item(
      "Return Pointer After Touch",
      [this] {
        c_.settings().set_restore_cursor(!c_.settings().restore_cursor());
        c_.ApplySettings(false);
      },
      s.restore_cursor()));

  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Item(
      "Open at Login",
      [] { platform::SetLoginItem(!platform::LoginItemEnabled()); },
      platform::LoginItemEnabled()));
  m.push_back(MenuItem::Item(
      "Show Log", [] { platform::OpenFile(platform::LogFilePath()); }));
  m.push_back(MenuItem::Label("Version " + std::string(kVersion)));
  m.push_back(MenuItem::Separator());
  MenuItem quit = MenuItem::Item("Quit Spanly", [] { platform::Quit(); });
  quit.key = "q";
  m.push_back(quit);
  return m;
}

/// Each connected tablet's mode (it can also choose on the tablet), or with
/// none connected, the mode new tablets start in: the one chosen last.
std::vector<MenuItem> Menu::ModeItems() {
  std::vector<std::shared_ptr<TabletSession>> tablets;
  std::ranges::copy_if(c_.Sessions(), std::back_inserter(tablets),
                       [](const auto& s) { return s->link()->Connected(); });
  if (tablets.empty()) {
    return Choices(
        Modes(), ModeValue(c_.settings().mode()),
        [this](const std::string& v) { c_.settings().set_mode(ModeOf(v)); });
  }
  std::vector<MenuItem> items;
  for (const auto& s : tablets) {
    if (tablets.size() > 1) items.push_back(MenuItem::Label(s->Name(), true));
    std::weak_ptr<TabletSession> weak = s;
    auto choices = Choices(
        Modes(), ModeValue(c_.settings().ModeFor(s->Id())),
        [this, weak](const std::string& v) {
          auto s = weak.lock();
          if (!s) return;
          c_.settings().set_mode(ModeOf(v));  // and for the next new tablet
          c_.SetMode(s, ModeOf(v));
        });
    items.insert(items.end(), choices.begin(), choices.end());
  }
  return items;
}

std::vector<MenuItem> Menu::TabletItems() {
  std::string chosen = c_.ChosenSerial();
  std::vector<MenuItem> items;
  bool found = false;
  for (const auto& t : c_.Tablets()) {
    found = found || t.serial == chosen;
    items.push_back(MenuItem::Item(
        t.name, [this, t] { c_.ChooseTablet(t); }, t.serial == chosen));
  }
  if (!chosen.empty() && !found) {
    items.insert(items.begin(),
                 MenuItem::Item(c_.settings().device_name().value_or(chosen) +
                                    " (not connected)",
                                {}, true, false));
  }
  if (items.empty()) {
    items.push_back(
        MenuItem::Item("No Android devices connected", {}, false, false));
  }
  return items;
}

}  // namespace spanly
