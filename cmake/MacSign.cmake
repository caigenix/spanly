# Signs Spanly.app where `cmake --install` or CPack (Spanly-mac.dmg) has just put it: an install
# script (cmake/Packaging.cmake), run once the app is copied. CMake copies an app bundle as it is,
# so its executable is stripped here first (cmake --install --strip; CPack always). The identity,
# in order of preference:
#   $SPANLY_SIGN_IDENTITY   e.g. "Developer ID Application: Your Name (TEAMID)" (release.yml)
#   "Apple Development: …"  from Xcode (Settings › Accounts, a free Apple ID will do). It has a
#                           Team ID, so the login item still opens Spanly after the next install,
#                           and Screen Recording and Accessibility stay granted
#   "Spanly Local Signing"  a self-signed identity in your keychain: Screen Recording and
#                           Accessibility stay granted, but without a Team ID macOS ties the login
#                           item to this exact build, and it stops opening Spanly once another is
#                           installed
#   ad-hoc                  the same, and both must be granted again after each install
set(app "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/Spanly.app")
set(driver "${app}/Contents/Resources/SpanlyMicrophone.driver")

if(CMAKE_INSTALL_DO_STRIP)
  execute_process(COMMAND "${spanly_strip}" -x "${app}/Contents/MacOS/Spanly" COMMAND_ERROR_IS_FATAL ANY)
endif()

set(identity "$ENV{SPANLY_SIGN_IDENTITY}")
set(label "${identity}")
if(NOT identity)
  # Valid ones only (an expired certificate stays in the keychain).
  execute_process(COMMAND security find-identity -v -p codesigning OUTPUT_VARIABLE identities ERROR_QUIET)
  if(identities MATCHES "([0-9A-F]+) \"(Apple Development: [^\"]+)\"")
    set(identity "${CMAKE_MATCH_1}")
    set(label "${CMAKE_MATCH_2}")
  endif()
endif()
if(NOT identity)
  # Self-signed, so never "valid": from the whole list.
  execute_process(COMMAND security find-identity -p codesigning OUTPUT_VARIABLE identities ERROR_QUIET)
  foreach(name "Spanly Local Signing" "SideScreen Local Signing")
    if(identities MATCHES "([0-9A-F]+) \"${name}\"")
      set(identity "${CMAKE_MATCH_1}")
      set(label "${name}")
      break()
    endif()
  endforeach()
endif()
if(NOT identity)
  set(identity -)
  set(label "ad-hoc: Screen Recording and Accessibility must be granted again")
endif()
message(STATUS "Signing: ${app} (${label})")

set(runtime "")
set(driver_identity -) # coreaudiod loads only drivers with a trusted signature: Developer ID, or ad-hoc
if(identity MATCHES "^Developer ID")
  set(runtime --options runtime --timestamp)
  set(driver_identity "${identity}")
endif()
execute_process(COMMAND codesign --force --sign "${driver_identity}" ${runtime} "${driver}" COMMAND_ERROR_IS_FATAL ANY)
# The libraries in Contents/Frameworks (libusb) are signed before the app that holds them.
file(GLOB libraries "${app}/Contents/Frameworks/*.dylib")
foreach(library IN LISTS libraries)
  execute_process(COMMAND codesign --force --sign "${identity}" ${runtime} "${library}" COMMAND_ERROR_IS_FATAL ANY)
endforeach()
execute_process(COMMAND codesign --force --sign "${identity}" ${runtime} --identifier com.caigenix.spanly "${app}"
                COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND codesign --verify --strict "${app}" COMMAND_ERROR_IS_FATAL ANY)
