// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// BGRA -> NV12 with scaling on the GPU, using the D3D11 video processor (see
// d3d.hpp).
#include <memory>

#include "core/log.hpp"
#include "platform/windows/d3d.hpp"

namespace spanly::platform::win
{

std::unique_ptr<GpuConverter> GpuConverter::Create(ID3D11Device* device,
                                                   int src_w, int src_h,
                                                   int dst_w, int dst_h)
{
  std::unique_ptr<GpuConverter> c(new GpuConverter());
  c->device_ = device;
  device->GetImmediateContext(&c->context_);
  if (FAILED(c->device_.As(&c->video_)) ||
      FAILED(c->context_.As(&c->video_context_)))
  {
    return nullptr;
  }
  D3D11_VIDEO_PROCESSOR_CONTENT_DESC cd{};
  cd.InputFrameFormat = D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE;
  constexpr DXGI_RATIONAL kRate{60, 1};  // a hint only
  cd.InputFrameRate = kRate;
  cd.InputWidth = static_cast<UINT>(src_w);
  cd.InputHeight = static_cast<UINT>(src_h);
  cd.OutputFrameRate = kRate;
  cd.OutputWidth = static_cast<UINT>(dst_w);
  cd.OutputHeight = static_cast<UINT>(dst_h);
  cd.Usage = D3D11_VIDEO_USAGE_OPTIMAL_SPEED;
  if (FAILED(c->video_->CreateVideoProcessorEnumerator(&cd, &c->enumerator_)) ||
      FAILED(c->video_->CreateVideoProcessor(c->enumerator_.Get(), 0,
                                             &c->processor_)))
  {
    return nullptr;
  }
  UINT support = 0;
  if (FAILED(c->enumerator_->CheckVideoProcessorFormat(DXGI_FORMAT_NV12,
                                                       &support)) ||
      !(support & D3D11_VIDEO_PROCESSOR_FORMAT_SUPPORT_OUTPUT))
  {
    return nullptr;
  }

  D3D11_TEXTURE2D_DESC d{};
  d.Width = static_cast<UINT>(src_w);
  d.Height = static_cast<UINT>(src_h);
  d.MipLevels = d.ArraySize = 1;
  d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
  d.SampleDesc = {1, 0};
  d.Usage = D3D11_USAGE_DEFAULT;
  d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
  if (FAILED(device->CreateTexture2D(&d, nullptr, &c->input_)))
  {
    return nullptr;
  }
  d.Width = static_cast<UINT>(dst_w);
  d.Height = static_cast<UINT>(dst_h);
  d.Format = DXGI_FORMAT_NV12;
  d.BindFlags = D3D11_BIND_RENDER_TARGET;
  for (auto& t : c->pool_)
  {
    if (FAILED(device->CreateTexture2D(&d, nullptr, &t)))
    {
      return nullptr;
    }
  }
  // Screen content is full-range RGB; the encoder expects BT.709 limited-range
  // YUV.
  D3D11_VIDEO_PROCESSOR_COLOR_SPACE in{};
  D3D11_VIDEO_PROCESSOR_COLOR_SPACE out{};
  in.RGB_Range = 0;      // full
  out.YCbCr_Matrix = 1;  // BT.709
  out.Nominal_Range = D3D11_VIDEO_PROCESSOR_NOMINAL_RANGE_16_235;
  c->video_context_->VideoProcessorSetStreamColorSpace(c->processor_.Get(), 0,
                                                       &in);
  c->video_context_->VideoProcessorSetOutputColorSpace(c->processor_.Get(),
                                                       &out);
  c->src_w_ = src_w;
  c->src_h_ = src_h;
  c->dst_w_ = dst_w;
  c->dst_h_ = dst_h;
  return c;
}

ComPtr<ID3D11Texture2D> GpuConverter::Convert(ID3D11Texture2D* bgra)
{
  context_->CopyResource(input_.Get(), bgra);
  ComPtr<ID3D11Texture2D> out = pool_[next_];
  next_ = (next_ + 1) % pool_.size();

  D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC iv{};
  iv.ViewDimension = D3D11_VPIV_DIMENSION_TEXTURE2D;
  ComPtr<ID3D11VideoProcessorInputView> input_view;
  D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC ov{};
  ov.ViewDimension = D3D11_VPOV_DIMENSION_TEXTURE2D;
  ComPtr<ID3D11VideoProcessorOutputView> output_view;
  if (FAILED(video_->CreateVideoProcessorInputView(
          input_.Get(), enumerator_.Get(), &iv, &input_view)) ||
      FAILED(video_->CreateVideoProcessorOutputView(
          out.Get(), enumerator_.Get(), &ov, &output_view)))
  {
    return nullptr;
  }
  D3D11_VIDEO_PROCESSOR_STREAM stream{};
  stream.Enable = TRUE;
  stream.pInputSurface = input_view.Get();
  if (FAILED(video_context_->VideoProcessorBlt(
          processor_.Get(), output_view.Get(), 0, 1, &stream)))
  {
    return nullptr;
  }
  return out;
}

}  // namespace spanly::platform::win
