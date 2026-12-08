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

/// The device a choice is about: the one that plays the sound and lends its
/// microphone (the first connected), else the one chosen last.
std::string DeviceName(const Controller& c) {
  if (auto p = c.Primary()) return p->Name();
  return c.settings().device_name().value_or("Android Device");
}

const std::vector<std::pair<std::string, std::string>>& Modes() {
  static const std::vector<std::pair<std::string, std::string>> kModes = {
      {"extend", "Extend (separate second screen)"},
      {"mirror", "Mirror (same as the main screen)"}};
  return kModes;
}

const std::vector<std::pair<std::string, std::string>>& Resolutions() {
#ifdef _WIN32
  // Windows scales by text size instead: Standard is half the pixels each way.
  static const std::vector<std::pair<std::string, std::string>> kResolutions = {
      {"auto", "Automatic"},
      {"retina", "Full (sharpest)"},
      {"standard", "Half (larger, lightest)"}};
#else
  static const std::vector<std::pair<std::string, std::string>> kResolutions = {
      {"auto", "Automatic"},
      {"retina", "Retina (sharpest)"},
      {"standard", "Standard (lightest)"}};
#endif
  return kResolutions;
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
                        "the Spanly app on the device first; it asks there "
                        "too. Both then remember each other, and the device "
                        "can also connect over Wi-Fi. You can change the "
                        "device later from the menu.",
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
  } else if (platform::LoginItemEnabled()) {
    // Again, so it opens this copy of Spanly (the one installed now, not an
    // older or moved one) the way this version does it.
    platform::SetLoginItem(true);
  }
  bool screen = platform::ScreenRecordingAllowed(),
       access = platform::AccessibilityAllowed();
  if (screen && access) return;
  std::string missing;
  if (!screen) {
    missing +=
        "• Screen Recording: to show your screen on your Android device\n";
  }
  if (!access) {
    missing +=
        "• Accessibility: to turn touches on the device into clicks and "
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
        "Waiting for " + s.device_name().value_or("your device"), true));
    m.push_back(
        MenuItem::Label("Connect it with USB; Spanly opens on it by itself"));
  } else if (streams.empty() && !paused) {
    m.push_back(MenuItem::Label("No device chosen", true));
    m.push_back(MenuItem::Label("Connect an Android tablet or phone with USB"));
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
    m.push_back(
        c_.Sharing()
            ? MenuItem::Item("Hide " + p->Name() + "’s Screen",
                             [this] { c_.HideTabletScreen(); })
            : MenuItem::Item("Show " + p->Name() + "’s Screen on Computer…",
                             [this] { c_.ShowTabletScreen(); }));
  }
  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Submenu("Device", TabletItems()));
  m.push_back(MenuItem::Submenu("Mode", ModeItems()));
  m.push_back(MenuItem::Submenu("Resolution", ResolutionItems()));
  if (platform::Supports(platform::Feature::kTextSize))
    m.push_back(MenuItem::Submenu("Text Size", TextSizeItems()));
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
  m.push_back(MenuItem::Submenu("Paired Devices", PairedItems()));
  std::string device = DeviceName(c_);
  if (platform::Supports(platform::Feature::kSound)) {
    m.push_back(MenuItem::Submenu("Sound", SoundItems(device)));
  }
  if (!platform::Supports(platform::Feature::kMicrophone)) {
  } else if (platform::MicrophoneInstalled()) {
    m.push_back(MenuItem::Item(
        "Use " + device + " as Microphone",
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
  if (platform::Supports(platform::Feature::kEncoderChoice)) {
    m.push_back(MenuItem::Submenu(
        "Encoder", Choices({{"auto", "Automatic (graphics card when it can)"},
                            {"cpu", "Processor (CPU)"}},
                           s.cpu_encoding() ? "cpu" : "auto",
                           [this](const std::string& v) {
                             bool cpu = v == "cpu";
                             if (cpu == c_.settings().cpu_encoding()) return;
                             c_.settings().set_cpu_encoding(cpu);
                             platform::SetCpuEncoding(cpu);
                             c_.RestartCapture();  // the display stays
                           })));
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

std::vector<MenuItem> Menu::SoundItems(const std::string& device) {
  const auto& s = c_.settings();
  std::string sound = s.sound() == Sound::kTablet ? "tablet"
                      : s.sound() == Sound::kBoth ? "both"
                      : s.sound() == Sound::kAuto ? "auto"
                                                  : "mac";
  std::vector<std::pair<std::string, std::string>> choices = {
      {"mac", "Computer Only"},
      {"both", "Computer and " + device},
      {"tablet", device + " Only (mutes the computer)"}};
  if (platform::Supports(platform::Feature::kAppSound))
    choices.emplace_back("auto", "Automatic (where each app’s window is)");
  return Choices(choices, sound, [this, sound](const std::string& v) {
    if (v == sound) return;
    c_.settings().set_sound(v == "tablet" ? Sound::kTablet
                            : v == "both" ? Sound::kBoth
                            : v == "auto" ? Sound::kAuto
                                          : Sound::kMac);
    c_.UpdateSpeakers();
    c_.RouteAppSound();
    c_.RestartCapture();  // with or without the computer's whole sound
  });
}

/// Each connected device's mode (it can also choose on its own screen), or with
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

/// Resolution, for each connected tablet (and for the next new one), or with
/// none connected, for new tablets.
std::vector<MenuItem> Menu::ResolutionItems() {
  std::vector<std::shared_ptr<TabletSession>> tablets;
  std::ranges::copy_if(c_.Sessions(), std::back_inserter(tablets),
                       [](const auto& s) { return s->link()->Connected(); });
  if (tablets.empty()) {
    return Choices(Resolutions(), QualityValue(c_.settings().quality()),
                   [this](const std::string& v) {
                     c_.settings().set_quality(QualityOf(v));
                   });
  }
  std::vector<MenuItem> items;
  for (const auto& s : tablets) {
    if (tablets.size() > 1) items.push_back(MenuItem::Label(s->Name(), true));
    std::weak_ptr<TabletSession> weak = s;
    auto choices = Choices(
        Resolutions(), QualityValue(c_.settings().QualityFor(s->Id())),
        [this, weak](const std::string& v) {
          auto s = weak.lock();
          if (!s) return;
          c_.settings().set_quality(QualityOf(v));  // and for the next one
          c_.SetDisplayOptions(s, QualityOf(v),
                               c_.settings().TextSizeFor(s->Id()));
        });
    items.insert(items.end(), choices.begin(), choices.end());
  }
  return items;
}

/// Text size of each connected tablet's screen (they keep it for next time).
std::vector<MenuItem> Menu::TextSizeItems() {
  std::vector<std::shared_ptr<TabletSession>> tablets;
  std::ranges::copy_if(
      c_.Sessions(), std::back_inserter(tablets),
      [](const auto& s) { return s->link()->Connected() && !s->Mirroring(); });
  std::vector<MenuItem> items;
  if (tablets.empty()) {
    items.push_back(
        MenuItem::Label("Connect a device in Extend mode to choose"));
    return items;
  }
  std::vector<std::pair<std::string, std::string>> sizes;
  for (int percent : kTextSizes) {
    sizes.emplace_back(
        std::to_string(percent),
        percent == 0 ? std::string("Automatic") : std::format("{}%", percent));
  }
  for (const auto& s : tablets) {
    if (tablets.size() > 1) items.push_back(MenuItem::Label(s->Name(), true));
    std::weak_ptr<TabletSession> weak = s;
    auto choices =
        Choices(sizes, std::to_string(c_.settings().TextSizeFor(s->Id())),
                [this, weak](const std::string& v) {
                  auto s = weak.lock();
                  if (!s) return;
                  c_.SetDisplayOptions(s, c_.settings().QualityFor(s->Id()),
                                       std::stoi(v));
                });
    items.insert(items.end(), choices.begin(), choices.end());
  }
  return items;
}

/// Each paired device, to forget on its own; pairing one by code; forgetting
/// them all.
std::vector<MenuItem> Menu::PairedItems() {
  std::vector<MenuItem> items;
  auto devices = c_.PairedList();
  if (devices.empty()) {
    items.push_back(MenuItem::Label("No paired devices yet"));
    items.push_back(
        MenuItem::Label("Plug one in and choose it, or pair one by code"));
  }
  for (const auto& d : devices) {
    std::string id = d.id;
    std::string name = d.name.empty() ? "Android device" : d.name;
    items.push_back(MenuItem::Submenu(
        name, {MenuItem::Item("Forget This Device…", [this, id, name] {
          if (platform::Ask(
                  std::format("Forget “{}”?", name),
                  std::format("“{}” is disconnected and must pair again "
                              "before it connects over Wi-Fi, and be chosen "
                              "again before Spanly uses it on the cable.",
                              name),
                  "Forget Device", "Cancel")) {
            c_.ForgetDevice(id);
          }
        })}));
  }
  items.push_back(MenuItem::Separator());
  items.push_back(MenuItem::Item(
      "Pair a Device over Wi-Fi…", [this] { c_.OpenPairing(); }, false,
      !c_.PairingOpen()));
  if (!devices.empty()) {
    items.push_back(MenuItem::Item("Forget All Devices…", [this] {
      if (platform::Ask("Forget every paired device?",
                        "They are disconnected and must each pair again "
                        "before they connect over Wi-Fi, or be chosen again "
                        "for the cable.",
                        "Forget All", "Cancel")) {
        c_.ForgetAllDevices();
      }
    }));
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
