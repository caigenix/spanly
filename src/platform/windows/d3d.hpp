// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_WINDOWS_D3D_HPP_
#define PLATFORM_WINDOWS_D3D_HPP_
// The Windows GPU path: frames stay on the GPU from capture to the hardware
// encoder.

#include <d3d11.h>
#include <wrl/client.h>

#include <array>
#include <memory>

#include "core/protocol/protocol.hpp"
#include "platform/platform.hpp"

namespace spanly::platform::win {

using Microsoft::WRL::ComPtr;

/// Media Foundation's time: 100 ns units.
constexpr LONGLONG kMediaSecond = 10'000'000;

/// What Frame::image holds on Windows: an NV12 texture (GPU path) or NV12 bytes
/// (CPU path).
struct WinFrame {
  ComPtr<ID3D11Texture2D> texture;
  Bytes nv12;
};

/// BGRA -> NV12 with scaling, on the GPU (the D3D11 video processor). Capture
/// thread only.
class GpuConverter {
 public:
  /// Null if the GPU has no video processor for this conversion.
  static std::unique_ptr<GpuConverter> Create(ID3D11Device* device, int src_w,
                                              int src_h, int dst_w, int dst_h);
  /// Convert into the next texture of a small pool (the encoder may still read
  /// the previous ones).
  ComPtr<ID3D11Texture2D> Convert(ID3D11Texture2D* bgra);
  int SrcW() const { return src_w_; }
  int SrcH() const { return src_h_; }
  int DstW() const { return dst_w_; }
  int DstH() const { return dst_h_; }

 private:
  GpuConverter() = default;
  ComPtr<ID3D11Device> device_;
  ComPtr<ID3D11DeviceContext> context_;
  ComPtr<ID3D11VideoDevice> video_;
  ComPtr<ID3D11VideoContext> video_context_;
  ComPtr<ID3D11VideoProcessorEnumerator> enumerator_;
  ComPtr<ID3D11VideoProcessor> processor_;
  // Our copy of the captured picture (the duplication's is released at once)
  ComPtr<ID3D11Texture2D> input_;
  static constexpr size_t kTextures = 6;
  std::array<ComPtr<ID3D11Texture2D>, kTextures> pool_;
  size_t next_ = 0;
  int src_w_ = 0, src_h_ = 0, dst_w_ = 0, dst_h_ = 0;
};

/// Whether a hardware encoder for `codec` (Media Foundation) exists on this
/// adapter.
bool HardwareEncoderAvailable(IDXGIAdapter* adapter,
                              Codec codec = Codec::kH264);
/// Whether the pictures of `display` will come on a GPU that encodes HEVC:
/// its adapter has a hardware HEVC encoder (and H.264's, for the GPU path),
/// and the menu hasn't chosen the CPU.
bool HevcEncoderFor(DisplayId display);
/// A hardware encoder for `codec` on `device`'s GPU, or null.
std::unique_ptr<Encoder> MakeHardwareEncoder(ID3D11Device* device, int w, int h,
                                             int fps, int bitrate, Codec codec);
/// The menu's "Encoder: Processor (CPU)" (capture.cpp).
bool CpuEncodingChosen();

}  // namespace spanly::platform::win

#endif  // PLATFORM_WINDOWS_D3D_HPP_
