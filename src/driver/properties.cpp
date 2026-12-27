// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Properties of the plug-in, its device and the device's two streams (input =
// what apps record, output = what Spanly plays in).
#include <algorithm>
#include <array>

#include "driver/driver.hpp"

static AudioStreamBasicDescription Format(void)
{
  AudioStreamBasicDescription f = {};
  f.mSampleRate = kSampleRate;
  f.mFormatID = kAudioFormatLinearPCM;
  f.mFormatFlags = static_cast<UInt32>(kAudioFormatFlagIsFloat) |
                   static_cast<UInt32>(kAudioFormatFlagsNativeEndian) |
                   static_cast<UInt32>(kAudioFormatFlagIsPacked);
  f.mBytesPerPacket = kSampleBytes * kChannels;
  f.mFramesPerPacket = 1;
  f.mBytesPerFrame = kSampleBytes * kChannels;
  f.mChannelsPerFrame = kChannels;
  f.mBitsPerChannel = kSampleBits;
  return f;
}

static Boolean IsStream(AudioObjectID id)
{
  return id == kObjectStreamInput || id == kObjectStreamOutput;
}

Boolean SsHasProperty(AudioServerPlugInDriverRef d, AudioObjectID id, pid_t pid,
                      const AudioObjectPropertyAddress* a)
{
  switch (a->mSelector)
  {
    case kAudioObjectPropertyBaseClass:
    case kAudioObjectPropertyClass:
    case kAudioObjectPropertyOwner:
    case kAudioObjectPropertyOwnedObjects:
      return true;
    // Same selector as kAudioStreamPropertyLatency.
    case kAudioDevicePropertyLatency:
      return id == kObjectDevice || IsStream(id);
    case kAudioObjectPropertyManufacturer:
    case kAudioPlugInPropertyDeviceList:
    case kAudioPlugInPropertyTranslateUIDToDevice:
    case kAudioPlugInPropertyResourceBundle:
      return id == kObjectPlugIn ||
             (a->mSelector == kAudioObjectPropertyManufacturer &&
              id == kObjectDevice);
    case kAudioObjectPropertyName:
    case kAudioDevicePropertyDeviceUID:
    case kAudioDevicePropertyModelUID:
    case kAudioDevicePropertyTransportType:
    case kAudioDevicePropertyRelatedDevices:
    case kAudioDevicePropertyClockDomain:
    case kAudioDevicePropertyDeviceIsAlive:
    case kAudioDevicePropertyDeviceIsRunning:
    case kAudioDevicePropertyDeviceCanBeDefaultDevice:
    case kAudioDevicePropertyDeviceCanBeDefaultSystemDevice:
    case kAudioDevicePropertyStreams:
    case kAudioObjectPropertyControlList:
    case kAudioDevicePropertySafetyOffset:
    case kAudioDevicePropertyNominalSampleRate:
    case kAudioDevicePropertyAvailableNominalSampleRates:
    case kAudioDevicePropertyIsHidden:
    case kAudioDevicePropertyZeroTimeStampPeriod:
    case kAudioDevicePropertyPreferredChannelsForStereo:
      return id == kObjectDevice;
    case kAudioStreamPropertyIsActive:
    case kAudioStreamPropertyDirection:
    case kAudioStreamPropertyTerminalType:
    case kAudioStreamPropertyStartingChannel:
    case kAudioStreamPropertyVirtualFormat:
    case kAudioStreamPropertyPhysicalFormat:
    case kAudioStreamPropertyAvailableVirtualFormats:
    case kAudioStreamPropertyAvailablePhysicalFormats:
      return IsStream(id);
  }
  return false;
}

OSStatus SsIsPropertySettable(AudioServerPlugInDriverRef d, AudioObjectID id,
                              pid_t pid, const AudioObjectPropertyAddress* a,
                              Boolean* out)
{
  if (!SsHasProperty(d, id, pid, a))
  {
    return kAudioHardwareUnknownPropertyError;
  }
  // The format and rate are fixed; accept "setting" them to the only value
  // (some apps insist).
  *out = a->mSelector == kAudioDevicePropertyNominalSampleRate ||
         a->mSelector == kAudioStreamPropertyVirtualFormat ||
         a->mSelector == kAudioStreamPropertyPhysicalFormat;
  return noErr;
}

