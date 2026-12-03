# vcpkg supplies the third-party libraries listed in vcpkg.json (mbedTLS, libusb, GoogleTest and
# Google Benchmark), at the versions of the vcpkg commit named by its "builtin-baseline".
# vcpkg runs in manifest mode: vcpkg.json lists the libraries, vcpkg-configuration.json points
# it at Spanly's own ports and triplets (cmake/vcpkg), the same for CMake and for vcpkg itself.
#
# A vcpkg of your own is used when VCPKG_ROOT names one that has that commit (git pull it if it is
# older), or when CMAKE_TOOLCHAIN_FILE points at one. Otherwise nothing has to be installed: the
# first configure fetches vcpkg at that commit into build/vcpkg (shared by every build folder) and
# bootstraps it, with its telemetry off. Each build folder gets its own vcpkg_installed/, filled
# from vcpkg's binary cache (~/.cache/vcpkg/archives, or %LOCALAPPDATA%\vcpkg\archives on
# Windows), so a library is only compiled once per version and computer.
#
# Included before project(): the toolchain file has to be known by then.
include_guard(GLOBAL)

file(READ "${CMAKE_CURRENT_LIST_DIR}/../vcpkg.json" spanly_manifest)
string(JSON spanly_vcpkg_baseline GET "${spanly_manifest}" builtin-baseline)
set(spanly_vcpkg_root "${CMAKE_CURRENT_LIST_DIR}/../build/vcpkg")
cmake_path(NORMAL_PATH spanly_vcpkg_root)
set(spanly_vcpkg_toolchain "${spanly_vcpkg_root}/scripts/buildsystems/vcpkg.cmake")

if(NOT CMAKE_TOOLCHAIN_FILE AND DEFINED ENV{VCPKG_ROOT})
  file(TO_CMAKE_PATH "$ENV{VCPKG_ROOT}" user_root)
  find_package(Git QUIET)
  set(missing 1)
  if(EXISTS "${user_root}/scripts/buildsystems/vcpkg.cmake" AND GIT_EXECUTABLE)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${user_root}" cat-file -e "${spanly_vcpkg_baseline}^{commit}"
                    RESULT_VARIABLE missing OUTPUT_QUIET ERROR_QUIET)
  endif()
  if(missing EQUAL 0)
    message(STATUS "Using the vcpkg in VCPKG_ROOT (${user_root})")
    set(CMAKE_TOOLCHAIN_FILE "${user_root}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "vcpkg's CMake toolchain")
  else()
    message(STATUS "VCPKG_ROOT (${user_root}) is not a vcpkg with commit ${spanly_vcpkg_baseline}: using Spanly's own")
  endif()
endif()

if(NOT CMAKE_TOOLCHAIN_FILE OR CMAKE_TOOLCHAIN_FILE STREQUAL spanly_vcpkg_toolchain)
  set(stamp "${spanly_vcpkg_root}/.spanly-baseline-${spanly_vcpkg_baseline}")
  if(NOT EXISTS "${stamp}")
    file(MAKE_DIRECTORY "${spanly_vcpkg_root}")
    # Two configures at once (two presets): the second waits, then finds vcpkg ready.
    file(LOCK "${spanly_vcpkg_root}" DIRECTORY GUARD FILE TIMEOUT 1800)
    if(NOT EXISTS "${stamp}")
      message(STATUS "Fetching vcpkg ${spanly_vcpkg_baseline} into ${spanly_vcpkg_root}")
      find_package(Git REQUIRED)
      if(NOT EXISTS "${spanly_vcpkg_root}/.git")
        execute_process(COMMAND "${GIT_EXECUTABLE}" init --quiet
                        WORKING_DIRECTORY "${spanly_vcpkg_root}" COMMAND_ERROR_IS_FATAL ANY)
      endif()
      execute_process(COMMAND "${GIT_EXECUTABLE}" fetch --quiet --depth 1
                              https://github.com/microsoft/vcpkg.git "${spanly_vcpkg_baseline}"
                      WORKING_DIRECTORY "${spanly_vcpkg_root}" COMMAND_ERROR_IS_FATAL ANY)
      execute_process(COMMAND "${GIT_EXECUTABLE}" checkout --quiet --force FETCH_HEAD
                      WORKING_DIRECTORY "${spanly_vcpkg_root}" COMMAND_ERROR_IS_FATAL ANY)
      if(CMAKE_HOST_WIN32)
        set(bootstrap "${spanly_vcpkg_root}/bootstrap-vcpkg.bat")
      else()
        set(bootstrap "${spanly_vcpkg_root}/bootstrap-vcpkg.sh")
      endif()
      execute_process(COMMAND "${bootstrap}" -disableMetrics
                      WORKING_DIRECTORY "${spanly_vcpkg_root}" COMMAND_ERROR_IS_FATAL ANY)
      file(GLOB old_stamps "${spanly_vcpkg_root}/.spanly-baseline-*")
      if(old_stamps)
        file(REMOVE ${old_stamps})
      endif()
      file(TOUCH "${stamp}")
    endif()
    file(LOCK "${spanly_vcpkg_root}" DIRECTORY RELEASE)
  endif()
  set(CMAKE_TOOLCHAIN_FILE "${spanly_vcpkg_toolchain}" CACHE FILEPATH "vcpkg's CMake toolchain" FORCE)
endif()
