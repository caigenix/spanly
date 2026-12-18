// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// "Automatic" sound on macOS: which apps have their frontmost window on a
// display (the window list), and their sound taken off the speakers for a
// device (a Core Audio process tap that mutes them while Spanly reads it, in a
// private aggregate device; macOS 14.2+).
#include "platform/mac/app_sound.hpp"

#include <ApplicationServices/ApplicationServices.h>
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <libproc.h>
#include <unistd.h>

#include <algorithm>
#include <initializer_list>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/mac/objc.hpp"
#include "platform/platform.hpp"

// The tap functions are declared for Objective-C only (they take a
// CATapDescription), and are new in macOS 14.2: weak, so Spanly still starts
// on 14.0.
extern "C" OSStatus AudioHardwareCreateProcessTap(void* description,
                                                  AudioObjectID* tap)
    __attribute__((weak_import));
extern "C" OSStatus AudioHardwareDestroyProcessTap(AudioObjectID tap)
    __attribute__((weak_import));

namespace spanly::platform {

using mac::Cls;
using mac::NsString;
using mac::Obj;
using mac::Pool;
using mac::Ref;
using mac::Send;

namespace {

constexpr double kRate = 48000;
constexpr int64_t kMutedWhenTapped = 2;  // CATapMutedWhenTapped
constexpr OSStatus kNoMoreInput = 1;     // the converter's input, for now

/// A Core Foundation object as the Objective-C one it is toll-free bridged to.
Obj Ns(CFTypeRef cf) {
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
  return static_cast<Obj>(const_cast<void*>(cf));
}

AudioObjectPropertyAddress Global(AudioObjectPropertySelector selector) {
  return {selector, kAudioObjectPropertyScopeGlobal,
          kAudioObjectPropertyElementMain};
}

template <class T>
bool Get(AudioObjectID object, AudioObjectPropertySelector selector, T* out) {
  auto a = Global(selector);
  UInt32 size = sizeof(T);
  return AudioObjectGetPropertyData(object, &a, 0, nullptr, &size,
                                    static_cast<void*>(out)) == noErr &&
         size == sizeof(T);
}

/// The app macOS holds responsible for a process: e.g. Chrome for its audio
/// service, Safari for WebKit's GPU process. Private but long-standing; without
/// it, the parent process.
using ResponsibleFn = pid_t (*)(pid_t);
/// Whether macOS lets Spanly record other apps' sound: 0 yes, 1 no, 2 not
/// asked yet (TCC, private).
using PreflightFn = int (*)(CFStringRef, CFDictionaryRef);

pid_t Parent(pid_t pid) {
  proc_bsdshortinfo info{};
  if (proc_pidinfo(pid, PROC_PIDT_SHORTBSDINFO, 0, &info, sizeof info) !=
      sizeof info) {
    return 0;
  }
  return static_cast<pid_t>(info.pbsi_ppid);
}

bool BelongsTo(pid_t pid, const std::set<pid_t>& apps,
               ResponsibleFn responsible) {
  if (apps.contains(pid) || (responsible && apps.contains(responsible(pid))))
    return true;
  for (int up = 0; up < 4 && pid > 1; ++up) {
    pid = Parent(pid);
    if (apps.contains(pid)) return true;
  }
  return false;
}

/// Core Audio's objects for the processes that play these apps' sound.
std::vector<AudioObjectID> SoundProcesses(const std::set<pid_t>& apps,
                                          ResponsibleFn responsible) {
  auto a = Global(kAudioHardwarePropertyProcessObjectList);
  UInt32 size = 0;
  if (AudioObjectGetPropertyDataSize(kAudioObjectSystemObject, &a, 0, nullptr,
                                     &size) != noErr) {
    return {};
  }
  std::vector<AudioObjectID> all(size / sizeof(AudioObjectID));
  if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, nullptr,
                                 &size, all.data()) != noErr) {
    return {};
  }
  all.resize(size / sizeof(AudioObjectID));
  std::vector<AudioObjectID> found;
  for (AudioObjectID object : all) {
    pid_t pid = -1;
    if (Get(object, kAudioProcessPropertyPID, &pid) && pid != getpid() &&
        BelongsTo(pid, apps, responsible)) {
      found.push_back(object);
    }
  }
  std::ranges::sort(found);
  return found;
}

