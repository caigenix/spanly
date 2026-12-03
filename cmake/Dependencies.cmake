# Third-party libraries, built by vcpkg (cmake/Vcpkg.cmake, vcpkg.json) as static libraries, so
# the app needs nothing installed beside it.

# mbedTLS 3.6 LTS: HKDF-SHA256 and AES-256-GCM for the encrypted Wi-Fi link.
find_package(MbedTLS CONFIG REQUIRED)
add_library(spanly::mbedcrypto ALIAS MbedTLS::mbedcrypto)

# libusb: the raw USB accessory link (cmake/vcpkg/ports/libusb: libusb-cmake, without udev).
find_package(libusb CONFIG REQUIRED)
add_library(spanly::libusb ALIAS libusb::usb-1.0)

# GoogleTest for tests/, and Google Benchmark for bench/.
find_package(GTest CONFIG REQUIRED)
if(SPANLY_BENCHMARKS)
  find_package(benchmark CONFIG REQUIRED)
endif()
