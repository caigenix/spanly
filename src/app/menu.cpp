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

namespace spanly
{

using platform::MenuItem;
using platform::Placement;

namespace
{

/// The device a choice is about: the one that plays the sound and lends its
/// microphone (the first connected), else the one chosen last.
std::string DeviceName(const Controller& c, const Settings& settings,
                       const Language& text)
{
  if (auto p = c.Primary())
  {
    return p->Name();
  }
  // TRANSLATORS: the device's name until it has one, in “Use {} as
  // Microphone”, “Computer and {}” and “{} Only (mutes the computer)”.
  return settings.device_name().value_or(text.Tr("Your Device"));
}

ChoiceList<Mode> Modes(const Language& text)
{
  return {{Mode::kExtend, text.Tr("Extend (separate second screen)")},
          {Mode::kMirror, text.Tr("Mirror (same as the main screen)")}};
}

}  // namespace

Menu::Menu(const Options& opts, Settings& settings, Controller& controller,
           Updater& updater, Viewer& viewer, Language text,
           const MakeTray& make_tray)
    : opts_(opts),
      settings_(settings),
      c_(controller),
      updater_(updater),
      viewer_(viewer),
      text_(text)
{
  tray_ = make_tray([this] { return Build(); });
  Tick();
}

void Menu::Tick()
{
  bool permissions =
      platform::ScreenRecordingAllowed() && platform::AccessibilityAllowed();
  tray_->SetState(!permissions                ? platform::TrayState::kWarning
                  : c_.StreamStatus().empty() ? platform::TrayState::kIdle
                                              : platform::TrayState::kStreaming,
                  TrayTip(permissions));
  // With no device chosen, offer the first Android device that shows up.
  if (c_.ChosenSerial().empty())
  {
    for (const auto& t : c_.UsbDevices())
    {
      if (!offered_.insert(t.serial).second)
      {
        continue;
      }
      if (platform::Ask(
              text_.Trf("Use “{}” as a second screen?", t.name),
              text_.Tr("Spanly will switch it into USB accessory mode and "
                       "show a second screen on it. Install "
                       "the Spanly app on the device first; it asks there "
                       "too. Both then remember each other, and the device "
                       "can also connect over Wi-Fi. You can change the "
                       "device later from the menu."),
              text_.Tr("Use as Second Screen"), text_.Tr("Not Now")))
      {
        c_.ChooseDevice(t);
      }
      break;
    }
  }
  platform::RunAfter(2, [this] { Tick(); });
}

void Menu::OnboardIfNeeded()
{
  if (!settings_.onboarded())
  {
    settings_.set_onboarded(true);
    // Open at login by default; toggle in the menu.
    platform::SetLoginItem(true);
  }
  else if (platform::LoginItemEnabled())
  {
    // Again, so it opens this copy of Spanly (the one installed now, not an
    // older or moved one) the way this version does it.
    platform::SetLoginItem(true);
  }
  bool screen = platform::ScreenRecordingAllowed();
  bool access = platform::AccessibilityAllowed();
  if (screen && access)
  {
    return;
  }
  std::string missing;
  if (!screen)
  {
    missing +=
        text_.Tr("• Screen Recording: to show your screen on your device") +
        "\n";
  }
  if (!access)
  {
    missing += text_.Tr(
                   "• Accessibility: to turn touches on the device into clicks "
                   "and scrolls") +
               "\n";
  }
  platform::RunAfter(0.5, [text = text_, missing, screen, access] {
    if (!platform::Ask(
            text.Tr("Spanly needs your permission"),
            missing + "\n" +
                text.Tr("Turn Spanly on in the System Settings pages "
                        "that open next. If macOS asks to quit and "
                        "reopen Spanly, choose Quit & Reopen."),
            text.Tr("Open System Settings"), text.Tr("Later")))
    {
      return;
    }
    if (!screen)
    {
      platform::RequestScreenRecording();
    }
    if (!access)
    {
      platform::RequestAccessibility();
    }
  });
}

std::vector<MenuItem> Menu::Build()
{
  const Settings& s = settings_;
  std::vector<MenuItem> m;

  // Status
  auto streams = c_.StreamStatus();
  for (const auto& [device, detail] : streams)
  {
    m.push_back(MenuItem::Label(text_.Trf("Streaming to {}", device), true));
    m.push_back(MenuItem::Label(detail));
  }
  for (const auto& session : c_.Sessions())
  {
    if (!session->Paused())
    {
      continue;
    }
    std::weak_ptr<DeviceSession> weak = session;
    m.push_back(MenuItem::Label(
        text_.Trf("Sharing to {} stopped", session->Name()), true));
    m.push_back(MenuItem::Item(text_.Tr("Resume Sharing"), [weak] {
      if (auto stopped = weak.lock())
      {
        stopped->Resume();
      }
    }));
  }
  bool paused = std::ranges::any_of(
      c_.Sessions(), [](const auto& one) { return one->Paused(); });
  if (streams.empty() && !paused && !c_.ChosenSerial().empty())
  {
    // TRANSLATORS: the device's name until it has one, in “Waiting for {}”.
    std::string device = s.device_name().value_or(text_.Tr("your device"));
    m.push_back(MenuItem::Label(text_.Trf("Waiting for {}", device), true));
    m.push_back(MenuItem::Label(
        text_.Tr("Connect it with USB; Spanly opens on it by itself")));
  }
  else if (streams.empty() && !paused)
  {
    m.push_back(MenuItem::Label(text_.Tr("No device chosen"), true));
    m.push_back(MenuItem::Label(
        text_.Tr("Connect a device with USB, or pair one over Wi-Fi")));
  }

  // Permissions
  if (!platform::ScreenRecordingAllowed() || !platform::AccessibilityAllowed())
  {
    m.push_back(MenuItem::Separator());
  }
  if (!platform::ScreenRecordingAllowed())
  {
    m.push_back(MenuItem::Item(text_.Tr("⚠︎ Allow Screen Recording…"),
                               [] { platform::RequestScreenRecording(); }));
  }
  if (!platform::AccessibilityAllowed())
  {
    m.push_back(MenuItem::Item(text_.Tr("⚠︎ Allow Accessibility (for touch)…"),
                               [] { platform::RequestAccessibility(); }));
  }

  if (auto p = c_.Primary();
      p && p->link()->Connected() &&
      platform::Supports(platform::Feature::kDeviceWindow))
  {
    m.push_back(MenuItem::Separator());
    m.push_back(c_.Sharing()
                    ? MenuItem::Item(text_.Trf("Hide {}’s Screen", p->Name()),
                                     [this] { c_.HideDeviceScreen(); })
                    : MenuItem::Item(
                          text_.Trf("Show {}’s Screen on Computer…", p->Name()),
                          [this] { c_.ShowDeviceScreen(); }));
  }
  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Submenu(text_.Tr("Device"), DeviceItems()));
  // Without extend mode every device mirrors, and there is nothing to place.
  bool extend = platform::Supports(platform::Feature::kExtend);
  if (extend)
  {
    m.push_back(MenuItem::Submenu(text_.Tr("Mode"), ModeItems()));
  }
  m.push_back(MenuItem::Submenu(text_.Tr("Resolution"), ResolutionItems()));
  if (platform::Supports(platform::Feature::kTextSize))
  {
    m.push_back(MenuItem::Submenu(text_.Tr("Text Size"), TextSizeItems()));
  }
  m.push_back(MenuItem::Submenu(text_.Tr("Frame Rate"), FrameRateItems()));
  if (platform::Supports(platform::Feature::kNativeTouch))
  {
    m.push_back(MenuItem::Submenu(text_.Tr("Touch Input"), TouchItems()));
  }
  if (extend && platform::Supports(platform::Feature::kPlacement))
  {
    m.push_back(MenuItem::Submenu(
        text_.Tr("Position"),
        Choices<Placement>(
            {{Placement::kRight, text_.Tr("Right")},
             {Placement::kLeft, text_.Tr("Left")},
             {Placement::kAbove, text_.Tr("Above")},
             {Placement::kBelow, text_.Tr("Below")},
             {Placement::kKeep,
              text_.Tr("Don't Move (arrange in System Settings)")}},
            s.position(), [this](Placement p) {
              settings_.set_position(p);
              c_.ApplySettings(false);
            })));
  }
  m.push_back(MenuItem::Item(
      text_.Tr("Allow Wi-Fi Connection"),
      [this] { c_.SetWifi(!settings_.wifi()); }, s.wifi()));
  m.push_back(MenuItem::Submenu(text_.Tr("Paired Devices"), PairedItems()));
  m.push_back(MenuItem::Submenu(text_.Tr("Show Another Computer's Screen"),
                                viewer_.MenuItems()));
  std::string device = DeviceName(c_, settings_, text_);
  if (platform::Supports(platform::Feature::kSound))
  {
    m.push_back(MenuItem::Submenu(text_.Tr("Sound"), SoundItems(device)));
  }
  if (!platform::Supports(platform::Feature::kMicrophone))
  {
  }
  else if (platform::MicrophoneInstalled())
  {
    m.push_back(MenuItem::Item(
        text_.Trf("Use {} as Microphone", device),
        [this] {
          settings_.set_device_microphone(!settings_.device_microphone());
          c_.UpdateMicrophone();
        },
        s.device_microphone()));
  }
  else
  {
    m.push_back(MenuItem::Item(text_.Tr("Install Spanly Microphone…"),
                               [] { platform::InstallMicrophone(); }));
  }
  if (platform::Supports(platform::Feature::kEncoderChoice))
  {
    m.push_back(MenuItem::Submenu(
        text_.Tr("Encoder"),
        Choices<bool>(
            {{false, text_.Tr("Automatic (graphics card when it can)")},
             {true, text_.Tr("Processor (CPU)")}},
            s.cpu_encoding(), [this](bool cpu) { c_.SetCpuEncoding(cpu); })));
  }
  if (platform::Supports(platform::Feature::kReturnPointer))
  {
    m.push_back(MenuItem::Item(
        text_.Tr("Return Pointer After Touch"),
        [this] {
          settings_.set_restore_cursor(!settings_.restore_cursor());
          c_.ApplySettings(false);
        },
        s.restore_cursor()));
  }