std::string DefaultOutputUid() {
  AudioObjectID device = kAudioObjectUnknown;
  if (!Get(kAudioObjectSystemObject, kAudioHardwarePropertyDefaultOutputDevice,
           &device)) {
    return {};
  }
  CFStringRef uid = nullptr;
  if (!Get(device, kAudioDevicePropertyDeviceUID, &uid) || !uid) return {};
  std::string s = mac::ToString(Ns(uid));
  CFRelease(uid);
  return s;
}

/// An NSArray of NSNumbers (toll-free bridged), owned.
CFArrayRef CreateNumbers(const std::vector<AudioObjectID>& ids) {
  CFMutableArrayRef array =
      CFArrayCreateMutable(nullptr, 0, &kCFTypeArrayCallBacks);
  for (AudioObjectID id : ids) {
    auto v = static_cast<SInt32>(id);
    CFNumberRef n = CFNumberCreate(nullptr, kCFNumberSInt32Type, &v);
    CFArrayAppendValue(array, n);
    CFRelease(n);
  }
  return array;
}

CFMutableDictionaryRef CreateDictionary(
    std::initializer_list<std::pair<const char*, CFTypeRef>> entries) {
  CFMutableDictionaryRef d =
      CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks,
                                &kCFTypeDictionaryValueCallBacks);
  for (const auto& [key, value] : entries) {
    CFStringRef k =
        CFStringCreateWithCString(nullptr, key, kCFStringEncodingUTF8);
    CFDictionarySetValue(d, k, value);
    CFRelease(k);
  }
  return d;
}

CFStringRef CreateString(const std::string& s) {
  return CFStringCreateWithCString(nullptr, s.c_str(), kCFStringEncodingUTF8);
}

/// Unknown (no TCC) means try, which asks.
int AudioCapturePermission(PreflightFn preflight) {
  return preflight ? preflight(CFSTR("kTCCServiceAudioCapture"), nullptr) : 2;
}

class MacAppSound : public AppSound {
 public:
  MacAppSound()
      : queue_(
            dispatch_queue_create("spanly.app-sound", DISPATCH_QUEUE_SERIAL)),
        responsible_(reinterpret_cast<ResponsibleFn>(
            dlsym(RTLD_DEFAULT, "responsibility_get_pid_responsible_for_pid"))),
        tcc_(dlopen("/System/Library/PrivateFrameworks/TCC.framework/TCC",
                    RTLD_LAZY)),
        preflight_(tcc_ ? reinterpret_cast<PreflightFn>(
                              dlsym(tcc_, "TCCAccessPreflight"))
                        : nullptr) {}

  MacAppSound(const MacAppSound&) = delete;
  MacAppSound& operator=(const MacAppSound&) = delete;
  ~MacAppSound() override {
    Stop();
    dispatch_sync_f(queue_, nullptr, [](void*) {});  // the last sound goes out
    dispatch_release(queue_);
    if (tcc_) dlclose(tcc_);
  }

  void SetApps(const std::vector<int>& pids) override {
    std::set<pid_t> apps(pids.begin(), pids.end());
    auto processes = apps.empty() ? std::vector<AudioObjectID>{}
                                  : SoundProcesses(apps, responsible_);
    if (processes.empty()) return Stop();
    if (AudioCapturePermission(preflight_) == 1) {
      if (!told_denied_) {
        told_denied_ = true;
        Log("sound stays on the computer: allow Spanly under System Audio "
            "Recording Only (System Settings > Privacy & Security > Screen & "
            "System Audio Recording)");
      }
      return Stop();
    }
    told_denied_ = false;
    std::string output = DefaultOutputUid();
    if (tap_ != kAudioObjectUnknown && output != output_) Stop();  // headphones
    if (tap_ == kAudioObjectUnknown) {
      if (!Start(processes, output)) Stop();
    } else if (processes != processes_ && !Retarget(processes)) {
      Stop();
      if (!Start(processes, output)) Stop();
    }
  }

