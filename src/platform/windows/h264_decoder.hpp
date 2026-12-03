// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_PLATFORM_WINDOWS_H264_DECODER_HPP_
#define SRC_PLATFORM_WINDOWS_H264_DECODER_HPP_
// The Media Foundation H.264 decoder (software or hardware MFT, synchronous)
// behind the window that shows the tablet's own screen: NV12 out, converted to
// BGRA for StretchDIBits.
#include <mftransform.h>
#include <wrl/client.h>

#include <cstdint>
#include <functional>
#include <vector>

#include "core/protocol.hpp"

namespace spanly::platform::win {

class H264Decoder {
 public:
  /// Each decoded picture: BGRA pixels, width, height.
  using Picture = std::function<void(std::vector<uint32_t>&, int, int)>;

  bool Open();
  /// Decode one access unit; `picture` gets each decoded frame.
  void Decode(const Bytes& au, const Picture& picture);

 private:
  bool SelectOutput();
  /// One decoded picture out, if there is one.
  bool Drain(const Picture& picture);

  Microsoft::WRL::ComPtr<IMFTransform> mft_;
  LONGLONG time_ = 0;
  int width_ = 0, height_ = 0, plane_rows_ = 0;
  std::vector<uint32_t> bgra_;
};

}  // namespace spanly::platform::win

#endif  // SRC_PLATFORM_WINDOWS_H264_DECODER_HPP_
