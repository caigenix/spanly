// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/menu.hpp"

#include <algorithm>
#include <format>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "app/host/controller.hpp"
#include "app/host/session.hpp"
#include "app/i18n.hpp"
#include "app/menu_choices.hpp"
#include "app/updater.hpp"
#include "app/viewer/viewer.hpp"
#include "platform/platform.hpp"
#include "spanly/version.hpp"

namespace spanly {

using platform::MenuItem;

namespace {

const char* ModeValue(Mode m) {
  return m == Mode::kMirror ? "mirror" : "extend";
}

Mode ModeOf(const std::string& value) {
  return value == "mirror" ? Mode::kMirror : Mode::kExtend;
}

/// The device a choice is about: the one that plays the sound and lends its
/// microphone (the first connected), else the one chosen last.
std::string DeviceName(const Controller& c, const Settings& settings) {
  if (auto p = c.Primary()) return p->Name();
  // TRANSLATORS: the device's name until it has one, in “Use {} as
  // Microphone”, “Computer and {}” and “{} Only (mutes the computer)”.
  return settings.device_name().value_or(Tr("Your Device"));
}

std::vector<std::pair<std::string, std::string>> Modes() {
  static const std::vector<std::pair<std::string, std::string>> kModes = {
      {"extend", "Extend (separate second screen)"},
      {"mirror", "Mirror (same as the main screen)"}};
  return Translated(kModes);
}

}  // namespace

Menu::Menu(const Options& opts, Settings& settings, Controller& controller,
           Updater& updater, Viewer& viewer, const MakeTray& make_tray)
    : opts_(opts),
      settings_(settings),
      c_(controller),
      updater_(updater),
      viewer_(viewer) {
  tray_ = make_tray([this] { return Build(); });
  Tick();
}

void Menu::Tick() {
  bool permissions =
      platform::ScreenRecordingAllowed() && platform::AccessibilityAllowed();
  tray_->SetState(!permissions ? platform::TrayState::kWarning
                  : c_.StreamStatus().empty()
                      ? platform::TrayState::kIdle
                      : platform::TrayState::kStreaming);
  // With no device chosen, offer the first Android device that shows up.
  if (c_.ChosenSerial().empty()) {
    for (const auto& t : c_.UsbDevices()) {
      if (!offered_.insert(t.serial).second) continue;
      if (platform::Ask(Trf("Use “{}” as a second screen?", t.name),
                        Tr("Spanly will switch it into USB accessory mode and "
                           "show a second screen on it. Install "
                           "the Spanly app on the device first; it asks there "
                           "too. Both then remember each other, and the device "
                           "can also connect over Wi-Fi. You can change the "
                           "device later from the menu."),
                        Tr("Use as Second Screen"), Tr("Not Now"))) {
        c_.ChooseDevice(t);
      }
      break;
    }
  }
  platform::RunAfter(2, [this] { Tick(); });
}

void Menu::OnboardIfNeeded() {
  if (!settings_.onboarded()) {
    settings_.set_onboarded(true);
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
        Tr("• Screen Recording: to show your screen on your device") + "\n";
  }
  if (!access) {
    missing += Tr("• Accessibility: to turn touches on the device into clicks "
                  "and scrolls") +
               "\n";
  }
  platform::RunAfter(0.5, [missing, screen, access] {
    if (!platform::Ask(Tr("Spanly needs your permission"),
                       missing + "\n" +
                           Tr("Turn Spanly on in the System Settings pages "
                              "that open next. If macOS asks to quit and "
                              "reopen Spanly, choose Quit & Reopen."),
                       Tr("Open System Settings"), Tr("Later"))) {
      return;
    }
    if (!screen) platform::RequestScreenRecording();
    if (!access) platform::RequestAccessibility();
  });
}

std::vector<MenuItem> Menu::Build() {
  const Settings& s = settings_;
  std::vector<MenuItem> m;

  // Status
  auto streams = c_.StreamStatus();
  for (const auto& [device, detail] : streams) {
    m.push_back(MenuItem::Label(Trf("Streaming to {}", device), true));
    m.push_back(MenuItem::Label(detail));
  }
  for (const auto& session : c_.Sessions()) {
    if (!session->Paused()) continue;
    std::weak_ptr<DeviceSession> weak = session;
    m.push_back(
        MenuItem::Label(Trf("Sharing to {} stopped", session->Name()), true));
    m.push_back(MenuItem::Item(Tr("Resume Sharing"), [weak] {
      if (auto s = weak.lock()) s->Resume();
    }));
  }
  bool paused = std::ranges::any_of(c_.Sessions(),
                                    [](const auto& s) { return s->Paused(); });
  if (streams.empty() && !paused && !c_.ChosenSerial().empty()) {
    // TRANSLATORS: the device's name until it has one, in “Waiting for {}”.
    std::string device = s.device_name().value_or(Tr("your device"));
    m.push_back(MenuItem::Label(Trf("Waiting for {}", device), true));
    m.push_back(MenuItem::Label(
        Tr("Connect it with USB; Spanly opens on it by itself")));
  } else if (streams.empty() && !paused) {
    m.push_back(MenuItem::Label(Tr("No device chosen"), true));
    m.push_back(MenuItem::Label(
        Tr("Connect a device with USB, or pair one over Wi-Fi")));
  }

  // Permissions
  if (!platform::ScreenRecordingAllowed() || !platform::AccessibilityAllowed())
    m.push_back(MenuItem::Separator());
  if (!platform::ScreenRecordingAllowed()) {
    m.push_back(MenuItem::Item(Tr("⚠︎ Allow Screen Recording…"),
                               [] { platform::RequestScreenRecording(); }));
  }
  if (!platform::AccessibilityAllowed()) {
    m.push_back(MenuItem::Item(Tr("⚠︎ Allow Accessibility (for touch)…"),
                               [] { platform::RequestAccessibility(); }));
  }

  if (auto p = c_.Primary();
      p && p->link()->Connected() &&
      platform::Supports(platform::Feature::kDeviceWindow)) {
    m.push_back(MenuItem::Separator());
    m.push_back(
        c_.Sharing()
            ? MenuItem::Item(Trf("Hide {}’s Screen", p->Name()),
                             [this] { c_.HideDeviceScreen(); })
            : MenuItem::Item(Trf("Show {}’s Screen on Computer…", p->Name()),
                             [this] { c_.ShowDeviceScreen(); }));
  }
  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Submenu(Tr("Device"), DeviceItems()));
  // Without extend mode every device mirrors, and there is nothing to place.
  bool extend = platform::Supports(platform::Feature::kExtend);
  if (extend) m.push_back(MenuItem::Submenu(Tr("Mode"), ModeItems()));
  m.push_back(MenuItem::Submenu(Tr("Resolution"), ResolutionItems()));
  if (platform::Supports(platform::Feature::kTextSize))
    m.push_back(MenuItem::Submenu(Tr("Text Size"), TextSizeItems()));
  m.push_back(MenuItem::Submenu(Tr("Frame Rate"), FrameRateItems()));
  if (platform::Supports(platform::Feature::kNativeTouch))
    m.push_back(MenuItem::Submenu(Tr("Touch Input"), TouchItems()));
  if (extend) {
    m.push_back(MenuItem::Submenu(
        Tr("Position"),
        Choices(
            Translated({{"right", "Right"},
                        {"left", "Left"},
                        {"above", "Above"},
                        {"below", "Below"},
                        {"keep", "Don't Move (arrange in System Settings)"}}),
            s.position(), [this](const std::string& v) {
              settings_.set_position(v);
              c_.ApplySettings(false);
            })));
  }
  m.push_back(MenuItem::Item(
      Tr("Allow Wi-Fi Connection"), [this] { c_.SetWifi(!settings_.wifi()); },
      s.wifi()));
  m.push_back(MenuItem::Submenu(Tr("Paired Devices"), PairedItems()));
  m.push_back(MenuItem::Submenu(Tr("Show Another Computer's Screen"),
                                viewer_.MenuItems()));
  std::string device = DeviceName(c_, settings_);
  if (platform::Supports(platform::Feature::kSound)) {
    m.push_back(MenuItem::Submenu(Tr("Sound"), SoundItems(device)));
  }
  if (!platform::Supports(platform::Feature::kMicrophone)) {
  } else if (platform::MicrophoneInstalled()) {
    m.push_back(MenuItem::Item(
        Trf("Use {} as Microphone", device),
        [this] {
          settings_.set_device_microphone(!settings_.device_microphone());
          c_.UpdateMicrophone();
        },
        s.device_microphone()));
  } else {
    m.push_back(MenuItem::Item(Tr("Install Spanly Microphone…"),
                               [] { platform::InstallMicrophone(); }));
  }
  if (platform::Supports(platform::Feature::kEncoderChoice)) {
    m.push_back(MenuItem::Submenu(
        Tr("Encoder"),
        Choices(Translated({{"auto", "Automatic (graphics card when it can)"},
                            {"cpu", "Processor (CPU)"}}),
                s.cpu_encoding() ? "cpu" : "auto",
                [this](const std::string& v) {
                  bool cpu = v == "cpu";
                  if (cpu == settings_.cpu_encoding()) return;
                  settings_.set_cpu_encoding(cpu);
                  platform::SetCpuEncoding(cpu);
                  c_.RestartCapture();  // the display stays
                })));
  }
  m.push_back(MenuItem::Item(
      Tr("Return Pointer After Touch"),
      [this] {
        settings_.set_restore_cursor(!settings_.restore_cursor());
        c_.ApplySettings(false);
      },
      s.restore_cursor()));

  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Item(
      Tr("Open at Login"),
      [] { platform::SetLoginItem(!platform::LoginItemEnabled()); },
      platform::LoginItemEnabled()));
  std::vector<MenuItem> updates = updater_.MenuItems();
  m.insert(m.end(), std::make_move_iterator(updates.begin()),
           std::make_move_iterator(updates.end()));
  m.push_back(MenuItem::Item(
      Tr("Show Log"), [] { platform::OpenFile(platform::LogFilePath()); }));
  m.push_back(MenuItem::Label(Trf("Version {}", kVersion)));
  m.push_back(MenuItem::Separator());
  MenuItem quit = MenuItem::Item(Tr("Quit Spanly"), [] { platform::Quit(); });
  quit.key = "q";
  m.push_back(quit);
  return m;
}

