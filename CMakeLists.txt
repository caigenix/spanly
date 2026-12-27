cmake_minimum_required(VERSION 3.24)
include(cmake/Version.cmake)
# Only the API documentation (the docs preset): no compiler, and no libraries from vcpkg.
option(SPANLY_DOCS_ONLY "Configure only the docs target (Doxygen)" OFF)
if(SPANLY_DOCS_ONLY)
  project(spanly VERSION ${SPANLY_VERSION_NUMBER} LANGUAGES NONE)
  include(cmake/Docs.cmake)
  return()
endif()
# Third-party libraries come from vcpkg (vcpkg.json); the benchmarks need its "benchmarks" feature.
option(SPANLY_BENCHMARKS "Build the Google Benchmark programs in bench/" OFF)
if(SPANLY_BENCHMARKS)
  list(APPEND VCPKG_MANIFEST_FEATURES benchmarks)
endif()
include(cmake/Vcpkg.cmake)
project(spanly VERSION ${SPANLY_VERSION_NUMBER} LANGUAGES C CXX)

# Spanly for Mac, Windows and Linux: one C++ codebase. The shared core (protocol, crypto,
# links, sessions) is in src/core; each OS has its backend in src/platform/<os>.

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # for clang-tidy
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "")
endif()


# sccache, when installed, caches compiled objects across build folders (and in CI across runs).
# Visual Studio projects can't use a compiler launcher, so Windows builds without it.
option(SPANLY_SCCACHE "Compile through sccache if it is installed" ON)
find_program(SPANLY_SCCACHE_PROGRAM sccache)
if(SPANLY_SCCACHE AND SPANLY_SCCACHE_PROGRAM AND NOT CMAKE_GENERATOR MATCHES "Visual Studio")
  set(CMAKE_C_COMPILER_LAUNCHER "${SPANLY_SCCACHE_PROGRAM}")
  set(CMAKE_CXX_COMPILER_LAUNCHER "${SPANLY_SCCACHE_PROGRAM}")
  message(STATUS "Compiling through ${SPANLY_SCCACHE_PROGRAM}")
endif()
include(cmake/Dependencies.cmake)

# Warnings fail the build for Spanly's own targets (created from here on; not the dependencies).
option(SPANLY_WERROR "Treat compiler warnings as errors" ON)
set(CMAKE_COMPILE_WARNING_AS_ERROR ${SPANLY_WERROR})