 private:
  struct Job {
    MacAppSound* self;
    Bytes pcm;
  };

  struct Input {
    const AudioBufferList* list;
    UInt32 frames;
    bool used;
  };

  /// A stereo tap of these processes that mutes them while it is read.
  static Ref Description(const std::vector<AudioObjectID>& processes) {
    CFArrayRef numbers = CreateNumbers(processes);
    Ref d(Send(Send(Cls("CATapDescription"), "alloc"),
               "initStereoMixdownOfProcesses:", Ns(numbers)));
    CFRelease(numbers);
    if (!d.get()) return d;
    Send<void>(d.get(), "setName:", NsString("Spanly"));
    Send<void>(d.get(), "setPrivate:", YES);
    Send<void>(d.get(), "setMuteBehavior:", kMutedWhenTapped);
    return d;
  }

  bool Start(const std::vector<AudioObjectID>& processes,
             const std::string& output) {
    Pool pool;
    Ref description = Description(processes);
    if (!description.get()) return false;
    if (OSStatus s = AudioHardwareCreateProcessTap(description.get(), &tap_);
        s != noErr) {
      Log("could not take apps' sound (tap error {})", s);
      return false;
    }
    CFStringRef tap_uid = nullptr;
    if (!Get(tap_, kAudioTapPropertyUID, &tap_uid) || !tap_uid ||
        !Get(tap_, kAudioTapPropertyFormat, &format_) ||
        format_.mBytesPerFrame == 0 || format_.mSampleRate <= 0) {
      if (tap_uid) CFRelease(tap_uid);
      return false;
    }
    if (!MakeDevice(tap_uid, output)) {
      CFRelease(tap_uid);
      return false;
    }
    CFRelease(tap_uid);

    AudioStreamBasicDescription pcm{};
    pcm.mSampleRate = kRate;
    pcm.mFormatID = kAudioFormatLinearPCM;
    pcm.mFormatFlags =
        kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked;
    pcm.mChannelsPerFrame = 2;
    pcm.mBitsPerChannel = 16;
    pcm.mBytesPerFrame = pcm.mBytesPerPacket = 4;
    pcm.mFramesPerPacket = 1;
    if (AudioConverterNew(&format_, &pcm, &converter_) != noErr) return false;
    if (AudioDeviceCreateIOProcID(device_, IoProc, this, &proc_) != noErr ||
        AudioDeviceStart(device_, proc_) != noErr) {
      return false;
    }
    processes_ = processes;
    output_ = output;
    return true;
  }