  m.push_back(MenuItem::Separator());
  m.push_back(MenuItem::Item(
      text_.Tr("Open at Login"),
      [] { platform::SetLoginItem(!platform::LoginItemEnabled()); },
      platform::LoginItemEnabled()));
  std::vector<MenuItem> updates = updater_.MenuItems();
  m.insert(m.end(), std::make_move_iterator(updates.begin()),
           std::make_move_iterator(updates.end()));
  m.push_back(MenuItem::Item(text_.Tr("Show Log"), [] {
    platform::OpenFile(platform::LogFilePath());
  }));
  m.push_back(MenuItem::Label(text_.Trf("Version {}", kVersion)));
  m.push_back(MenuItem::Separator());
  MenuItem quit =
      MenuItem::Item(text_.Tr("Quit Spanly"), [] { platform::Quit(); });
  quit.key = "q";
  m.push_back(quit);
  return m;
}

std::string Menu::TrayTip(bool permissions) const
{
  if (!permissions)
  {
    return text_.Tr("Spanly needs your permission");
  }
  std::string tip;
  for (const auto& [device, detail] : c_.StreamStatus())
  {
    tip += (tip.empty() ? "" : "\n") + text_.Trf("Streaming to {}", device);
  }
  for (const auto& session : c_.Sessions())
  {
    if (session->Paused())
    {
      tip += (tip.empty() ? "" : "\n") +
             text_.Trf("Sharing to {} stopped", session->Name());
    }
  }
  if (!tip.empty())
  {
    return tip;
  }
  if (!c_.ChosenSerial().empty())
  {
    return text_.Trf("Waiting for {}",
                     settings_.device_name().value_or(text_.Tr("your device")));
  }
  return text_.Tr("No device chosen");
}

