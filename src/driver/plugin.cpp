// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The plug-in's entry points: COM-style interface, factory, and the calls with
// nothing to do.
#include <CoreFoundation/CoreFoundation.h>

#include "driver/driver.hpp"

AudioServerPlugInHostRef g_host = NULL;
static std::atomic<UInt32> g_ref_count{0};
static HRESULT SsQueryInterface(void* driver, REFIID uuid, LPVOID* out) {
  CFUUIDRef requested = CFUUIDCreateFromUUIDBytes(NULL, uuid);
  Boolean ok = CFEqual(requested, IUnknownUUID) ||
               CFEqual(requested, kAudioServerPlugInDriverInterfaceUUID);
  CFRelease(requested);
  if (!ok) return E_NOINTERFACE;
  g_ref_count.fetch_add(1);
  // The driver ref (a pointer to the interface pointer), as COM expects.
  *out = &g_interface_ptr;
  return S_OK;
}

static ULONG SsAddRef(void* driver) { return g_ref_count.fetch_add(1) + 1; }

static ULONG SsRelease(void* driver) {
  UInt32 n = g_ref_count.load();
  if (n > 0) n = g_ref_count.fetch_sub(1) - 1;
  return n;
}

static OSStatus SsInitialize(AudioServerPlugInDriverRef driver,
                             AudioServerPlugInHostRef host) {
  g_host = host;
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

static AudioServerPlugInDriverInterface g_interface = {
    NULL,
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

AudioServerPlugInDriverInterface* g_interface_ptr = &g_interface;
static AudioServerPlugInDriverRef g_driver_ref = &g_interface_ptr;

// Named in Info.plist (CFPlugInFactories).
extern "C" void* Spanly_Create(CFAllocatorRef allocator,
                               CFUUIDRef requested_type) {
  if (!CFEqual(requested_type, kAudioServerPlugInTypeUUID)) return NULL;
  return g_driver_ref;
}
