// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The plug-in's entry points: COM-style interface, factory, and the calls with
// nothing to do.
#include <CoreFoundation/CoreFoundation.h>

#include "driver/driver.hpp"

static HRESULT SsQueryInterface(void* driver, REFIID uuid, LPVOID* out) {
  CFUUIDRef requested = CFUUIDCreateFromUUIDBytes(nullptr, uuid);
  Boolean ok = CFEqual(requested, IUnknownUUID) ||
               CFEqual(requested, kAudioServerPlugInDriverInterfaceUUID);
  CFRelease(requested);
  if (!ok) return E_NOINTERFACE;
  Self(driver).references.fetch_add(1);
  *out = driver;  // the only interface it has, besides IUnknown
  return S_OK;
}

static ULONG SsAddRef(void* driver) {
  return Self(driver).references.fetch_add(1) + 1;
}

static ULONG SsRelease(void* driver) {
  std::atomic<UInt32>& references = Self(driver).references;
  UInt32 n = references.load();
  if (n > 0) n = references.fetch_sub(1) - 1;
  return n;
}

static OSStatus SsInitialize(AudioServerPlugInDriverRef driver,
                             AudioServerPlugInHostRef host) {
  Self(driver).host = host;
  return noErr;
}

static OSStatus SsCreateDevice(AudioServerPlugInDriverRef d,
                               CFDictionaryRef desc,
                               const AudioServerPlugInClientInfo* c,
                               AudioObjectID* out) {
  return kAudioHardwareUnsupportedOperationError;
}

static OSStatus SsDestroyDevice(AudioServerPlugInDriverRef d,
                                AudioObjectID id) {
  return kAudioHardwareUnsupportedOperationError;
}

static OSStatus SsAddDeviceClient(AudioServerPlugInDriverRef d,
                                  AudioObjectID id,
                                  const AudioServerPlugInClientInfo* c) {
  return noErr;
}
static OSStatus SsRemoveDeviceClient(AudioServerPlugInDriverRef d,
                                     AudioObjectID id,
                                     const AudioServerPlugInClientInfo* c) {
  return noErr;
}
static OSStatus SsPerformConfigChange(AudioServerPlugInDriverRef d,
                                      AudioObjectID id, UInt64 action,
                                      void* info) {
  return noErr;
}
static OSStatus SsAbortConfigChange(AudioServerPlugInDriverRef d,
                                    AudioObjectID id, UInt64 action,
                                    void* info) {
  return noErr;
}

// Named in Info.plist (CFPlugInFactories).
extern "C" void* Spanly_Create(CFAllocatorRef allocator,
                               CFUUIDRef requested_type) {
  if (!CFEqual(requested_type, kAudioServerPlugInTypeUUID)) return nullptr;
  // One per process: CoreAudio looks for the driver by this function alone, and
  // calls it for as long as its process runs.
  static AudioServerPlugInDriverInterface calls = {
      nullptr,
      SsQueryInterface,
      SsAddRef,
      SsRelease,
      SsInitialize,
      SsCreateDevice,
      SsDestroyDevice,
      SsAddDeviceClient,
      SsRemoveDeviceClient,
      SsPerformConfigChange,
      SsAbortConfigChange,
      SsHasProperty,
      SsIsPropertySettable,
      SsGetPropertyDataSize,
      SsGetPropertyData,
      SsSetPropertyData,
      SsStartIo,
      SsStopIo,
      SsGetZeroTimeStamp,
      SsWillDoIoOperation,
      SsBeginIoOperation,
      SsDoIoOperation,
      SsEndIoOperation,
  };
  // One per process: as above.
  static Driver driver{.calls = &calls};
  return &driver;
}