std::vector<MenuItem> Menu::SoundItems(const std::string& device)
{
  const Sound now = settings_.sound();
  ChoiceList<Sound> choices = {
      {Sound::kMac, text_.Tr("Computer Only")},
      {Sound::kBoth, text_.Trf("Computer and {}", device)},
      {Sound::kDevice, text_.Trf("{} Only (mutes the computer)", device)}};
  if (platform::Supports(platform::Feature::kAppSound))
  {
    choices.emplace_back(Sound::kAuto,
                         text_.Tr("Automatic (where each app’s window is)"));
  }
  return Choices(choices, now, [this, now](Sound chosen) {
    if (chosen == now)
    {
      return;
    }
    settings_.set_sound(chosen);
    c_.UpdateSpeakers();
    c_.RouteAppSound();
    c_.RestartCapture();  // with or without the computer's whole sound
  });
}

/// Each connected device's mode (it can also choose on its own screen), or with
/// none connected, the mode new devices start in: the one chosen last.
std::vector<MenuItem> Menu::ModeItems()
{
  std::vector<std::shared_ptr<DeviceSession>> devices;
  std::ranges::copy_if(c_.Sessions(), std::back_inserter(devices),
                       [](const auto& s) { return s->link()->Connected(); });
  if (devices.empty())
  {
    return Choices(Modes(text_), settings_.mode(),
                   [this](Mode m) { settings_.set_mode(m); });
  }
  std::vector<MenuItem> items;
  for (const auto& s : devices)
  {
    if (devices.size() > 1)
    {
      items.push_back(MenuItem::Label(s->Name(), true));
    }
    std::weak_ptr<DeviceSession> weak = s;
    auto choices =
        Choices(Modes(text_), settings_.ModeFor(s->Id()), [this, weak](Mode m) {
          auto device = weak.lock();
          if (!device)
          {
            return;
          }
          settings_.set_mode(m);  // and for the next new device
          c_.SetMode(device, m);
        });
    items.insert(items.end(), choices.begin(), choices.end());
  }
  return items;
}

