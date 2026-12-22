// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_AUDIO_HPP_
#define PLATFORM_WINDOWS_AUDIO_HPP_
// The computer's sound on Windows, for the capture (see capture.cpp and
// audio.cpp).

#include <functional>
#include <memory>

#include "core/protocol/protocol.hpp"

namespace spanly::platform::win {

/// Everything the default output plays (WASAPI loopback), as 48 kHz 16-bit
/// stereo PCM, about 10 ms at a time, from its own thread. Nothing arrives
/// while nothing plays.
class SoundCapture {
 public:
  /// Null if there is no output device or loopback isn't available.
  static std::unique_ptr<SoundCapture> Start(
      std::function<void(const Bytes&)> on_audio);
  virtual ~SoundCapture() = default;
};

}  // namespace spanly::platform::win

#endif  // PLATFORM_WINDOWS_AUDIO_HPP_
