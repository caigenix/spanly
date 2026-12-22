# What `cmake --install` installs (into out/install/<preset> with the presets; --prefix elsewhere),
# and CPack's downloads for the releases page, made from the same install (into out/package):
#   Mac      Spanly.app, signed (cmake/MacSign.cmake); the disk image Spanly-mac.dmg
#            (cpack --preset macos-universal; release.yml notarizes it)
#   Linux    a .deb, an .rpm and a .tar.gz (cpack --preset linux-release)
#   Windows  spanly.exe and the docs. No CPack: the downloads (setup program, MSI and ZIP) come from
#            scripts/windows, after CI has signed spanly.exe (.github/actions/windows-downloads)
if(NOT TARGET spanly)
  return()
endif()

set(CPACK_PACKAGE_NAME spanly)
set(CPACK_PACKAGE_VENDOR caigenix)
set(CPACK_PACKAGE_VERSION ${SPANLY_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Use an Android device as a second screen")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/caigenix/spanly")
set(CPACK_STRIP_FILES ${UNIX})

if(APPLE)
  # The app is signed once it is in place: any change after that would break the signature. The disk
  # image opens to Spanly.app beside a link to Applications, to drag it onto; the disk has the app's
  # icon. LZMA (ULMO) makes the smallest image; every macOS Spanly runs on opens it.
  install(TARGETS spanly BUNDLE DESTINATION .)
  install(CODE "set(spanly_strip \"${CMAKE_STRIP}\")")
  install(SCRIPT "${CMAKE_CURRENT_LIST_DIR}/MacSign.cmake")
  set(CPACK_GENERATOR DragNDrop)
  set(CPACK_PACKAGE_FILE_NAME Spanly-mac)
  set(CPACK_DMG_VOLUME_NAME Spanly)
  set(CPACK_DMG_FORMAT ULMO)
  set(CPACK_PACKAGE_ICON "${PROJECT_SOURCE_DIR}/assets/AppIcon.icns")
  include(CPack)
  return()
endif()

if(WIN32)
  install(TARGETS spanly RUNTIME DESTINATION .)
  install(IMPORTED_RUNTIME_ARTIFACTS libusb::usb-1.0 RUNTIME DESTINATION .) # the libusb DLL, beside it
  install(FILES README.md LICENSE DESTINATION .)
  return()
endif()

set(CPACK_PACKAGE_FILE_NAME "spanly-linux-${CMAKE_SYSTEM_PROCESSOR}") # x86_64, aarch64: as uname -m

# Linux. The "system" component puts everything where a package manager does (also what
# `cmake --install` installs, and the .deb and .rpm); the "archive" one is the .tar.gz's single
# folder, which install-linux.sh puts in place for one user. cmake/CPackProject.cmake picks one per
# package.
install(TARGETS spanly RUNTIME DESTINATION bin COMPONENT system)
# libusb, a shared library (LGPL-2.1), private to Spanly: spanly finds it there by its RPATH.
install(IMPORTED_RUNTIME_ARTIFACTS libusb::usb-1.0 LIBRARY DESTINATION lib/spanly COMPONENT system)
install(FILES packaging/linux/spanly.desktop DESTINATION share/applications COMPONENT system)
install(FILES assets/linux-icon-256.png DESTINATION share/icons/hicolor/256x256/apps RENAME spanly.png
        COMPONENT system)
install(FILES packaging/linux/70-spanly.rules DESTINATION lib/udev/rules.d COMPONENT system)
install(FILES README.md DESTINATION share/doc/spanly COMPONENT system)
install(FILES LICENSE DESTINATION share/doc/spanly RENAME copyright COMPONENT system)

install(TARGETS spanly RUNTIME DESTINATION . COMPONENT archive EXCLUDE_FROM_ALL)
install(IMPORTED_RUNTIME_ARTIFACTS libusb::usb-1.0 LIBRARY DESTINATION . COMPONENT archive EXCLUDE_FROM_ALL)
install(FILES README.md LICENSE packaging/linux/70-spanly.rules packaging/linux/spanly.desktop
        DESTINATION . COMPONENT archive EXCLUDE_FROM_ALL)
install(FILES assets/linux-icon-256.png DESTINATION . RENAME spanly.png COMPONENT archive EXCLUDE_FROM_ALL)
install(PROGRAMS scripts/install-linux.sh DESTINATION . COMPONENT archive EXCLUDE_FROM_ALL)

set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_RPM_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_GROUPING ALL_COMPONENTS_IN_ONE)
# Folders made by the packages are rwxr-xr-x, whatever the umask of the computer that builds them.
set(dir_permissions OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS ${dir_permissions})
set(CMAKE_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS ${dir_permissions})
set(CPACK_PROJECT_CONFIG_FILE "${CMAKE_CURRENT_LIST_DIR}/CPackProject.cmake")

