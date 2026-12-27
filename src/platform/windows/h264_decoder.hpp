// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_H264_DECODER_HPP_
#define PLATFORM_WINDOWS_H264_DECODER_HPP_
// The Media Foundation H.264 decoder (software or hardware MFT, synchronous)
// behind the window that shows the device's own screen: NV12 out, converted to
// BGRA for StretchDIBits.
#include <mftransform.h>
#include <wrl/client.h>

#include <cstdint>
#include <functional>
#include <vector>

#include "core/protocol/protocol.hpp"

namespace spanly::platform::win
{

class H264Decoder
{
 public:
  /// Each decoded picture: BGRA pixels, width, height.
  using Picture = std::function<void(std::vector<uint32_t>&, int, int)>;

  bool Open();
  /// Decode one access unit; `picture` gets each decoded frame.
  void Decode(ByteView au, const Picture& picture);

 private:
  bool SelectOutput();
  /// One decoded picture out, if there is one.
  bool Drain(const Picture& picture);

  Microsoft::WRL::ComPtr<IMFTransform> mft_;
  LONGLONG time_ = 0;
  int width_ = 0;
  int height_ = 0;
  int plane_rows_ = 0;
  std::vector<uint32_t> bgra_;
};

}  // namespace spanly::platform::win

#endif  // PLATFORM_WINDOWS_H264_DECODER_HPP_