add_library(spanly_core STATIC
  src/core/log.cpp
  src/core/protocol/nal.cpp
  src/core/protocol/protocol.cpp
  src/core/security/crypto.cpp
  src/core/security/code_pairing.cpp
  src/core/security/paired.cpp
  src/core/protocol/flow.cpp
  src/core/link/link.cpp
  src/core/link/net.cpp
  src/core/link/tcp_link.cpp
  src/core/link/tcp_link_input.cpp
  src/core/link/listeners.cpp
  src/core/discovery/beacon.cpp
  src/core/link/usb.cpp
  src/core/link/usb_io.cpp
  src/core/link/udp_video.cpp
  src/core/link/fec.cpp
  src/core/media/audio_codec.cpp
  src/core/security/records.cpp
  src/core/link/send_queue.cpp
  src/core/media/nv12.cpp
  src/core/protocol/hid.cpp
  src/core/link/plain_link.cpp
  src/core/link/usbmux.cpp
  src/core/link/tcp_client.cpp
  src/core/discovery/discovery.cpp
  src/core/discovery/viewer_hosts.cpp
  src/core/security/update.cpp
)
target_include_directories(spanly_core PUBLIC src "${PROJECT_BINARY_DIR}/generated")
# The menu's translations, apart from the platform so the tests can check them:
# the build makes them into C++ from po/*.po (cmake/Translations.cmake).
file(GLOB spanly_po CONFIGURE_DEPENDS po/*.po)
set(spanly_translations "${PROJECT_BINARY_DIR}/generated/translations.cpp")
add_custom_command(OUTPUT "${spanly_translations}"
  COMMAND "${CMAKE_COMMAND}" -P "${PROJECT_SOURCE_DIR}/cmake/Translations.cmake" tables
          "${spanly_translations}"
  DEPENDS "${PROJECT_SOURCE_DIR}/cmake/Translations.cmake" ${spanly_po}
  COMMENT "Making the translations from po/*.po" VERBATIM)
add_library(spanly_i18n STATIC src/app/i18n.cpp "${spanly_translations}")
# Core's compiler settings (warnings, and /utf-8 for the translations' text),
# without linking core twice.
target_compile_options(spanly_i18n PRIVATE $<TARGET_PROPERTY:spanly_core,INTERFACE_COMPILE_OPTIONS>)
target_include_directories(spanly_i18n PUBLIC src)
configure_file(cmake/version.hpp.in generated/spanly/version.hpp @ONLY)
# Updates (src/app/updater.hpp): where Spanly finds the latest release's update file, and the public
# key that file's signature is checked with. Without the key (scripts/make-update-key.sh makes the
# pair) Spanly offers no updates.
set(SPANLY_UPDATE_URL "https://github.com/caigenix/spanly/releases/latest/download/spanly-update.txt"
    CACHE STRING "The latest release's update file (spanly-update.txt)")
set(SPANLY_UPDATE_KEY "${PROJECT_SOURCE_DIR}/packaging/update-key.pem"
    CACHE FILEPATH "The public key update files are signed for (PEM)")
set(SPANLY_UPDATE_KEY_PEM "")
if(EXISTS "${SPANLY_UPDATE_KEY}")
  file(READ "${SPANLY_UPDATE_KEY}" SPANLY_UPDATE_KEY_PEM)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${SPANLY_UPDATE_KEY}")
else()
  message(STATUS "No update key (${SPANLY_UPDATE_KEY}): this build offers no updates")
endif()
configure_file(cmake/update.hpp.in generated/spanly/update.hpp @ONLY)
file(WRITE "${PROJECT_BINARY_DIR}/version.txt" "${SPANLY_VERSION}\n") # read by scripts/windows/make-payload.ps1
target_link_libraries(spanly_core PUBLIC spanly::mbedcrypto spanly::libusb spanly::opus)
if(WIN32)
  target_link_libraries(spanly_core PUBLIC ws2_32 iphlpapi bcrypt)
  target_compile_definitions(spanly_core PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00 UNICODE _UNICODE)
endif()
find_package(Threads REQUIRED)
target_link_libraries(spanly_core PUBLIC Threads::Threads)

if(MSVC)
  # C4062: a switch over an enum that leaves out one of its values, which -Wall has elsewhere.
  target_compile_options(spanly_core PUBLIC /W4 /w14062 /permissive- /utf-8)
else()
  target_compile_options(spanly_core PUBLIC -Wall -Wextra -Wpedantic
                                            $<$<CXX_COMPILER_ID:Clang,AppleClang>:-Wno-gnu-zero-variadic-macro-arguments>)
endif()
# The shared code and the tests also mix no signed and unsigned numbers, lose no digits, reuse no name
# inside another's scope and cast nothing the C way (AGENTS.md, "Rules from safety-critical code").
# The platform's code doesn't have these: there the C APIs' own types and macros decide.
set(spanly_strict_warnings "")
if(NOT MSVC)
  set(spanly_strict_warnings -Wshadow -Wconversion -Wsign-conversion -Wdouble-promotion -Wold-style-cast
                             -Wcast-qual -Wformat=2 -Wnon-virtual-dtor -Woverloaded-virtual -Wextra-semi)
endif()
target_compile_options(spanly_core PRIVATE ${spanly_strict_warnings})
target_compile_options(spanly_i18n PRIVATE ${spanly_strict_warnings})
include(cmake/Checks.cmake) # sanitizers and fuzzing

# The app: the shared session logic (src/app) on top of a platform backend.
if(APPLE)
  add_library(spanly_platform STATIC
    src/platform/mac/app_sound.cpp
    src/platform/mac/app_windows.cpp
    src/platform/mac/audio.cpp
    src/platform/mac/capture.cpp
    src/platform/mac/cursor.cpp
    src/platform/mac/display.cpp
    src/platform/mac/encoder.cpp
    src/platform/mac/events.cpp
    src/platform/mac/input.cpp
    src/platform/mac/pointer.cpp
    src/platform/mac/system.cpp
    src/platform/mac/tray.cpp
    src/platform/mac/update.cpp
    src/platform/mac/video_layer.cpp
    src/platform/mac/video_window.cpp
    src/platform/mac/viewer_dialog.cpp
    src/platform/mac/viewer_window.cpp
    src/platform/posix/process.cpp
  )
  target_link_libraries(spanly_platform PUBLIC spanly_core objc
    "-framework AppKit" "-framework ApplicationServices" "-framework AudioToolbox" "-framework AVFoundation" "-framework QuartzCore" "-framework CoreAudio" "-framework CoreFoundation" "-framework CoreGraphics"
    "-framework CoreMedia" "-framework CoreVideo" "-framework Foundation" "-framework IOKit" "-framework ScreenCaptureKit" "-framework Security" "-framework ServiceManagement"
    "-framework SystemConfiguration" "-framework VideoToolbox")
  target_compile_options(spanly_platform PRIVATE -fblocks)
endif()

if(WIN32)
  add_library(spanly_platform STATIC
    src/platform/common/file_store.cpp
    src/platform/windows/audio.cpp
    src/platform/windows/capture.cpp
    src/platform/windows/display.cpp
    src/platform/windows/encoder.cpp
    src/platform/windows/encoder_hw.cpp
    src/platform/windows/gpu_convert.cpp
    src/platform/windows/h264_decoder.cpp
    src/platform/windows/input.cpp
    src/platform/windows/instance.cpp
    src/platform/windows/pointer.cpp
    src/platform/windows/system.cpp
    src/platform/windows/text_scale.cpp
    src/platform/windows/tray.cpp
    src/platform/windows/update.cpp
    src/platform/windows/video_window.cpp
    src/platform/windows/viewer_dialog.cpp
    src/platform/windows/viewer_window.cpp
  )
  # comctl32: task dialogs, which need Common Controls 6 (packaging/windows/spanly.manifest).
  # winhttp: downloading updates.
  target_link_libraries(spanly_platform PUBLIC spanly_core d3d11 dxgi mf mfplat mfuuid ole32 oleaut32 shell32 user32 gdi32
                        advapi32 comctl32 winhttp)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  find_package(PkgConfig)
  if(PKG_CONFIG_FOUND)
    # x11, xtst and xrandr: X11 desktops, without the desktop portal (src/platform/linux/x11.hpp).
    pkg_check_modules(SPANLY_LINUX IMPORTED_TARGET gstreamer-1.0 gstreamer-app-1.0 gstreamer-video-1.0 gio-2.0 gio-unix-2.0
                      gtk+-3.0 x11 xtst xrandr)
  endif()
  if(SPANLY_LINUX_FOUND)
    add_library(spanly_platform STATIC
      src/platform/common/file_store.cpp
      src/platform/linux/audio.cpp
      src/platform/linux/capture.cpp
      src/platform/linux/display.cpp
      src/platform/linux/encoder.cpp
      src/platform/linux/pointer.cpp
      src/platform/linux/portal.cpp
      src/platform/linux/screen.cpp
      src/platform/linux/system.cpp
      src/platform/linux/tray.cpp
      src/platform/linux/update.cpp
      src/platform/linux/va.cpp
      src/platform/linux/video_window.cpp
      src/platform/linux/viewer_window.cpp
      src/platform/linux/x11.cpp
      src/platform/posix/process.cpp
    )
    # CMAKE_DL_LIBS: dlopen, for libcurl (src/platform/linux/update.cpp).
    target_link_libraries(spanly_platform PUBLIC spanly_core PkgConfig::SPANLY_LINUX ${CMAKE_DL_LIBS})
  else()
    message(STATUS "GStreamer/GLib/GTK/X11 development files not found: building the core and tests only")
  endif()
endif()

if(TARGET spanly_platform)
  add_executable(spanly
    src/app/main.cpp
    src/app/app.cpp
    src/app/host/controller.cpp
    src/app/host/controller_input.cpp
    src/app/host/controller_pairing.cpp
    src/app/host/controller_mux.cpp
    src/app/host/controller_share.cpp
    src/app/menu.cpp
    src/app/menu_display.cpp
    src/app/options.cpp
    src/app/host/session.cpp
    src/app/host/session_hello.cpp
    src/app/host/session_stream.cpp
    src/app/host/session_tuning.cpp
    src/app/host/stream.cpp
    src/app/settings.cpp
    src/app/host/stats.cpp
    src/app/updater.cpp
    src/app/viewer/viewer.cpp
    src/app/viewer/viewer_menu.cpp
    src/app/viewer/viewer_session.cpp
  )
  target_link_libraries(spanly PRIVATE spanly_platform spanly_i18n)
  target_compile_options(spanly PRIVATE ${spanly_strict_warnings})
  if(WIN32)
    set_target_properties(spanly PROPERTIES WIN32_EXECUTABLE ON) # no console window
    configure_file(packaging/windows/spanly.rc.in generated/spanly.rc @ONLY)
    target_sources(spanly PRIVATE "${PROJECT_BINARY_DIR}/generated/spanly.rc"
                                  packaging/windows/spanly.manifest)
    if(MSVC)
      target_link_options(spanly PRIVATE /ENTRY:mainCRTStartup)
    endif()
  endif()
  if(APPLE)
    # Spanly.app (packaging/macos/Info.plist.in), with its icon and, in its Resources, the
    # "Spanly Microphone" audio driver (src/driver) that the menu installs when first needed.
    # Installing it signs it (cmake/MacSign.cmake).
    set_target_properties(spanly PROPERTIES MACOSX_BUNDLE ON OUTPUT_NAME Spanly
                          MACOSX_BUNDLE_INFO_PLIST "${PROJECT_SOURCE_DIR}/packaging/macos/Info.plist.in")
    target_sources(spanly PRIVATE assets/AppIcon.icns)
    set_source_files_properties(assets/AppIcon.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    # The login item: a launchd agent that also reopens Spanly after a crash (src/platform/mac/events.cpp).
    target_sources(spanly PRIVATE packaging/macos/com.caigenix.spanly.agent.plist)
    set_source_files_properties(packaging/macos/com.caigenix.spanly.agent.plist
                                PROPERTIES MACOSX_PACKAGE_LOCATION Library/LaunchAgents)

    add_library(spanly_microphone MODULE src/driver/io.cpp src/driver/plugin.cpp src/driver/properties.cpp)
    target_include_directories(spanly_microphone PRIVATE src)
    target_compile_options(spanly_microphone PRIVATE -Wall -Wextra -Wno-unused-parameter)
    target_link_libraries(spanly_microphone PRIVATE "-framework CoreAudio" "-framework CoreFoundation")
    set_target_properties(spanly_microphone PROPERTIES BUNDLE ON BUNDLE_EXTENSION driver OUTPUT_NAME SpanlyMicrophone
                          MACOSX_BUNDLE_INFO_PLIST "${PROJECT_SOURCE_DIR}/src/driver/Info.plist"
                          LIBRARY_OUTPUT_DIRECTORY "$<TARGET_BUNDLE_CONTENT_DIR:spanly>/Resources")
    # coreaudiod loads only signed drivers: ad-hoc here, for the app run from the build folder.
    add_custom_command(TARGET spanly_microphone POST_BUILD
                       COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:spanly_microphone>" VERBATIM)
    add_dependencies(spanly spanly_microphone)

    # libusb is a shared library (cmake/vcpkg/triplets), in Contents/Frameworks, where the app
    # finds it (@rpath), both in the build folder and installed. Named by its install name.
    get_target_property(libusb_soname libusb::usb-1.0 IMPORTED_SONAME_RELEASE)
    if(NOT libusb_soname)
      get_target_property(libusb_soname libusb::usb-1.0 IMPORTED_LOCATION_RELEASE)
    endif()
    get_filename_component(libusb_name "${libusb_soname}" NAME)
    add_custom_command(TARGET spanly POST_BUILD
                       COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_BUNDLE_CONTENT_DIR:spanly>/Frameworks"
                       COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:libusb::usb-1.0>"
                               "$<TARGET_BUNDLE_CONTENT_DIR:spanly>/Frameworks/${libusb_name}"
                       VERBATIM)
    set_target_properties(spanly PROPERTIES BUILD_WITH_INSTALL_RPATH ON
                          INSTALL_RPATH "@executable_path/../Frameworks")
  elseif(UNIX)
    # libusb is a shared library (cmake/vcpkg/triplets): installed in lib/spanly, or beside spanly
    # in the .tar.gz (cmake/Packaging.cmake).
    set_target_properties(spanly PROPERTIES INSTALL_RPATH "$ORIGIN/../lib/spanly;$ORIGIN")
  endif()
endif()

# Tests (GoogleTest): the shared protocol, crypto and flow-control rules (same vectors as the
# Android app), the links end to end, and the streams devices share. CTest runs each test on its own.
enable_testing()
include(GoogleTest)
add_executable(spanly_tests tests/protocol_test.cpp tests/crypto_test.cpp tests/flow_test.cpp tests/link_test.cpp
  tests/pairing_test.cpp tests/nv12_test.cpp tests/viewer_test.cpp tests/input_test.cpp
  tests/usbmux_test.cpp tests/update_test.cpp tests/fec_test.cpp
  tests/udp_fec_test.cpp tests/audio_test.cpp
  tests/udp_link_test.cpp tests/memory_test.cpp
  # Streams need only the platform's interfaces: the tests give their own capture and encoder.
  tests/stream_test.cpp src/app/host/stream.cpp
  # The host whole (Controller and its sessions), given the tests' parts instead of the system's
  # (src/app/app.cpp makes those); tests/fake_platform.cpp has the few functions it calls.
  tests/host_test.cpp tests/fake_platform.cpp
  src/app/host/controller.cpp src/app/host/controller_input.cpp src/app/host/controller_mux.cpp
  src/app/host/controller_pairing.cpp src/app/host/controller_share.cpp src/app/host/session.cpp src/app/host/session_hello.cpp
  src/app/host/session_stream.cpp src/app/host/session_tuning.cpp src/app/host/stats.cpp
  src/app/settings.cpp
  tests/options_test.cpp src/app/options.cpp)
target_include_directories(spanly_tests PRIVATE "${PROJECT_SOURCE_DIR}") # "tests/..."
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # The settings file, in a folder the test names itself (platform.hpp's ConfigDirectory).
  target_sources(spanly_tests PRIVATE tests/file_store_test.cpp src/platform/common/file_store.cpp)
endif()
target_link_libraries(spanly_tests PRIVATE spanly_core spanly_i18n GTest::gtest_main)
target_compile_options(spanly_tests PRIVATE ${spanly_strict_warnings})
if(MSVC AND SPANLY_MSVC_ANALYZE)
  # GoogleTest's EXPECT_EQ with a constant on each side reads as C6326 to the analyzer.
  target_compile_options(spanly_tests PRIVATE /wd6326)
endif()
gtest_discover_tests(spanly_tests DISCOVERY_MODE PRE_TEST)
# The work done for every frame allocates nothing once warm. A program of its own: it replaces
# operator new to count allocations, which a sanitizer's allocator doesn't allow (it brings its own).
if(NOT SPANLY_SANITIZE AND NOT SPANLY_FUZZ)
  add_executable(spanly_alloc_tests tests/alloc_test.cpp)
  target_link_libraries(spanly_alloc_tests PRIVATE spanly_core GTest::gtest_main)
  target_compile_options(spanly_alloc_tests PRIVATE ${spanly_strict_warnings})
  if(MSVC AND SPANLY_MSVC_ANALYZE)
    # A counting operator new has none of the CRT's SAL annotations (C28251); EXPECT_EQ with a
    # constant on each side reads as C6326, as in spanly_tests.
    target_compile_options(spanly_alloc_tests PRIVATE /wd28251 /wd6326)
  endif()
  gtest_discover_tests(spanly_alloc_tests DISCOVERY_MODE PRE_TEST)
endif()
# The translations are up to date: po/spanly.pot has every text in src/app and
# each po/*.po has them all (else: run cmake -P cmake/Translations.cmake update).
add_test(NAME translations_up_to_date
         COMMAND "${CMAKE_COMMAND}" -P "${PROJECT_SOURCE_DIR}/cmake/Translations.cmake" check)
# The same tests under Valgrind memcheck (linux-valgrind preset): leaks, reads of uninitialised
# memory and invalid accesses, with no sanitizer build. Suppressions: tests/valgrind.supp.
option(SPANLY_VALGRIND "Also run the tests under Valgrind memcheck" OFF)
if(SPANLY_VALGRIND)
  find_program(SPANLY_VALGRIND_COMMAND valgrind REQUIRED)
  add_test(NAME spanly_tests_valgrind
           COMMAND ${SPANLY_VALGRIND_COMMAND} --error-exitcode=1 --leak-check=full
                   --show-leak-kinds=definite,indirect,possible --errors-for-leak-kinds=definite,indirect,possible
                   --track-origins=yes --suppressions=${PROJECT_SOURCE_DIR}/tests/valgrind.supp $<TARGET_FILE:spanly_tests>)
endif()
if(SPANLY_FUZZ)
  add_subdirectory(fuzz)
endif()

# Benchmarks (Google Benchmark): the work done for every frame. Run out/build/<preset>/spanly_benchmarks;
# the CTest entry only checks that each one runs.
if(SPANLY_BENCHMARKS)
  add_executable(spanly_benchmarks bench/core_bench.cpp)
  target_link_libraries(spanly_benchmarks PRIVATE spanly_core benchmark::benchmark_main)
  target_compile_options(spanly_benchmarks PRIVATE ${spanly_strict_warnings})
  add_test(NAME spanly_benchmarks COMMAND spanly_benchmarks --benchmark_min_time=1x)
endif()

include(cmake/Packaging.cmake)
include(cmake/Docs.cmake) # the docs target, where Doxygen is installed
