// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Real-time I/O: a ring buffer that the output side (Spanly playing the
// tablet's microphone) writes and the input side (apps recording) reads, on one
// shared clock.
#include <mach/mach_time.h>
#include <string.h>

#include "driver/driver.hpp"

void SsSetRunning(int running);

std::atomic<UInt32> g_io_count{0};
static Float32 g_ring[kRingFrames * kChannels];
static Float64 g_ticks_per_frame = 0;
static UInt64 g_anchor_host_time = 0;
static UInt64 g_periods = 0;

OSStatus SsStartIo(AudioServerPlugInDriverRef d, AudioObjectID id,
                   UInt32 client) {
  if (g_io_count.fetch_add(1) == 0) {
    mach_timebase_info_data_t tb;
    mach_timebase_info(&tb);
    Float64 host_ticks_per_second =
        1e9 * static_cast<Float64>(tb.denom) / static_cast<Float64>(tb.numer);
    g_ticks_per_frame = host_ticks_per_second / kSampleRate;
    g_anchor_host_time = mach_absolute_time();
    g_periods = 0;
    memset(g_ring, 0, sizeof(g_ring));
    SsSetRunning(1);
    AudioObjectPropertyAddress running = {kAudioDevicePropertyDeviceIsRunning,
                                          kAudioObjectPropertyScopeGlobal,
                                          kAudioObjectPropertyElementMain};
    if (g_host) g_host->PropertiesChanged(g_host, kObjectDevice, 1, &running);
  }
  return noErr;
}

OSStatus SsStopIo(AudioServerPlugInDriverRef d, AudioObjectID id,
                  UInt32 client) {
  UInt32 n = g_io_count.load();
  if (n > 0 && g_io_count.fetch_sub(1) == 1) {
    SsSetRunning(0);
    AudioObjectPropertyAddress running = {kAudioDevicePropertyDeviceIsRunning,
                                          kAudioObjectPropertyScopeGlobal,
                                          kAudioObjectPropertyElementMain};
    if (g_host) g_host->PropertiesChanged(g_host, kObjectDevice, 1, &running);
  }
  return noErr;
}

// The device's clock: one "zero time stamp" per trip around the ring, anchored
// at StartIO.
OSStatus SsGetZeroTimeStamp(AudioServerPlugInDriverRef d, AudioObjectID id,
                            UInt32 client, Float64* sample_time,
                            UInt64* host_time, UInt64* seed) {
  Float64 ticks_per_ring = g_ticks_per_frame * kRingFrames;
  UInt64 now = mach_absolute_time();
  UInt64 next = g_anchor_host_time +
                static_cast<UInt64>((g_periods + 1) * ticks_per_ring);
  if (next <= now) g_periods++;
  *sample_time = static_cast<Float64>(g_periods) * kRingFrames;
  *host_time =
      g_anchor_host_time + static_cast<UInt64>(g_periods * ticks_per_ring);
  *seed = 1;
  return noErr;
}

OSStatus SsWillDoIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                             UInt32 client, UInt32 op, Boolean* will_do,
                             Boolean* in_place) {
  *will_do = op == kAudioServerPlugInIOOperationReadInput ||
             op == kAudioServerPlugInIOOperationWriteMix;
  *in_place = true;
  return noErr;
}

OSStatus SsBeginIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                            UInt32 client, UInt32 op, UInt32 frames,
                            const AudioServerPlugInIOCycleInfo* info) {
  return noErr;
}

OSStatus SsEndIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                          UInt32 client, UInt32 op, UInt32 frames,
                          const AudioServerPlugInIOCycleInfo* info) {
  return noErr;
}

OSStatus SsDoIoOperation(AudioServerPlugInDriverRef d, AudioObjectID id,
                         AudioObjectID stream, UInt32 client, UInt32 op,
                         UInt32 frames,
                         const AudioServerPlugInIOCycleInfo* info, void* main,
                         void* secondary) {
  auto* buf = static_cast<Float32*>(main);
  if (op == kAudioServerPlugInIOOperationWriteMix &&
      stream == kObjectStreamOutput) {
    UInt64 start = static_cast<UInt64>(info->mOutputTime.mSampleTime);
    for (UInt32 i = 0; i < frames * kChannels; i++)
      g_ring[(start * kChannels + i) % (kRingFrames * kChannels)] = buf[i];
  } else if (op == kAudioServerPlugInIOOperationReadInput &&
             stream == kObjectStreamInput) {
    UInt64 start = static_cast<UInt64>(info->mInputTime.mSampleTime);
    for (UInt32 i = 0; i < frames * kChannels; i++) {
      UInt64 at = (start * kChannels + i) % (kRingFrames * kChannels);
      buf[i] = g_ring[at];
      // Consumed: silence rather than an echo if the writer stops.
      g_ring[at] = 0;
    }
  }
  return noErr;
}
