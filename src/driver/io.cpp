// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Real-time I/O: a ring buffer that the output side (Spanly playing the
// device's microphone) writes and the input side (apps recording) reads, on one
// shared clock.
#include <mach/mach_time.h>

#include "driver/driver.hpp"

/// Tells CoreAudio, and what asks from now on, whether apps use the device.
static void SetRunning(Driver& self, bool running)
{
  self.running = running;
  if (!self.host)
  {
    return;
  }
  const AudioObjectPropertyAddress changed = {
      kAudioDevicePropertyDeviceIsRunning, kAudioObjectPropertyScopeGlobal,
      kAudioObjectPropertyElementMain};
  self.host->PropertiesChanged(self.host, kObjectDevice, 1, &changed);
}

OSStatus SsStartIo(AudioServerPlugInDriverRef d, AudioObjectID id,
                   UInt32 client)
{
  Driver& self = Self(d);
  if (self.clients.fetch_add(1) == 0)
  {
    mach_timebase_info_data_t tb;
    mach_timebase_info(&tb);
    constexpr Float64 kNanoseconds = 1e9;  // in a second
    const Float64 host_ticks_per_second = kNanoseconds *
                                          static_cast<Float64>(tb.denom) /
                                          static_cast<Float64>(tb.numer);
    self.ticks_per_frame = host_ticks_per_second / kSampleRate;
    self.anchor_host_time = mach_absolute_time();
    self.periods = 0;
    self.ring.fill(0);
    SetRunning(self, true);
  }
  return noErr;
}

OSStatus SsStopIo(AudioServerPlugInDriverRef d, AudioObjectID id, UInt32 client)
{
  Driver& self = Self(d);
  if (self.clients.load() > 0 && self.clients.fetch_sub(1) == 1)
  {
    SetRunning(self, false);
  }
  return noErr;
}

// The device's clock: one "zero time stamp" per trip around the ring, anchored
// at StartIO.
OSStatus SsGetZeroTimeStamp(AudioServerPlugInDriverRef d, AudioObjectID id,
                            UInt32 client, Float64* sample_time,
                            UInt64* host_time, UInt64* seed)
{
  Driver& self = Self(d);
  const Float64 ticks_per_ring = self.ticks_per_frame * kRingFrames;
  const auto after = [&](UInt64 periods) {
    return self.anchor_host_time +
           static_cast<UInt64>(static_cast<Float64>(periods) * ticks_per_ring);
  };
  if (after(self.periods + 1) <= mach_absolute_time())
  {
    self.periods++;
  }
  *sample_time = static_cast<Float64>(self.periods) * kRingFrames;
  *host_time = after(self.periods);
  *seed = 1;
  return noErr;
}

OSStatus SsWillDoIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                             UInt32 client, UInt32 op, Boolean* will_do,
                             Boolean* in_place)
{
  *will_do = op == kAudioServerPlugInIOOperationReadInput ||
             op == kAudioServerPlugInIOOperationWriteMix;
  *in_place = true;
  return noErr;
}

OSStatus SsBeginIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                            UInt32 client, UInt32 op, UInt32 frames,
                            const AudioServerPlugInIOCycleInfo* info)
{
  return noErr;
}

OSStatus SsEndIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                          UInt32 client, UInt32 op, UInt32 frames,
                          const AudioServerPlugInIOCycleInfo* info)
{
  return noErr;
}

OSStatus SsDoIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                         AudioObjectID stream, UInt32 client, UInt32 op,
                         UInt32 frames,
                         const AudioServerPlugInIOCycleInfo* info, void* main,
                         void* secondary)
{
  auto& ring = Self(d).ring;
  auto* buf = static_cast<Float32*>(main);
  if (op == kAudioServerPlugInIOOperationWriteMix &&
      stream == kObjectStreamOutput)
  {
    UInt64 start = static_cast<UInt64>(info->mOutputTime.mSampleTime);
    for (UInt32 i = 0; i < frames * kChannels; i++)
    {
      ring[(start * kChannels + i) % ring.size()] = buf[i];
    }
  }
  else if (op == kAudioServerPlugInIOOperationReadInput &&
           stream == kObjectStreamInput)
  {
    UInt64 start = static_cast<UInt64>(info->mInputTime.mSampleTime);
    for (UInt32 i = 0; i < frames * kChannels; i++)
    {
      const UInt64 at = (start * kChannels + i) % ring.size();
      buf[i] = ring[at];
      // Consumed: silence rather than an echo if the writer stops.
      ring[at] = 0;
    }
  }
  return noErr;
}
