// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Sound on macOS: muting the speakers (CoreAudio), playing PCM (AudioQueue),
// and installing the "Spanly Microphone" driver.
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>

#include <algorithm>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <string>

#include "core/log.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

namespace spanly::platform {

using mac::Cls;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Ref;
using mac::Send;
using mac::ToString;

namespace {

AudioObjectID DefaultOutput() {
  AudioObjectID id = kAudioObjectUnknown;
  UInt32 size = sizeof id;
  AudioObjectPropertyAddress a{kAudioHardwarePropertyDefaultOutputDevice,
                               kAudioObjectPropertyScopeGlobal,
                               kAudioObjectPropertyElementMain};
  AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, nullptr, &size,
                             &id);
  return id;
}

constexpr AudioObjectPropertyAddress kMute{kAudioDevicePropertyMute,
                                           kAudioDevicePropertyScopeOutput,
                                           kAudioObjectPropertyElementMain};

bool Muted() {
  UInt32 v = 0, size = sizeof v;
  AudioObjectID d = DefaultOutput();
  return d != kAudioObjectUnknown &&
         AudioObjectGetPropertyData(d, &kMute, 0, nullptr, &size, &v) ==
             noErr &&
         v != 0;
}

void SetMuted(bool on) {
  UInt32 v = on ? 1 : 0;
  if (AudioObjectID d = DefaultOutput(); d != kAudioObjectUnknown)
    AudioObjectSetPropertyData(d, &kMute, 0, nullptr, sizeof v, &v);
}

AudioObjectID DeviceForUid(const std::string& uid) {
  CFStringRef cf =
      CFStringCreateWithCString(nullptr, uid.c_str(), kCFStringEncodingUTF8);
  AudioObjectID device = kAudioObjectUnknown;
  UInt32 size = sizeof device;
  AudioObjectPropertyAddress a{kAudioHardwarePropertyTranslateUIDToDevice,
                               kAudioObjectPropertyScopeGlobal,
                               kAudioObjectPropertyElementMain};
  AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, sizeof(CFStringRef),
                             static_cast<const void*>(&cf), &size, &device);
  CFRelease(cf);
  return device;
}

constexpr const char* kMutedKey = "mutedMacSpeakers";

}  // namespace

void MuteSpeakers() {
  auto& store = Store::Shared();
  if (store.Boolean(kMutedKey).value_or(false) || Muted()) return;
  store.Set(kMutedKey, true);
  SetMuted(true);
  Log("speakers muted: sound plays on the device only");
}

void RestoreSpeakers() {
  auto& store = Store::Shared();
  if (!store.Boolean(kMutedKey).value_or(false)) return;
  store.Set(kMutedKey, false);
  SetMuted(false);
  Log("speakers restored");
}

namespace {

class MacPcmPlayer : public PcmPlayer {
 public:
  static constexpr int kRate = 48000;
  static constexpr size_t kBufferFrames = 480;  // 10 ms per queue buffer
  static constexpr size_t kMaxQueued = kRate * 150 / 1000;

  explicit MacPcmPlayer(int channels)
      : channels_(static_cast<size_t>(channels)) {}

  bool Start(const std::string& uid) {
    AudioStreamBasicDescription f{};
    f.mSampleRate = kRate;
    f.mFormatID = kAudioFormatLinearPCM;
    f.mFormatFlags =
        kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked;
    f.mChannelsPerFrame = static_cast<UInt32>(channels_);
    f.mBitsPerChannel = 16;
    f.mBytesPerFrame = f.mBytesPerPacket = static_cast<UInt32>(2 * channels_);
    f.mFramesPerPacket = 1;
    if (AudioQueueNewOutput(&f, Callback, this, nullptr, nullptr, 0, &queue_) !=
        noErr) {
      return false;
    }
    if (!uid.empty()) {
      CFStringRef cf = CFStringCreateWithCString(nullptr, uid.c_str(),
                                                 kCFStringEncodingUTF8);
      OSStatus s = AudioQueueSetProperty(
          queue_, kAudioQueueProperty_CurrentDevice,
          static_cast<const void*>(&cf), sizeof(CFStringRef));
      CFRelease(cf);
      if (s != noErr) return false;
    }
    for (int i = 0; i < 3; ++i) {
      AudioQueueBufferRef b = nullptr;
      AudioQueueAllocateBuffer(
          queue_, static_cast<UInt32>(kBufferFrames * 2 * channels_), &b);
      Fill(b);
    }
    return AudioQueueStart(queue_, nullptr) == noErr;
  }

