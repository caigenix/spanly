# Third-party libraries, built by vcpkg (cmake/Vcpkg.cmake, vcpkg.json) as static libraries, except
# libusb: LGPL-2.1, so it is a shared library that ships beside the app and can be replaced on its
# own (cmake/vcpkg/triplets; cmake/Packaging.cmake installs it).

# mbedTLS 3.6 LTS: HKDF-SHA256 and AES-256-GCM for the encrypted Wi-Fi link.
find_package(MbedTLS CONFIG REQUIRED)
add_library(spanly::mbedcrypto ALIAS MbedTLS::mbedcrypto)

# libusb: the raw USB accessory link (cmake/vcpkg/ports/libusb: libusb-cmake, without udev), a
# shared library.
find_package(libusb CONFIG REQUIRED)
add_library(spanly::libusb ALIAS libusb::usb-1.0)

# libopus: the computer's sound as Opus (src/core/media/audio_codec.cpp).
find_package(Opus CONFIG REQUIRED)
add_library(spanly::opus ALIAS Opus::opus)

# GoogleTest for tests/, and Google Benchmark for bench/.
find_package(GTest CONFIG REQUIRED)
if(SPANLY_BENCHMARKS)
  find_package(benchmark CONFIG REQUIRED)
endif()
