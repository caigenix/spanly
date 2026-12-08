# vcpkg's own arm64-linux, with one change: libusb (LGPL-2.1) is a shared library, installed beside the
# app, so it can be replaced on its own. Everything else stays static. (This file has the built-in
# triplet's name, so it takes its place: vcpkg looks at overlay triplets first.)
set(VCPKG_TARGET_ARCHITECTURE arm64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)
if(PORT STREQUAL "libusb")
  set(VCPKG_LIBRARY_LINKAGE dynamic)
endif()