// Number of streams visible in the given scope.
static UInt32 StreamCount(AudioObjectPropertyScope scope)
{
  return scope == kAudioObjectPropertyScopeGlobal ? 2 : 1;
}

OSStatus SsGetPropertyDataSize(AudioServerPlugInDriverRef d, AudioObjectID id,
                               pid_t pid, const AudioObjectPropertyAddress* a,
                               UInt32 qs, const void* q, UInt32* out)
{
  if (!SsHasProperty(d, id, pid, a))
  {
    return kAudioHardwareUnknownPropertyError;
  }
  switch (a->mSelector)
  {
    case kAudioObjectPropertyName:
    case kAudioObjectPropertyManufacturer:
    case kAudioDevicePropertyDeviceUID:
    case kAudioDevicePropertyModelUID:
    case kAudioPlugInPropertyResourceBundle:
      *out = sizeof(CFStringRef);
      break;
    case kAudioObjectPropertyOwnedObjects:
      *out = static_cast<UInt32>(sizeof(AudioObjectID)) *
             (id == kObjectPlugIn   ? 1
              : id == kObjectDevice ? StreamCount(a->mScope)
                                    : 0);
      break;
    case kAudioDevicePropertyStreams:
      *out =
          static_cast<UInt32>(sizeof(AudioObjectID)) * StreamCount(a->mScope);
      break;
    case kAudioPlugInPropertyDeviceList:
    case kAudioDevicePropertyRelatedDevices:
      *out = sizeof(AudioObjectID);
      break;
    case kAudioObjectPropertyControlList:
      *out = 0;
      break;
    case kAudioDevicePropertyNominalSampleRate:
      *out = sizeof(Float64);
      break;
    case kAudioDevicePropertyAvailableNominalSampleRates:
      *out = sizeof(AudioValueRange);
      break;
    case kAudioDevicePropertyPreferredChannelsForStereo:
      *out = 2 * sizeof(UInt32);
      break;
    case kAudioStreamPropertyVirtualFormat:
    case kAudioStreamPropertyPhysicalFormat:
      *out = sizeof(AudioStreamBasicDescription);
      break;
    case kAudioStreamPropertyAvailableVirtualFormats:
    case kAudioStreamPropertyAvailablePhysicalFormats:
      *out = sizeof(AudioStreamRangedDescription);
      break;
    default:
      // AudioClassID, AudioObjectID and UInt32 properties.
      *out = sizeof(UInt32);
  }
  return noErr;
}

namespace
{

/// Where a property's value goes: `size` bytes at `out`, of which `*used` were
/// written.
struct Reply
{
  UInt32 size;
  UInt32* used;
  void* out;

  template <class T>
  OSStatus Put(const T& value) const
  {
    if (size < sizeof(T))
    {
      return kAudioHardwareBadPropertySizeError;
    }
    *static_cast<T*>(out) = value;
    *used = sizeof(T);
    return noErr;
  }
  OSStatus PutNothing() const
  {
    *used = 0;
    return noErr;
  }
  /// As many of them as fit.
  template <size_t kCount>
  OSStatus PutIds(const std::array<AudioObjectID, kCount>& ids) const
  {
    const size_t n = std::min<size_t>(size / sizeof(AudioObjectID), kCount);
    std::copy_n(ids.begin(), n, static_cast<AudioObjectID*>(out));
    *used = static_cast<UInt32>(n * sizeof(AudioObjectID));
    return noErr;
  }
};

constexpr std::array<AudioObjectID, 1> kDevices = {kObjectDevice};

}  // namespace

static OSStatus Streams(AudioObjectPropertyScope scope, const Reply& reply)
{
  constexpr std::array<AudioObjectID, 2> kBoth = {kObjectStreamInput,
                                                  kObjectStreamOutput};
  constexpr std::array<AudioObjectID, 1> kInput = {kObjectStreamInput};
  constexpr std::array<AudioObjectID, 1> kOutput = {kObjectStreamOutput};
  if (scope == kAudioObjectPropertyScopeInput)
  {
    return reply.PutIds(kInput);
  }
  if (scope == kAudioObjectPropertyScopeOutput)
  {
    return reply.PutIds(kOutput);
  }
  return reply.PutIds(kBoth);
}