  /// A private aggregate device reading the tap, clocked by the speakers.
  bool MakeDevice(CFStringRef tap_uid, const std::string& output) {
    CFUUIDRef uuid = CFUUIDCreate(nullptr);
    CFStringRef device_uid = CFUUIDCreateString(nullptr, uuid);
    CFRelease(uuid);
    CFDictionaryRef tap =
        CreateDictionary({{kAudioSubTapUIDKey, tap_uid},
                          {kAudioSubTapDriftCompensationKey, kCFBooleanTrue}});
    CFArrayRef taps =
        CFArrayCreate(nullptr, reinterpret_cast<const void**>(&tap), 1,
                      &kCFTypeArrayCallBacks);
    CFStringRef output_uid = CreateString(output);
    CFDictionaryRef sub =
        CreateDictionary({{kAudioSubDeviceUIDKey, output_uid}});
    CFArrayRef subs =
        CFArrayCreate(nullptr, reinterpret_cast<const void**>(&sub),
                      output.empty() ? 0 : 1, &kCFTypeArrayCallBacks);
    CFMutableDictionaryRef description = CreateDictionary({
        {kAudioAggregateDeviceNameKey, CFSTR("Spanly App Sound")},
        {kAudioAggregateDeviceUIDKey, device_uid},
        {kAudioAggregateDeviceIsPrivateKey, kCFBooleanTrue},
        {kAudioAggregateDeviceIsStackedKey, kCFBooleanFalse},
        {kAudioAggregateDeviceTapAutoStartKey, kCFBooleanTrue},
        {kAudioAggregateDeviceSubDeviceListKey, subs},
        {kAudioAggregateDeviceTapListKey, taps},
    });
    if (!output.empty()) {
      CFDictionarySetValue(description,
                           CFSTR(kAudioAggregateDeviceMainSubDeviceKey),
                           output_uid);
    }
    OSStatus s = AudioHardwareCreateAggregateDevice(description, &device_);
    CFRelease(description);
    CFRelease(subs);
    CFRelease(sub);
    CFRelease(output_uid);
    CFRelease(taps);
    CFRelease(tap);
    CFRelease(device_uid);
    if (s != noErr) {
      Log("could not take apps' sound (device error {})", s);
      device_ = kAudioObjectUnknown;
      return false;
    }
    return true;
  }

  /// The same tap (its UUID is its UID) for other apps, without stopping it.
  bool Retarget(const std::vector<AudioObjectID>& processes) {
    Pool pool;
    CFStringRef uid = nullptr;
    if (!Get(tap_, kAudioTapPropertyUID, &uid) || !uid) return false;
    Obj uuid =
        Send(Send(Cls("NSUUID"), "alloc"), "initWithUUIDString:", Ns(uid));
    CFRelease(uid);
    if (!uuid) return false;
    Ref description = Description(processes);
    Send<void>(description.get(), "setUUID:", uuid);
    mac::Release(uuid);
    Obj d = description.get();
    auto a = Global(kAudioTapPropertyDescription);
    if (!d ||
        AudioObjectSetPropertyData(tap_, &a, 0, nullptr, sizeof(Obj),
                                   static_cast<const void*>(&d)) != noErr) {
      return false;
    }
    processes_ = processes;
    return true;
  }

  void Stop() {
    if (device_ != kAudioObjectUnknown) {
      if (proc_) {
        AudioDeviceStop(device_, proc_);
        AudioDeviceDestroyIOProcID(device_, proc_);
      }
      AudioHardwareDestroyAggregateDevice(device_);
    }
    if (tap_ != kAudioObjectUnknown) AudioHardwareDestroyProcessTap(tap_);
    if (converter_) AudioConverterDispose(converter_);
    device_ = tap_ = kAudioObjectUnknown;
    proc_ = nullptr;
    converter_ = nullptr;
    processes_.clear();
    output_.clear();
  }

  static OSStatus IoProc(AudioObjectID, const AudioTimeStamp*,
                         const AudioBufferList* in, const AudioTimeStamp*,
                         AudioBufferList*, const AudioTimeStamp*, void* self) {
    static_cast<MacAppSound*>(self)->Convert(in);
    return noErr;
  }

  /// The tap's format (the speakers' rate, float) to the device's.
  void Convert(const AudioBufferList* in) {
    if (!in || in->mNumberBuffers == 0) return;
    UInt32 frames = in->mBuffers[0].mDataByteSize / format_.mBytesPerFrame;
    if (frames == 0) return;
    auto room = static_cast<UInt32>(frames * kRate / format_.mSampleRate) + 32;
    auto* job = new Job{this, Bytes(room * 4)};
    AudioBufferList out{1, {{2, room * 4, job->pcm.data()}}};
    Input input{in, frames, false};
    UInt32 made = room;
    OSStatus s = AudioConverterFillComplexBuffer(converter_, Supply, &input,
                                                 &made, &out, nullptr);
    if ((s != noErr && s != kNoMoreInput) || made == 0 || !on_audio) {
      delete job;
      return;
    }
    job->pcm.resize(made * 4);
    dispatch_async_f(queue_, job, [](void* context) {
      std::unique_ptr<Job> j(static_cast<Job*>(context));
      j->self->on_audio(j->pcm);
    });
  }

