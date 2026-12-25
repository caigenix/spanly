// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_SETTINGS_HPP_
#define APP_SETTINGS_HPP_
// Settings chosen in the menu, persisted in the platform store. Command-line
// options (Options) override them for one run without being saved.

#include <cstdint>
#include <optional>
#include <string>

#include "core/protocol/protocol.hpp"

namespace spanly {

namespace platform {
class Store;
}  // namespace platform

enum class Mode { kExtend, kMirror };
enum class Quality { kAuto, kRetina, kStandard };
/// kAuto: each app's sound where its frontmost window is (on the computer, or
/// on the device whose display it is on).
enum class Sound { kMac, kBoth, kDevice, kAuto };

/// The text sizes on offer, in percent (0: the system's own choice).
inline constexpr int kTextSizes[] = {0, 100, 125, 150, 175, 200};
/// The frame rates on offer (0: Automatic, 60 or 30 on battery); a device is
/// offered those its screen can show.
inline constexpr int kFrameRates[] = {0, 30, 60, 90, 120};

/// "auto", "retina", "standard" (as stored, and in the menu).
const char* QualityValue(Quality q);
Quality QualityOf(const std::string& value);

class Settings {
 public:
  /// Kept in `store`, which outlives this.
  explicit Settings(platform::Store& store) : store_(&store) {}
  /// The mode for devices that have none of their own yet: the one last chosen
  /// in the menu.
  Mode mode() const;
  void set_mode(Mode m);
  /// Each device's own mode (by its ID), chosen in the menu or on the device.
  Mode ModeFor(const std::string& device) const;
  void SetModeFor(const std::string& device, Mode m);
  /// The resolution for devices that have none of their own yet: the one last
  /// chosen in the menu.
  Quality quality() const;
  void set_quality(Quality q);
  /// Each device's own resolution, chosen in the menu or on the device.
  Quality QualityFor(const std::string& device) const;
  void SetQualityFor(const std::string& device, Quality q);
  /// Each device's text size in percent; 0 (unset): the system's own choice.
  int TextSizeFor(const std::string& device) const;
  void SetTextSizeFor(const std::string& device, int percent);
  /// Each device's frame rate; 0 (unset): Automatic.
  int FrameRateFor(const std::string& device) const;
  void SetFrameRateFor(const std::string& device, int fps);
  /// Touches as the system's own (Windows Touch), where the system can;
  /// otherwise as mouse gestures. On unless turned off.
  bool native_touch() const;
  void set_native_touch(bool on);
  /// right, left, above, below or keep
  std::string position() const;
  void set_position(const std::string& p);
  /// Accept paired devices over Wi-Fi (on unless turned off).
  bool wifi() const;
  void set_wifi(bool on);
  /// The devices paired with this computer, each with its own Wi-Fi secret
  /// (PairedDevices::Encode).
  std::string paired_devices() const;
  void set_paired_devices(const std::string& encoded);
  /// This computer's 16-byte ID for devices (made once; forgetting devices
  /// keeps it, so a re-paired device replaces its old pairing rather than
  /// adding one).
  Bytes computer_id();
  Sound sound() const;
  void set_sound(Sound s);
  bool device_microphone() const;
  void set_device_microphone(bool on);
  /// Encode on the CPU even where the GPU could (off: the GPU when it can).
  bool cpu_encoding() const;
  void set_cpu_encoding(bool on);
  bool restore_cursor() const;
  void set_restore_cursor(bool on);
  /// USB serial number of the device to use; other devices are never touched.
  std::optional<std::string> device_serial() const;
  std::optional<std::string> device_name() const;
  void SetDevice(const std::string& serial, const std::string& name);
  /// No device chosen (it was forgotten): it is used again only once chosen.
  void ClearDevice();

  /// Look for a new version of Spanly once a day (on unless turned off).
  bool update_checks() const;
  void set_update_checks(bool on);
  /// When Spanly last found out which version is the newest (seconds since
  /// 1970; 0: never).
  int64_t update_checked_at() const;
  void set_update_checked_at(int64_t seconds);
  /// A new version the user said "Not Now" to: not offered again by itself
  /// (the menu still offers it).
  std::string declined_update() const;
  void set_declined_update(const std::string& version);

  /// The computers this one may show the screen of (ViewerHosts::Encode).
  std::string viewer_hosts() const;
  void set_viewer_hosts(const std::string& encoded);
  /// Another computer's screen opens full screen (on unless turned off).
  bool viewer_full_screen() const;
  void set_viewer_full_screen(bool on);
  /// Spanly has run here before (Menu::OnboardIfNeeded).
  bool onboarded() const;
  void set_onboarded(bool on);

 private:
  platform::Store* store_;  // where they are kept
};

}  // namespace spanly

#endif  // APP_SETTINGS_HPP_