static OSStatus PlugInProperty(const AudioObjectPropertyAddress* a, UInt32 qs,
                               const void* q, const Reply& reply)
{
  switch (a->mSelector)
  {
    case kAudioObjectPropertyBaseClass:
      return reply.Put<AudioClassID>(kAudioObjectClassID);
    case kAudioObjectPropertyClass:
      return reply.Put<AudioClassID>(kAudioPlugInClassID);
    case kAudioObjectPropertyOwner:
      return reply.Put<AudioObjectID>(kAudioObjectUnknown);
    case kAudioObjectPropertyManufacturer:
      return reply.Put<CFStringRef>(CFSTR(kManufacturer));
    case kAudioPlugInPropertyResourceBundle:
      return reply.Put<CFStringRef>(CFSTR(""));
    case kAudioObjectPropertyOwnedObjects:
    case kAudioPlugInPropertyDeviceList:
      return reply.PutIds(kDevices);
    case kAudioPlugInPropertyTranslateUIDToDevice:
    {
      Boolean match =
          qs == sizeof(CFStringRef) &&
          CFStringCompare(*static_cast<const CFStringRef*>(q),
                          CFSTR(kDeviceUID), 0) == kCFCompareEqualTo;
      return reply.Put<AudioObjectID>(
          match ? static_cast<AudioObjectID>(kObjectDevice)
                : static_cast<AudioObjectID>(kAudioObjectUnknown));
    }
    default:
      return kAudioHardwareUnknownPropertyError;
  }
}

static OSStatus DeviceProperty(const Driver& self,
                               const AudioObjectPropertyAddress* a,
                               const Reply& reply)
{
  switch (a->mSelector)
  {
    case kAudioObjectPropertyBaseClass:
      return reply.Put<AudioClassID>(kAudioObjectClassID);
    case kAudioObjectPropertyClass:
      return reply.Put<AudioClassID>(kAudioDeviceClassID);
    case kAudioObjectPropertyOwner:
      return reply.Put<AudioObjectID>(kObjectPlugIn);
    case kAudioObjectPropertyName:
      return reply.Put<CFStringRef>(CFSTR(kDeviceName));
    case kAudioObjectPropertyManufacturer:
      return reply.Put<CFStringRef>(CFSTR(kManufacturer));
    case kAudioDevicePropertyDeviceUID:
      return reply.Put<CFStringRef>(CFSTR(kDeviceUID));
    case kAudioDevicePropertyModelUID:
      return reply.Put<CFStringRef>(CFSTR(kModelUID));
    case kAudioDevicePropertyTransportType:
      return reply.Put<UInt32>(kAudioDeviceTransportTypeVirtual);
    case kAudioDevicePropertyRelatedDevices:
      return reply.PutIds(kDevices);
    case kAudioDevicePropertyClockDomain:
      return reply.Put<UInt32>(0);
    case kAudioDevicePropertyDeviceIsAlive:
      return reply.Put<UInt32>(1);
    case kAudioDevicePropertyDeviceIsRunning:
      return reply.Put<UInt32>(self.running.load() ? 1 : 0);
    // A microphone: it may be the default input, but never the default output.
    case kAudioDevicePropertyDeviceCanBeDefaultDevice:
      return reply.Put<UInt32>(a->mScope == kAudioObjectPropertyScopeInput ? 1
                                                                           : 0);
    case kAudioDevicePropertyDeviceCanBeDefaultSystemDevice:
      return reply.Put<UInt32>(0);
    case kAudioDevicePropertyLatency:
      return reply.Put<UInt32>(0);
    case kAudioDevicePropertySafetyOffset:
      return reply.Put<UInt32>(0);
    case kAudioDevicePropertyIsHidden:
      return reply.Put<UInt32>(0);
    case kAudioDevicePropertyZeroTimeStampPeriod:
      return reply.Put<UInt32>(kRingFrames);
    case kAudioDevicePropertyNominalSampleRate:
      return reply.Put<Float64>(kSampleRate);
    case kAudioDevicePropertyAvailableNominalSampleRates:
    {
      AudioValueRange r = {kSampleRate, kSampleRate};
      return reply.Put<AudioValueRange>(r);
    }
    case kAudioDevicePropertyPreferredChannelsForStereo:
      return reply.Put(std::array<UInt32, 2>{1, 1});
    case kAudioObjectPropertyControlList:
      return reply.PutNothing();
    case kAudioObjectPropertyOwnedObjects:
    case kAudioDevicePropertyStreams:
      return Streams(a->mScope, reply);
    default:
      return kAudioHardwareUnknownPropertyError;
  }
}

