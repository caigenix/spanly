// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/settings.hpp"

#include <exception>
#include <optional>
#include <string>

#include "core/security/crypto.hpp"
#include "platform/platform.hpp"

namespace spanly {

namespace {
std::optional<Mode> ModeAt(platform::Store& store, const std::string& key) {
  auto v = store.String(key);
  if (!v) return std::nullopt;
  return *v == "mirror" ? Mode::kMirror : Mode::kExtend;
}
void SetModeAt(platform::Store& store, const std::string& key, Mode m) {
  store.Set(key, std::string(m == Mode::kMirror ? "mirror" : "extend"));
}
}  // namespace

Mode Settings::mode() const {
  return ModeAt(*store_, "mode").value_or(Mode::kExtend);
}
void Settings::set_mode(Mode m) { SetModeAt(*store_, "mode", m); }

Mode Settings::ModeFor(const std::string& device) const {
  return ModeAt(*store_, "mode." + device).value_or(mode());
}
void Settings::SetModeFor(const std::string& device, Mode m) {
  SetModeAt(*store_, "mode." + device, m);
}

Quality Settings::quality() const {
  return QualityOf(store_->String("quality").value_or("auto"));
}
void Settings::set_quality(Quality q) {
  store_->Set("quality", std::string(QualityValue(q)));
}

Quality Settings::QualityFor(const std::string& device) const {
  auto q = store_->String("quality." + device);
  return q ? QualityOf(*q) : quality();
}
void Settings::SetQualityFor(const std::string& device, Quality q) {
  store_->Set("quality." + device, std::string(QualityValue(q)));
}

namespace {
int IntAt(platform::Store& store, const std::string& key) {
  auto v = store.String(key);
  if (!v) return 0;
  try {
    return std::stoi(*v);
  } catch (const std::exception&) {
    return 0;
  }
}
}  // namespace

int Settings::TextSizeFor(const std::string& device) const {
  return IntAt(*store_, "textSize." + device);
}
void Settings::SetTextSizeFor(const std::string& device, int percent) {
  store_->Set("textSize." + device, std::to_string(percent));
}

int Settings::FrameRateFor(const std::string& device) const {
  return IntAt(*store_, "frameRate." + device);
}
void Settings::SetFrameRateFor(const std::string& device, int fps) {
  store_->Set("frameRate." + device, std::to_string(fps));
}

bool Settings::native_touch() const {
  return store_->Boolean("nativeTouch").value_or(true);
}
void Settings::set_native_touch(bool on) { store_->Set("nativeTouch", on); }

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
  return store_->String("position").value_or("right");
}
void Settings::set_position(const std::string& p) {
  store_->Set("position", p);
}

bool Settings::wifi() const { return store_->Boolean("wifi").value_or(true); }
void Settings::set_wifi(bool on) { store_->Set("wifi", on); }

std::string Settings::paired_devices() const {
  return store_->String("pairedDevices").value_or("");
}
void Settings::set_paired_devices(const std::string& encoded) {
  store_->Set("pairedDevices", encoded);
}
Bytes Settings::computer_id() {
  if (auto s = store_->Data("computerId"); s && s->size() == kIdSize) {
    return *s;
  }
  Bytes id(kIdSize);
  crypto::RandomBytes(id.data(), id.size());
  store_->Set("computerId", id);
  return id;
}

Sound Settings::sound() const {
  auto s = store_->String("sound");
  if (s == "device") return Sound::kDevice;
  if (s == "auto") return Sound::kAuto;
  if (s == "both") return Sound::kBoth;
  if (s == "mac") return Sound::kMac;
  return store_->Boolean("audio").value_or(false)
             ? Sound::kBoth
             : Sound::kMac;  // earlier on/off setting
}
void Settings::set_sound(Sound s) {
  store_->Set("sound", std::string(s == Sound::kDevice ? "device"
                                   : s == Sound::kBoth ? "both"
                                   : s == Sound::kAuto ? "auto"
                                                       : "mac"));
}

bool Settings::device_microphone() const {
  return store_->Boolean("deviceMicrophone").value_or(false);
}
void Settings::set_device_microphone(bool on) {
  store_->Set("deviceMicrophone", on);
}

bool Settings::cpu_encoding() const {
  return store_->String("encoder") == "cpu";
}
void Settings::set_cpu_encoding(bool on) {
  store_->Set("encoder", std::string(on ? "cpu" : "auto"));
}

bool Settings::restore_cursor() const {
  return store_->Boolean("restoreCursor").value_or(true);
}
void Settings::set_restore_cursor(bool on) { store_->Set("restoreCursor", on); }

std::optional<std::string> Settings::device_serial() const {
  return store_->String("deviceSerial");
}
std::optional<std::string> Settings::device_name() const {
  return store_->String("deviceName");
}
void Settings::SetDevice(const std::string& serial, const std::string& name) {
  store_->Set("deviceSerial", serial);
  store_->Set("deviceName", name);
}
void Settings::ClearDevice() {
  store_->Remove("deviceSerial");
  store_->Remove("deviceName");
}

bool Settings::update_checks() const {
  return store_->Boolean("updateChecks").value_or(true);
}
void Settings::set_update_checks(bool on) { store_->Set("updateChecks", on); }

int64_t Settings::update_checked_at() const {
  auto v = store_->String("updateCheckedAt");
  if (!v) return 0;
  try {
    return std::stoll(*v);
  } catch (const std::exception&) {
    return 0;
  }
}
void Settings::set_update_checked_at(int64_t seconds) {
  store_->Set("updateCheckedAt", std::to_string(seconds));
}

std::string Settings::declined_update() const {
  return store_->String("declinedUpdate").value_or("");
}
void Settings::set_declined_update(const std::string& version) {
  store_->Set("declinedUpdate", version);
}

std::string Settings::viewer_hosts() const {
  return store_->String("viewerHosts").value_or("");
}
void Settings::set_viewer_hosts(const std::string& encoded) {
  store_->Set("viewerHosts", encoded);
}

bool Settings::viewer_full_screen() const {
  return store_->Boolean("viewerFullScreen").value_or(true);
}
void Settings::set_viewer_full_screen(bool on) {
  store_->Set("viewerFullScreen", on);
}

bool Settings::onboarded() const {
  return store_->Boolean("onboarded").value_or(false);
}
void Settings::set_onboarded(bool on) { store_->Set("onboarded", on); }

}  // namespace spanly