  static OSStatus Supply(AudioConverterRef, UInt32* packets,
                         AudioBufferList* data, AudioStreamPacketDescription**,
                         void* context) {
    auto* input = static_cast<Input*>(context);
    if (input->used) {
      *packets = 0;
      return kNoMoreInput;
    }
    input->used = true;
    UInt32 n = std::min(data->mNumberBuffers, input->list->mNumberBuffers);
    for (UInt32 i = 0; i < n; ++i) data->mBuffers[i] = input->list->mBuffers[i];
    *packets = input->frames;
    return noErr;
  }

  dispatch_queue_t queue_;
  // Private APIs, found once for as long as this lasts (null if missing).
  ResponsibleFn responsible_;
  void* tcc_;  // TCC.framework, open
  PreflightFn preflight_;
  AudioObjectID tap_ = kAudioObjectUnknown;
  AudioObjectID device_ = kAudioObjectUnknown;
  AudioDeviceIOProcID proc_ = nullptr;
  AudioConverterRef converter_ = nullptr;
  AudioStreamBasicDescription format_{};
  std::vector<AudioObjectID> processes_;
  std::string output_;
  bool told_denied_ = false;
};

int Int(CFDictionaryRef d, CFStringRef key) {
  int v = -1;
  const auto* n = static_cast<CFNumberRef>(CFDictionaryGetValue(d, key));
  if (n) CFNumberGetValue(n, kCFNumberIntType, &v);
  return v;
}

}  // namespace

bool AppSoundAvailable() {
  return &AudioHardwareCreateProcessTap != nullptr &&
         &AudioHardwareDestroyProcessTap != nullptr &&
         Cls("CATapDescription") != nullptr;
}

std::unique_ptr<AppSound> AppSound::Create() {
  if (!AppSoundAvailable()) return nullptr;
  return std::make_unique<MacAppSound>();
}

std::vector<App> AppsOnDisplay(DisplayId display) {
  CGRect screen = CGDisplayBounds(display);
  std::vector<App> apps;
  CFArrayRef windows = CGWindowListCopyWindowInfo(
      kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements,
      kCGNullWindowID);
  if (!windows) return apps;
  std::set<int> seen;
  // Front to back: an app goes where its frontmost window is.
  for (CFIndex i = 0, n = CFArrayGetCount(windows); i < n; ++i) {
    const auto* w =
        static_cast<CFDictionaryRef>(CFArrayGetValueAtIndex(windows, i));
    int pid = Int(w, kCGWindowOwnerPID);
    CGRect r;
    const auto* bounds =
        static_cast<CFDictionaryRef>(CFDictionaryGetValue(w, kCGWindowBounds));
    // Normal windows only, and not the tiny or invisible ones some apps keep.
    double alpha = 1;
    if (const auto* a =
            static_cast<CFNumberRef>(CFDictionaryGetValue(w, kCGWindowAlpha)))
      CFNumberGetValue(a, kCFNumberDoubleType, &alpha);
    if (Int(w, kCGWindowLayer) != 0 || pid <= 0 || pid == getpid() ||
        alpha <= 0 || !bounds ||
        !CGRectMakeWithDictionaryRepresentation(bounds, &r) ||
        r.size.width < 50 || r.size.height < 50 || !seen.insert(pid).second) {
      continue;
    }
    if (!CGRectContainsPoint(screen,
                             CGPointMake(CGRectGetMidX(r), CGRectGetMidY(r))))
      continue;
    const auto* owner =
        static_cast<CFStringRef>(CFDictionaryGetValue(w, kCGWindowOwnerName));
    apps.push_back({pid, owner ? mac::ToString(Ns(owner)) : ""});
  }
  CFRelease(windows);
  return apps;
}

}  // namespace spanly::platform