# Both packages are built on Ubuntu 24.04 in CI, so they need its glibc (2.39) or newer: Ubuntu
# 24.04 and later, Fedora 40 and later. Their versions, which dpkg and rpm both put in this order:
# v1.2.0-beta.1 -> 1.2.0~beta.1 (before 1.2.0); 1.2.3-4-gabc1234 -> 1.2.3+4.gabc1234 (after it).
string(REGEX REPLACE "^([0-9]+\\.[0-9]+\\.[0-9]+)-([0-9]+)-g" "\\1+\\2.g" package_version "${SPANLY_VERSION}")
string(REPLACE "-" "~" package_version "${package_version}")
set(description
    "Spanly streams a screen of this computer to the Spanly app on an
Android device, over USB or Wi-Fi, and turns touches and pen strokes on
the device into mouse and keyboard input here.")

# The .deb, for Ubuntu and Debian: apt installs what it needs with it, and the udev rule comes with
# it (packaging/linux/deb).
set(CPACK_DEBIAN_PACKAGE_VERSION "${package_version}")
set(CPACK_DEBIAN_FILE_NAME "${CPACK_PACKAGE_FILE_NAME}.deb")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Prachya Saechua (Caigenix) <https://github.com/caigenix/spanly/issues>")
set(CPACK_DEBIAN_PACKAGE_SECTION utils)
set(CPACK_DEBIAN_PACKAGE_DESCRIPTION "${description}")
# The libraries it links come from dpkg-shlibdeps; these it loads by name at run time: the
# GStreamer elements for capture (PipeWire; on X11 ximagesrc, in plugins-good), encoding, sound and
# the device's own screen, the desktop portals, and PipeWire's tools for the speakers and the
# microphone. (The PulseAudio elements moved into plugins-good in GStreamer 1.28; Ubuntu 24.04 has
# them separately.)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Also libcurl, which it loads to download updates (src/platform/linux/update.cpp).
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "gstreamer1.0-plugins-base, gstreamer1.0-plugins-good, gstreamer1.0-plugins-bad, gstreamer1.0-pipewire, gstreamer1.0-plugins-good (>= 1.28) | gstreamer1.0-pulseaudio, gstreamer1.0-libav, gstreamer1.0-gtk3, pipewire-bin, xdg-desktop-portal, libcurl4t64 | libcurl4 | libcurl3t64-gnutls | libcurl3-gnutls")
# x264, the software H.264 encoder for computers without a hardware one; the older VA-API plugin.
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "gstreamer1.0-plugins-ugly, gstreamer1.0-vaapi")
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${PROJECT_SOURCE_DIR}/packaging/linux/deb/postinst;${PROJECT_SOURCE_DIR}/packaging/linux/deb/postrm")
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION ON)

# The .rpm, for Fedora: dnf installs what it needs with it, and the udev rule comes with it
# (packaging/linux/rpm). rpmbuild finds the libraries it links; the rest are the .deb's, by Fedora's
# names. Fedora's FFmpeg has no H.264, so there OpenH264 (from Cisco's repository, which Fedora
# turns on) is the software encoder, and the decoder for the device's screen; x264 is only in RPM
# Fusion. The older VA-API plugin is left out: plugins-bad-free's va plugin does its work, and on
# Fedora 45 (GStreamer 1.28) it no longer installs.
set(CPACK_RPM_PACKAGE_VERSION "${package_version}")
set(CPACK_RPM_FILE_NAME "${CPACK_PACKAGE_FILE_NAME}.rpm")
set(CPACK_RPM_PACKAGE_LICENSE GPL-3.0-or-later)
set(CPACK_RPM_PACKAGE_GROUP Applications/System)
set(CPACK_RPM_PACKAGE_DESCRIPTION "${description}")
# libcurl (for updates) by its library, which libcurl and libcurl-minimal both provide.
set(CPACK_RPM_PACKAGE_REQUIRES
    "gstreamer1-plugins-base, gstreamer1-plugins-good, gstreamer1-plugins-good-gtk, gstreamer1-plugins-bad-free, pipewire-gstreamer, gstreamer1-plugin-openh264, pipewire-utils, xdg-desktop-portal, libcurl.so.4()(64bit)")
# Spanly's own libusb (/usr/lib/spanly) is private: the package neither offers it to others nor
# asks for another one.
set(CPACK_RPM_SPEC_MORE_DEFINE "%global __provides_exclude_from ^/usr/lib/spanly/.*$
%global __requires_exclude ^libusb-1\\.0\\.so.*$")
set(CPACK_RPM_POST_INSTALL_SCRIPT_FILE "${PROJECT_SOURCE_DIR}/packaging/linux/rpm/post")
set(CPACK_RPM_POST_UNINSTALL_SCRIPT_FILE "${PROJECT_SOURCE_DIR}/packaging/linux/rpm/postun")
# The folders it installs into belong to other packages (filesystem, hicolor-icon-theme, systemd).
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /usr/lib/udev /usr/lib/udev/rules.d /usr/share/applications /usr/share/icons /usr/share/icons/hicolor
    /usr/share/icons/hicolor/256x256 /usr/share/icons/hicolor/256x256/apps)

include(CPack)
