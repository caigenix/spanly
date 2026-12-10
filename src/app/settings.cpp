// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/settings.hpp"

#include <exception>
#include <optional>
#include <string>

#include "core/crypto.hpp"
#include "platform/platform.hpp"

namespace spanly {

namespace {
platform::Store& SharedStore() { return platform::Store::Shared(); }
}  // namespace

namespace {
std::optional<Mode> ModeAt(const std::string& key) {
  auto v = SharedStore().String(key);
  if (!v) return std::nullopt;
  return *v == "mirror" ? Mode::kMirror : Mode::kExtend;
}
void SetModeAt(const std::string& key, Mode m) {
  SharedStore().Set(key, std::string(m == Mode::kMirror ? "mirror" : "extend"));
}
}  // namespace

Mode Settings::mode() const { return ModeAt("mode").value_or(Mode::kExtend); }
void Settings::set_mode(Mode m) { SetModeAt("mode", m); }

Mode Settings::ModeFor(const std::string& tablet) const {
  return ModeAt("mode." + tablet).value_or(mode());
}
void Settings::SetModeFor(const std::string& tablet, Mode m) {
  SetModeAt("mode." + tablet, m);
}

Quality Settings::quality() const {
  return QualityOf(SharedStore().String("quality").value_or("auto"));
}
void Settings::set_quality(Quality q) {
  SharedStore().Set("quality", std::string(QualityValue(q)));
}

Quality Settings::QualityFor(const std::string& tablet) const {
  auto q = SharedStore().String("quality." + tablet);
  return q ? QualityOf(*q) : quality();
}
void Settings::SetQualityFor(const std::string& tablet, Quality q) {
  SharedStore().Set("quality." + tablet, std::string(QualityValue(q)));
}

namespace {
int IntAt(const std::string& key) {
  auto v = SharedStore().String(key);
  if (!v) return 0;
  try {
    return std::stoi(*v);
  } catch (const std::exception&) {
    return 0;
  }
}
}  // namespace

int Settings::TextSizeFor(const std::string& tablet) const {
  return IntAt("textSize." + tablet);
}
void Settings::SetTextSizeFor(const std::string& tablet, int percent) {
  SharedStore().Set("textSize." + tablet, std::to_string(percent));
}

int Settings::FrameRateFor(const std::string& tablet) const {
  return IntAt("frameRate." + tablet);
}
void Settings::SetFrameRateFor(const std::string& tablet, int fps) {
  SharedStore().Set("frameRate." + tablet, std::to_string(fps));
}

bool Settings::native_touch() const {
  return SharedStore().Boolean("nativeTouch").value_or(true);
}
void Settings::set_native_touch(bool on) {
  SharedStore().Set("nativeTouch", on);
}

const char* QualityValue(Quality q) {
  return q == Quality::kRetina     ? "retina"
         : q == Quality::kStandard ? "standard"
                                   : "auto";
}
Quality QualityOf(const std::string& value) {
  return value == "retina"     ? Quality::kRetina
         : value == "standard" ? Quality::kStandard
                               : Quality::kAuto;
}

std::string Settings::position() const {
  return SharedStore().String("position").value_or("right");
}
void Settings::set_position(const std::string& p) {
  SharedStore().Set("position", p);
}

bool Settings::wifi() const {
  return SharedStore().Boolean("wifi").value_or(true);
}
void Settings::set_wifi(bool on) { SharedStore().Set("wifi", on); }

std::string Settings::paired_devices() const {
  return SharedStore().String("pairedDevices").value_or("");
}
void Settings::set_paired_devices(const std::string& encoded) {
  SharedStore().Set("pairedDevices", encoded);
}
Bytes Settings::computer_id() {
  if (auto s = SharedStore().Data("computerId"); s && s->size() == 16)
    return *s;
  Bytes id = crypto::Random(16);
  SharedStore().Set("computerId", id);
  return id;
}

Sound Settings::sound() const {
  auto s = SharedStore().String("sound");
  if (s == "tablet") return Sound::kTablet;
  if (s == "auto") return Sound::kAuto;
  if (s == "both") return Sound::kBoth;
  if (s == "mac") return Sound::kMac;
  return SharedStore().Boolean("audio").value_or(false)
             ? Sound::kBoth
             : Sound::kMac;  // earlier on/off setting
}
void Settings::set_sound(Sound s) {
  SharedStore().Set("sound", std::string(s == Sound::kTablet ? "tablet"
                                         : s == Sound::kBoth ? "both"
                                         : s == Sound::kAuto ? "auto"
                                                             : "mac"));
}

bool Settings::tablet_microphone() const {
  return SharedStore().Boolean("tabletMicrophone").value_or(false);
}
void Settings::set_tablet_microphone(bool on) {
  SharedStore().Set("tabletMicrophone", on);
}

bool Settings::cpu_encoding() const {
  return SharedStore().String("encoder") == "cpu";
}
void Settings::set_cpu_encoding(bool on) {
  SharedStore().Set("encoder", std::string(on ? "cpu" : "auto"));
}

bool Settings::restore_cursor() const {
  return SharedStore().Boolean("restoreCursor").value_or(true);
}
void Settings::set_restore_cursor(bool on) {
  SharedStore().Set("restoreCursor", on);
}

std::optional<std::string> Settings::device_serial() const {
  return SharedStore().String("deviceSerial");
}
std::optional<std::string> Settings::device_name() const {
  return SharedStore().String("deviceName");
}
void Settings::SetDevice(const std::string& serial, const std::string& name) {
  SharedStore().Set("deviceSerial", serial);
  SharedStore().Set("deviceName", name);
}
void Settings::ClearDevice() {
  SharedStore().Remove("deviceSerial");
  SharedStore().Remove("deviceName");
}

bool Settings::update_checks() const {
  return SharedStore().Boolean("updateChecks").value_or(true);
}
void Settings::set_update_checks(bool on) {
  SharedStore().Set("updateChecks", on);
}

int64_t Settings::update_checked_at() const {
  auto v = SharedStore().String("updateCheckedAt");
  if (!v) return 0;
  try {
    return std::stoll(*v);
  } catch (const std::exception&) {
    return 0;
  }
}
void Settings::set_update_checked_at(int64_t seconds) {
  SharedStore().Set("updateCheckedAt", std::to_string(seconds));
}

std::string Settings::declined_update() const {
  return SharedStore().String("declinedUpdate").value_or("");
}
void Settings::set_declined_update(const std::string& version) {
  SharedStore().Set("declinedUpdate", version);
}

}  // namespace spanly
