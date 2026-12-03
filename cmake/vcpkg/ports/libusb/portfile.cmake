# libusb 1.0.30, built with libusb-cmake (the libusb project's CMake build), as Spanly built it
# before it used vcpkg. vcpkg's own libusb port uses autotools on Linux and macOS, which every
# computer would then need installed (autoconf, autoconf-archive, automake, libtool).
vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO libusb/libusb-cmake
    REF bd098071279b954acd491a4da34fd999b66a5afb # v1.0.30-0
    SHA512 35cba45592c8e744bb209dda798902a9805b0247c0313cdfc43ef614ad25555185d713c69c0477a6083047329aff215de4e7da0c0ee221c7909dac17aebf7a0c
    HEAD_REF main
)
# libusb-cmake has libusb itself as a git submodule, which GitHub's archives leave out.
vcpkg_from_github(
    OUT_SOURCE_PATH LIBUSB_SOURCE_PATH
    REPO libusb/libusb
    REF "v${VERSION}"
    SHA512 3251c9f41e900efa13caf981483f46886c8434bf4c30f3fd3073921b06be9977cebcf4a18f7bc46db86e33d7f19752296377be9050abfb8d887ffeb377864647
    HEAD_REF master
)
file(REMOVE_RECURSE "${SOURCE_PATH}/libusb")
file(COPY "${LIBUSB_SOURCE_PATH}/" DESTINATION "${SOURCE_PATH}/libusb")

string(COMPARE EQUAL "${VCPKG_LIBRARY_LINKAGE}" "dynamic" BUILD_SHARED)
vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DLIBUSB_BUILD_SHARED_LIBS=${BUILD_SHARED}
        -DLIBUSB_BUILD_TESTING=OFF
        -DLIBUSB_BUILD_EXAMPLES=OFF
        -DLIBUSB_ENABLE_LOGGING=OFF
        # Device lists are polled, so Linux needs no udev.
        -DLIBUSB_ENABLE_UDEV=OFF
    MAYBE_UNUSED_VARIABLES
        LIBUSB_ENABLE_UDEV
)
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(PACKAGE_NAME libusb CONFIG_PATH lib/cmake/libusb)
# libusb-cmake exports its target (libusb::usb-1.0) but installs no package file for find_package.
file(WRITE "${CURRENT_PACKAGES_DIR}/share/libusb/libusb-config.cmake" [[
include(CMakeFindDependencyMacro)
if(UNIX)
  find_dependency(Threads)
endif()
include("${CMAKE_CURRENT_LIST_DIR}/usb-1.0-targets.cmake")
]])
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
vcpkg_install_copyright(FILE_LIST "${LIBUSB_SOURCE_PATH}/COPYING")