  MacPcmPlayer(const MacPcmPlayer&) = delete;
  MacPcmPlayer& operator=(const MacPcmPlayer&) = delete;
  ~MacPcmPlayer() override {
    if (queue_) AudioQueueDispose(queue_, true);
  }

  void Play(const Bytes& pcm) override {
    size_t n = pcm.size() / 2;
    std::scoped_lock l(m_);
    // Behind: drop rather than drift.
    if (samples_.size() / channels_ > kMaxQueued) return;
    const auto* s = reinterpret_cast<const int16_t*>(pcm.data());
    samples_.insert(samples_.end(), s, s + n);
  }

 private:
  static void Callback(void* self, AudioQueueRef, AudioQueueBufferRef b) {
    static_cast<MacPcmPlayer*>(self)->Fill(b);
  }

  /// Next 10 ms: queued sound, then silence if the tablet is behind.
  void Fill(AudioQueueBufferRef b) {
    auto* out = static_cast<int16_t*>(b->mAudioData);
    size_t want = kBufferFrames * channels_;
    {
      std::scoped_lock l(m_);
      size_t n = std::min(want, samples_.size());
      std::copy_n(samples_.begin(), n, out);
      samples_.erase(samples_.begin(),
                     samples_.begin() + static_cast<ptrdiff_t>(n));
      std::fill(out + n, out + want, static_cast<int16_t>(0));
    }
    b->mAudioDataByteSize = static_cast<UInt32>(want * 2);
    AudioQueueEnqueueBuffer(queue_, b, 0, nullptr);
  }

  size_t channels_;
  AudioQueueRef queue_ = nullptr;
  std::mutex m_;
  std::deque<int16_t> samples_;
};

}  // namespace

std::unique_ptr<PcmPlayer> PcmPlayer::Create(int channels,
                                             const std::string& device_uid) {
  if (!device_uid.empty() && DeviceForUid(device_uid) == kAudioObjectUnknown)
    return nullptr;
  auto p = std::make_unique<MacPcmPlayer>(channels);
  if (!p->Start(device_uid)) {
    Log("audio playback could not start");
    return nullptr;
  }
  return p;
}

bool MicrophoneInstalled() {
  return DeviceForUid(kMicrophoneUid) != kAudioObjectUnknown;
}

/// Copy the driver from the app into place and restart the audio service (admin
/// password).
void InstallMicrophone() {
  Pool pool;
  Obj bundle = Send(Cls("NSBundle"), "mainBundle");
  std::string driver =
      ToString(Send(bundle, "resourcePath")) + "/SpanlyMicrophone.driver";
  const std::string dir = "/Library/Audio/Plug-Ins/HAL";
  auto quote = [](const std::string& s) {
    std::string q = "'";
    for (char c : s) q += c == '\'' ? std::string("'\\''") : std::string(1, c);
    return q + "'";
  };
  // Also removes the driver of the app's earlier name.
  std::string command = "mkdir -p " + dir + " && rm -rf " + dir +
                        "/SpanlyMicrophone.driver " + dir +
                        "/SideScreenMicrophone.driver && cp -R " +
                        quote(driver) + " " + dir + "/ && killall coreaudiod";
  std::string escaped;
  for (char c : command) {
    if (c == '\\' || c == '"') escaped += '\\';
    escaped += c;
  }
  std::string script =
      "do shell script \"" + escaped + "\" with administrator privileges";
  Ref apple(Send(Send(Cls("NSAppleScript"), "alloc"),
                 "initWithSource:", NsString(script)));
  Obj error = nullptr;
  Send(apple.get(), "executeAndReturnError:", &error);
  Log("{}", error ? "the microphone driver was not installed"
                  : "installed the Spanly Microphone driver");
}

}  // namespace spanly::platform