std::vector<MenuItem> Menu::SoundItems(const std::string& device) {
  const Settings& s = settings_;
  std::string sound = s.sound() == Sound::kDevice ? "device"
                      : s.sound() == Sound::kBoth ? "both"
                      : s.sound() == Sound::kAuto ? "auto"
                                                  : "mac";
  std::vector<std::pair<std::string, std::string>> choices = {
      {"mac", Tr("Computer Only")},
      {"both", Trf("Computer and {}", device)},
      {"device", Trf("{} Only (mutes the computer)", device)}};
  if (platform::Supports(platform::Feature::kAppSound))
    choices.emplace_back("auto", Tr("Automatic (where each app’s window is)"));
  return Choices(choices, sound, [this, sound](const std::string& v) {
    if (v == sound) return;
    settings_.set_sound(v == "device" ? Sound::kDevice
                        : v == "both" ? Sound::kBoth
                        : v == "auto" ? Sound::kAuto
                                      : Sound::kMac);
    c_.UpdateSpeakers();
    c_.RouteAppSound();
    c_.RestartCapture();  // with or without the computer's whole sound
  });
}

/// Each connected device's mode (it can also choose on its own screen), or with
/// none connected, the mode new devices start in: the one chosen last.
std::vector<MenuItem> Menu::ModeItems() {
  std::vector<std::shared_ptr<DeviceSession>> devices;
  std::ranges::copy_if(c_.Sessions(), std::back_inserter(devices),
                       [](const auto& s) { return s->link()->Connected(); });
  if (devices.empty()) {
    return Choices(
        Modes(), ModeValue(settings_.mode()),
        [this](const std::string& v) { settings_.set_mode(ModeOf(v)); });
  }
  std::vector<MenuItem> items;
  for (const auto& s : devices) {
    if (devices.size() > 1) items.push_back(MenuItem::Label(s->Name(), true));
    std::weak_ptr<DeviceSession> weak = s;
    auto choices =
        Choices(Modes(), ModeValue(settings_.ModeFor(s->Id())),
                [this, weak](const std::string& v) {
                  auto s = weak.lock();
                  if (!s) return;
                  settings_.set_mode(ModeOf(v));  // and for the next new device
                  c_.SetMode(s, ModeOf(v));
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
    items.push_back(MenuItem::Label(Tr("No paired devices yet")));
    items.push_back(
        MenuItem::Label(Tr("Plug one in and choose it, or pair one by code")));
  }
  for (const auto& d : devices) {
    std::string id = d.id;
    std::string name = d.name.empty() ? Tr("Unnamed device") : d.name;
    items.push_back(MenuItem::Submenu(
        name, {MenuItem::Item(Tr("Forget This Device…"), [this, id, name] {
          if (platform::Ask(Trf("Forget “{}”?", name),
                            Trf("“{}” is disconnected and must pair again "
                                "before it connects over Wi-Fi, and be chosen "
                                "again before Spanly uses it on the cable.",
                                name),
                            Tr("Forget Device"), Tr("Cancel"))) {
            c_.ForgetDevice(id);
          }
        })}));
  }
  items.push_back(MenuItem::Separator());
  items.push_back(MenuItem::Item(
      Tr("Pair a Device over Wi-Fi…"), [this] { c_.OpenPairing(); }, false,
      !c_.PairingOpen()));
  if (!devices.empty()) {
    items.push_back(MenuItem::Item(Tr("Forget All Devices…"), [this] {
      if (platform::Ask(Tr("Forget every paired device?"),
                        Tr("They are disconnected and must each pair again "
                           "before they connect over Wi-Fi, or be chosen again "
                           "for the cable."),
                        Tr("Forget All"), Tr("Cancel"))) {
        c_.ForgetAllDevices();
      }
    }));
  }
  return items;
}

std::vector<MenuItem> Menu::DeviceItems() {
  std::string chosen = c_.ChosenSerial();
  std::vector<MenuItem> items;
  bool found = false;
  for (const auto& t : c_.UsbDevices()) {
    found = found || t.serial == chosen;
    items.push_back(MenuItem::Item(
        t.name, [this, t] { c_.ChooseDevice(t); }, t.serial == chosen));
  }
  if (!chosen.empty() && !found) {
    items.insert(items.begin(),
                 MenuItem::Item(Trf("{} (not connected)",
                                    settings_.device_name().value_or(chosen)),
                                {}, true, false));
  }
  if (items.empty()) {
    items.push_back(
        MenuItem::Item(Tr("No devices connected"), {}, false, false));
  }
  return items;
}

}  // namespace spanly
