// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Spanly Microphone: a CoreAudio server plug-in with one loopback device.
// Spanly plays the device's microphone into the device's output; apps record it
// from the device's input. Loaded by coreaudiod from
// /Library/Audio/Plug-Ins/HAL; no kernel extension.
#ifndef DRIVER_DRIVER_HPP_
#define DRIVER_DRIVER_HPP_

#include <CoreAudio/AudioServerPlugIn.h>

#include <atomic>

enum {
  kObjectPlugIn = kAudioObjectPlugInObject,  // 1
  kObjectDevice = 2,
  kObjectStreamInput = 3,
  kObjectStreamOutput = 4,
};

constexpr double kSampleRate = 48000;
constexpr UInt32 kChannels = 1;
constexpr UInt32 kSampleBytes = sizeof(float), kSampleBits = 32;
/// About 340 ms of loopback buffer; also the zero-time-stamp period.
constexpr UInt32 kRingFrames = 16384;

// Macros: CFSTR takes only a literal.
#define kDeviceName "Spanly Microphone"
#define kDeviceUID "com.caigenix.spanly.microphone"
#define kModelUID "com.caigenix.spanly.microphone.model"
#define kManufacturer "Spanly"

extern AudioServerPlugInDriverInterface* g_interface_ptr;
extern AudioServerPlugInHostRef g_host;

// properties.c
Boolean SsHasProperty(AudioServerPlugInDriverRef, AudioObjectID, pid_t,
                      const AudioObjectPropertyAddress*);
OSStatus SsIsPropertySettable(AudioServerPlugInDriverRef, AudioObjectID, pid_t,
                              const AudioObjectPropertyAddress*, Boolean*);
OSStatus SsGetPropertyDataSize(AudioServerPlugInDriverRef, AudioObjectID, pid_t,
                               const AudioObjectPropertyAddress*, UInt32,
                               const void*, UInt32*);
OSStatus SsGetPropertyData(AudioServerPlugInDriverRef, AudioObjectID, pid_t,
                           const AudioObjectPropertyAddress*, UInt32,
                           const void*, UInt32, UInt32*, void*);
OSStatus SsSetPropertyData(AudioServerPlugInDriverRef, AudioObjectID, pid_t,
                           const AudioObjectPropertyAddress*, UInt32,
                           const void*, UInt32, const void*);

// io.c
extern std::atomic<UInt32> g_io_count;
OSStatus SsStartIo(AudioServerPlugInDriverRef, AudioObjectID, UInt32);
OSStatus SsStopIo(AudioServerPlugInDriverRef, AudioObjectID, UInt32);
OSStatus SsGetZeroTimeStamp(AudioServerPlugInDriverRef, AudioObjectID, UInt32,
                            Float64*, UInt64*, UInt64*);
OSStatus SsWillDoIoOperation(AudioServerPlugInDriverRef, AudioObjectID, UInt32,
                             UInt32, Boolean*, Boolean*);
OSStatus SsBeginIoOperation(AudioServerPlugInDriverRef, AudioObjectID, UInt32,
                            UInt32, UInt32,
                            const AudioServerPlugInIOCycleInfo*);
OSStatus SsDoIoOperation(AudioServerPlugInDriverRef, AudioObjectID,
                         AudioObjectID, UInt32, UInt32, UInt32,
                         const AudioServerPlugInIOCycleInfo*, void*, void*);
OSStatus SsEndIoOperation(AudioServerPlugInDriverRef, AudioObjectID, UInt32,
                          UInt32, UInt32, const AudioServerPlugInIOCycleInfo*);

#endif  // DRIVER_DRIVER_HPP_
