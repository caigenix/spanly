# Apple silicon + Intel in one library, for the universal Spanly.app (macos-universal preset).
set(VCPKG_TARGET_ARCHITECTURE arm64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Darwin)
set(VCPKG_OSX_ARCHITECTURES "arm64;x86_64")
set(VCPKG_OSX_DEPLOYMENT_TARGET 14.0)
# libusb (LGPL-2.1) is a shared library, beside the app, so it can be replaced on its own.
if(PORT STREQUAL "libusb")
  set(VCPKG_LIBRARY_LINKAGE dynamic)
endif()
