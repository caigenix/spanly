# What `cmake --install` installs (into out/install/<preset> with the presets; --prefix elsewhere),
# and CPack's downloads for the releases page, made from the same install (into out/package):
#   Mac      Spanly.app, signed (cmake/MacSign.cmake); Spanly-mac.zip (cpack --preset macos-universal;
#            release.yml notarizes it)
#   Linux    a .deb and a .tar.gz (cpack --preset linux-release)
#   Windows  a .zip (cpack --preset windows-release; the installers come from scripts/windows)
if(NOT TARGET spanly)
  return()
endif()

set(CPACK_PACKAGE_NAME spanly)
set(CPACK_PACKAGE_VENDOR caigenix)
set(CPACK_PACKAGE_VERSION ${SPANLY_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Use an Android tablet as a second screen")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/caigenix/spanly")
set(CPACK_STRIP_FILES ${UNIX})

if(APPLE)
  # The app is signed once it is in place: any change after that would break the signature. In the
  # zip, Spanly.app is at the top.
  install(TARGETS spanly BUNDLE DESTINATION .)
  install(CODE "set(spanly_strip \"${CMAKE_STRIP}\")")
  install(SCRIPT "${CMAKE_CURRENT_LIST_DIR}/MacSign.cmake")
  set(CPACK_GENERATOR ZIP)
  set(CPACK_PACKAGE_FILE_NAME Spanly-mac)
  set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
  include(CPack)
  return()
endif()

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" arch)
if(arch STREQUAL "amd64")
  set(arch x86_64)
endif()
string(TOLOWER "${CMAKE_SYSTEM_NAME}" os)
set(CPACK_PACKAGE_FILE_NAME "spanly-${os}-${arch}")

if(WIN32)
  install(TARGETS spanly RUNTIME DESTINATION .)
  install(FILES README.md LICENSE DESTINATION .)
  include(CPack)
  return()
endif()

# Linux. The "system" component puts everything where a package manager does (also what
# `cmake --install` installs); the "archive" one is the .tar.gz's single folder, which
# install-linux.sh puts in place for one user. cmake/CPackProject.cmake picks one per package.
install(TARGETS spanly RUNTIME DESTINATION bin COMPONENT system)
install(FILES packaging/linux/spanly.desktop DESTINATION share/applications COMPONENT system)
install(FILES assets/linux-icon-256.png DESTINATION share/icons/hicolor/256x256/apps RENAME spanly.png
        COMPONENT system)
install(FILES packaging/linux/70-spanly.rules DESTINATION lib/udev/rules.d COMPONENT system)
install(FILES README.md DESTINATION share/doc/spanly COMPONENT system)
install(FILES LICENSE DESTINATION share/doc/spanly RENAME copyright COMPONENT system)

install(TARGETS spanly RUNTIME DESTINATION . COMPONENT archive EXCLUDE_FROM_ALL)
install(FILES README.md LICENSE packaging/linux/70-spanly.rules packaging/linux/spanly.desktop
        DESTINATION . COMPONENT archive EXCLUDE_FROM_ALL)
install(FILES assets/linux-icon-256.png DESTINATION . RENAME spanly.png COMPONENT archive EXCLUDE_FROM_ALL)
install(PROGRAMS scripts/install-linux.sh DESTINATION . COMPONENT archive EXCLUDE_FROM_ALL)

set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
# Folders made by the packages are rwxr-xr-x, whatever the umask of the computer that builds them.
set(dir_permissions OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS ${dir_permissions})
set(CMAKE_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS ${dir_permissions})
set(CPACK_PROJECT_CONFIG_FILE "${CMAKE_CURRENT_LIST_DIR}/CPackProject.cmake")

# The .deb, for Ubuntu and Debian (built on Ubuntu 24.04 in CI, so for 24.04 and later): apt
# installs what it needs with it, and the udev rule comes with it (packaging/linux/deb).
# Debian versions: v1.2.0-beta.1 -> 1.2.0~beta.1 (before 1.2.0); 1.2.3-4-gabc1234 -> 1.2.3+4.gabc1234.
string(REGEX REPLACE "^([0-9]+\\.[0-9]+\\.[0-9]+)-([0-9]+)-g" "\\1+\\2.g" deb_version "${SPANLY_VERSION}")
string(REPLACE "-" "~" deb_version "${deb_version}")
set(CPACK_DEBIAN_PACKAGE_VERSION "${deb_version}")
set(CPACK_DEBIAN_FILE_NAME "${CPACK_PACKAGE_FILE_NAME}.deb")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "The Spanly Authors <https://github.com/caigenix/spanly/issues>")
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
set(CPACK_DEBIAN_PACKAGE_DESCRIPTION
    "Spanly streams a screen of this computer to the Spanly app on an
Android tablet, over USB or Wi-Fi, and turns touches and pen strokes on
the tablet into mouse and keyboard input here.")
# The libraries it links come from dpkg-shlibdeps; these it loads by name at run time: the
# GStreamer elements for capture (PipeWire), encoding, sound and the tablet's own screen, the
# desktop portals, and PipeWire's tools for the speakers and the microphone. (The PulseAudio
# elements moved into plugins-good in GStreamer 1.28; Ubuntu 24.04 has them separately.)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "gstreamer1.0-plugins-base, gstreamer1.0-plugins-good, gstreamer1.0-plugins-bad, gstreamer1.0-pipewire, gstreamer1.0-plugins-good (>= 1.28) | gstreamer1.0-pulseaudio, gstreamer1.0-libav, gstreamer1.0-gtk3, pipewire-bin, xdg-desktop-portal")
# x264, the software H.264 encoder for computers without a hardware one; the older VA-API plugin.
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "gstreamer1.0-plugins-ugly, gstreamer1.0-vaapi")
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${PROJECT_SOURCE_DIR}/packaging/linux/deb/postinst;${PROJECT_SOURCE_DIR}/packaging/linux/deb/postrm")
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION ON)

include(CPack)
