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
enum class Sound { kMac, kBoth, kTablet, kAuto };

/// The text sizes on offer, in percent (0: the system's own choice).
inline constexpr int kTextSizes[] = {0, 100, 125, 150, 175, 200};
/// The frame rates on offer (0: Automatic, 60 or 30 on battery); a tablet is
/// offered those its screen can show.
inline constexpr int kFrameRates[] = {0, 30, 60, 90, 120};

/// "auto", "retina", "standard" (as stored, and in the menu).
const char* QualityValue(Quality q);
Quality QualityOf(const std::string& value);

class Settings {
 public:
  Settings();
  /// The mode for tablets that have none of their own yet: the one last chosen
  /// in the menu.
  Mode mode() const;
  void set_mode(Mode m);
  /// Each tablet's own mode (by its ID), chosen in the menu or on the tablet.
  Mode ModeFor(const std::string& tablet) const;
  void SetModeFor(const std::string& tablet, Mode m);
  /// The resolution for tablets that have none of their own yet: the one last
  /// chosen in the menu.
  Quality quality() const;
  void set_quality(Quality q);
  /// Each tablet's own resolution, chosen in the menu or on the tablet.
  Quality QualityFor(const std::string& tablet) const;
  void SetQualityFor(const std::string& tablet, Quality q);
  /// Each tablet's text size in percent; 0 (unset): the system's own choice.
  int TextSizeFor(const std::string& tablet) const;
  void SetTextSizeFor(const std::string& tablet, int percent);
  /// Each tablet's frame rate; 0 (unset): Automatic.
  int FrameRateFor(const std::string& tablet) const;
  void SetFrameRateFor(const std::string& tablet, int fps);
  /// Touches as the system's own (Windows Touch), where the system can;
  /// otherwise as mouse gestures. On unless turned off.
  bool native_touch() const;
  void set_native_touch(bool on);
  /// right, left, above, below or keep
  std::string position() const;
  void set_position(const std::string& p);
  /// Accept paired tablets over Wi-Fi (on unless turned off).
  bool wifi() const;
  void set_wifi(bool on);
  /// The devices paired with this computer, each with its own Wi-Fi secret
  /// (PairedDevices::Encode).
  std::string paired_devices() const;
  void set_paired_devices(const std::string& encoded);
  /// This computer's 16-byte ID for tablets (made once; forgetting devices
  /// keeps it, so a re-paired tablet replaces its old pairing rather than
  /// adding one).
  Bytes computer_id();
  Sound sound() const;
  void set_sound(Sound s);
  bool tablet_microphone() const;
  void set_tablet_microphone(bool on);
  /// Encode on the CPU even where the GPU could (off: the GPU when it can).
  bool cpu_encoding() const;
  void set_cpu_encoding(bool on);
  bool restore_cursor() const;
  void set_restore_cursor(bool on);
  /// USB serial number of the tablet to use; other devices are never touched.
  std::optional<std::string> device_serial() const;
  std::optional<std::string> device_name() const;
  void SetDevice(const std::string& serial, const std::string& name);
  /// No tablet chosen (it was forgotten): it is used again only once chosen.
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

 private:
  platform::Store* store_;  // where they are kept
};

}  // namespace spanly

#endif  // APP_SETTINGS_HPP_