/// Each paired device, to forget on its own; pairing one by code; forgetting
/// them all.
std::vector<MenuItem> Menu::PairedItems()
{
  std::vector<MenuItem> items;
  auto devices = c_.PairedList();
  if (devices.empty())
  {
    items.push_back(MenuItem::Label(text_.Tr("No paired devices yet")));
    items.push_back(MenuItem::Label(
        text_.Tr("Plug one in and choose it, or pair one by code")));
  }
  for (const auto& d : devices)
  {
    std::string id = d.id;
    std::string name = d.name.empty() ? text_.Tr("Unnamed device") : d.name;
    items.push_back(MenuItem::Submenu(
        name,
        {MenuItem::Item(text_.Tr("Forget This Device…"), [this, id, name] {
          if (platform::Ask(
                  text_.Trf("Forget “{}”?", name),
                  text_.Trf("“{}” is disconnected and must pair again "
                            "before it connects over Wi-Fi, and be chosen "
                            "again before Spanly uses it on the cable.",
                            name),
                  text_.Tr("Forget Device"), text_.Tr("Cancel")))
          {
            c_.ForgetDevice(id);
          }
        })}));
  }
  items.push_back(MenuItem::Separator());
  items.push_back(MenuItem::Item(
      text_.Tr("Pair a Device over Wi-Fi…"), [this] { c_.OpenPairing(); },
      false, !c_.PairingOpen()));
  if (!devices.empty())
  {
    items.push_back(MenuItem::Item(text_.Tr("Forget All Devices…"), [this] {
      if (platform::Ask(
              text_.Tr("Forget every paired device?"),
              text_.Tr("They are disconnected and must each pair again "
                       "before they connect over Wi-Fi, or be chosen again "
                       "for the cable."),
              text_.Tr("Forget All"), text_.Tr("Cancel")))
      {
        c_.ForgetAllDevices();
      }
    }));
  }
  return items;
}

std::vector<MenuItem> Menu::DeviceItems()
{
  std::string chosen = c_.ChosenSerial();
  std::vector<MenuItem> items;
  bool found = false;
  for (const auto& t : c_.UsbDevices())
  {
    found = found || t.serial == chosen;
    items.push_back(MenuItem::Item(
        t.name, [this, t] { c_.ChooseDevice(t); }, t.serial == chosen));
  }
  if (!chosen.empty() && !found)
  {
    items.insert(
        items.begin(),
        MenuItem::Item(text_.Trf("{} (not connected)",
                                 settings_.device_name().value_or(chosen)),
                       {}, true, false));
  }
  if (items.empty())
  {
    items.push_back(
        MenuItem::Item(text_.Tr("No devices connected"), {}, false, false));
  }
  return items;
}

}  // namespace spanly