static OSStatus StreamProperty(AudioObjectID id,
                               const AudioObjectPropertyAddress* a,
                               const Reply& reply)
{
  Boolean input = id == kObjectStreamInput;
  switch (a->mSelector)
  {
    case kAudioObjectPropertyBaseClass:
      return reply.Put<AudioClassID>(kAudioObjectClassID);
    case kAudioObjectPropertyClass:
      return reply.Put<AudioClassID>(kAudioStreamClassID);
    case kAudioObjectPropertyOwner:
      return reply.Put<AudioObjectID>(kObjectDevice);
    case kAudioObjectPropertyOwnedObjects:
      return reply.PutNothing();
    case kAudioStreamPropertyIsActive:
      return reply.Put<UInt32>(1);
    case kAudioStreamPropertyDirection:
      return reply.Put<UInt32>(input ? 1 : 0);
    case kAudioStreamPropertyTerminalType:
      return reply.Put<UInt32>(input ? kAudioStreamTerminalTypeMicrophone
                                     : kAudioStreamTerminalTypeSpeaker);
    case kAudioStreamPropertyStartingChannel:
      return reply.Put<UInt32>(1);
    case kAudioStreamPropertyLatency:
      return reply.Put<UInt32>(0);
    case kAudioStreamPropertyVirtualFormat:
    case kAudioStreamPropertyPhysicalFormat:
      return reply.Put<AudioStreamBasicDescription>(Format());
    case kAudioStreamPropertyAvailableVirtualFormats:
    case kAudioStreamPropertyAvailablePhysicalFormats:
    {
      AudioStreamRangedDescription r = {Format(), {kSampleRate, kSampleRate}};
      return reply.Put<AudioStreamRangedDescription>(r);
    }
    default:
      return kAudioHardwareUnknownPropertyError;
  }
}

OSStatus SsGetPropertyData(AudioServerPlugInDriverRef d, AudioObjectID id,
                           pid_t pid, const AudioObjectPropertyAddress* a,
                           UInt32 qs, const void* q, UInt32 size, UInt32* used,
                           void* out)
{
  if (!SsHasProperty(d, id, pid, a))
  {
    return kAudioHardwareUnknownPropertyError;
  }
  const Reply reply{.size = size, .used = used, .out = out};
  if (id == kObjectPlugIn)
  {
    return PlugInProperty(a, qs, q, reply);
  }
  if (id == kObjectDevice)
  {
    return DeviceProperty(Self(d), a, reply);
  }
  if (IsStream(id))
  {
    return StreamProperty(id, a, reply);
  }
  return kAudioHardwareBadObjectError;
}

OSStatus SsSetPropertyData(AudioServerPlugInDriverRef d, AudioObjectID id,
                           pid_t pid, const AudioObjectPropertyAddress* a,
                           UInt32 qs, const void* q, UInt32 size,
                           const void* data)
{
  if (!SsHasProperty(d, id, pid, a))
  {
    return kAudioHardwareUnknownPropertyError;
  }
  switch (a->mSelector)
  {
    case kAudioDevicePropertyNominalSampleRate:
      return size == sizeof(Float64) &&
                     *static_cast<const Float64*>(data) == kSampleRate
                 ? static_cast<OSStatus>(noErr)
                 : static_cast<OSStatus>(kAudioDeviceUnsupportedFormatError);
    case kAudioStreamPropertyVirtualFormat:
    case kAudioStreamPropertyPhysicalFormat:
      return size == sizeof(AudioStreamBasicDescription) &&
                     static_cast<const AudioStreamBasicDescription*>(data)
                             ->mSampleRate == kSampleRate
                 ? static_cast<OSStatus>(noErr)
                 : static_cast<OSStatus>(kAudioDeviceUnsupportedFormatError);
  }
  return kAudioHardwareUnsupportedOperationError;
}
