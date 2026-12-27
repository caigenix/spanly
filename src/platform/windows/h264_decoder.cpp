// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/windows/h264_decoder.hpp"

#include <mfapi.h>
#include <mferror.h>

#include <algorithm>
#include <limits>
#include <vector>

#include "platform/windows/d3d.hpp"

namespace spanly::platform::win
{

using Microsoft::WRL::ComPtr;

namespace
{

// BT.601 limited range to full-range RGB, in 1/256.
constexpr int kBits = 8;
constexpr int kHalf = 1 << (kBits - 1);
// luma and chroma of black
constexpr int kBlack = 16;
constexpr int kGray = 128;
constexpr int kLuma = 298;
constexpr int kRedV = 409;
constexpr int kGreenU = 100;
constexpr int kGreenV = 208;
constexpr int kBlueU = 516;
constexpr uint32_t kOpaque = 0xFF000000U;
constexpr unsigned kRedShift = 16;
constexpr unsigned kGreenShift = 8;

// The decoder shows pictures as it gets them; it only asks for some times.
constexpr LONGLONG kFrameTime = kMediaSecond / 60;

/// NV12 -> BGRA, for StretchDIBits.
void Nv12ToBgra(const BYTE* src, LONG pitch, int w, int h, int plane_rows,
                std::vector<uint32_t>& out)
{
  out.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
  const BYTE* uv =
      src + static_cast<size_t>(pitch) * static_cast<size_t>(plane_rows);
  for (int y = 0; y < h; ++y)
  {
    const BYTE* row = src + static_cast<size_t>(y) * static_cast<size_t>(pitch);
    const BYTE* uv_row =
        uv + static_cast<size_t>(y / 2) * static_cast<size_t>(pitch);
    for (int x = 0; x < w; ++x)
    {
      int c = (row[x] - kBlack) * kLuma;
      int d = uv_row[x & ~1] - kGray;
      int e = uv_row[(x & ~1) + 1] - kGray;
      auto clamp = [](int v) {
        constexpr int kWhite = std::numeric_limits<uint8_t>::max();
        return static_cast<uint32_t>(
            std::clamp((v + kHalf) >> kBits, 0, kWhite));
      };
      uint32_t r = clamp(c + kRedV * e);
      uint32_t g = clamp(c - kGreenU * d - kGreenV * e);
      uint32_t b = clamp(c + kBlueU * d);
      out[static_cast<size_t>(y) * static_cast<size_t>(w) +
          static_cast<size_t>(x)] =
          kOpaque | (r << kRedShift) | (g << kGreenShift) | b;
    }
  }
}

}  // namespace

bool H264Decoder::Open()
{
  MFT_REGISTER_TYPE_INFO in{MFMediaType_Video, MFVideoFormat_H264};
  IMFActivate** list = nullptr;
  UINT32 count = 0;
  if (FAILED(MFTEnumEx(MFT_CATEGORY_VIDEO_DECODER,
                       MFT_ENUM_FLAG_SYNCMFT | MFT_ENUM_FLAG_SORTANDFILTER, &in,
                       nullptr, &list, &count)))
  {
    return false;
  }
  if (count > 0)
  {
    (void)list[0]->ActivateObject(IID_PPV_ARGS(&mft_));
  }
  for (UINT32 i = 0; i < count; ++i)
  {
    list[i]->Release();
  }
  CoTaskMemFree(list);
  if (!mft_)
  {
    return false;
  }
  if (ComPtr<IMFAttributes> a; SUCCEEDED(mft_->GetAttributes(&a)))
  {
    (void)a->SetUINT32(MF_LOW_LATENCY, TRUE);
  }
  ComPtr<IMFMediaType> type;
  if (FAILED(MFCreateMediaType(&type)))
  {
    return false;
  }
  (void)type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
  (void)type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
  (void)type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
  return SUCCEEDED(mft_->SetInputType(0, type.Get(), 0)) && SelectOutput() &&
         SUCCEEDED(mft_->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0));
}

void H264Decoder::Decode(ByteView au, const Picture& picture)
{
  ComPtr<IMFMediaBuffer> buffer;
  ComPtr<IMFSample> sample;
  BYTE* data = nullptr;
  if (FAILED(MFCreateMemoryBuffer(static_cast<DWORD>(au.size()), &buffer)) ||
      FAILED(buffer->Lock(&data, nullptr, nullptr)))
  {
    return;
  }
  std::copy(au.begin(), au.end(), data);
  (void)buffer->Unlock();
  (void)buffer->SetCurrentLength(static_cast<DWORD>(au.size()));
  if (FAILED(MFCreateSample(&sample)))
  {
    return;
  }
  (void)sample->AddBuffer(buffer.Get());
  (void)sample->SetSampleTime(time_);
  (void)sample->SetSampleDuration(kFrameTime);
  time_ += kFrameTime;
  if (FAILED(mft_->ProcessInput(0, sample.Get(), 0)))
  {
    return;
  }
  while (Drain(picture))
  {
  }
}

bool H264Decoder::SelectOutput()
{
  for (DWORD i = 0;; ++i)
  {
    ComPtr<IMFMediaType> t;
    if (FAILED(mft_->GetOutputAvailableType(0, i, &t)))
    {
      return false;
    }
    GUID sub{};
    if (SUCCEEDED(t->GetGUID(MF_MT_SUBTYPE, &sub)) && sub == MFVideoFormat_NV12)
    {
      if (FAILED(mft_->SetOutputType(0, t.Get(), 0)))
      {
        return false;
      }
      UINT32 w = 0;
      UINT32 h = 0;
      (void)MFGetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, &w, &h);
      plane_rows_ = static_cast<int>(h);
      width_ = static_cast<int>(w);
      height_ = static_cast<int>(h);
      MFVideoArea area{};
      if (SUCCEEDED(t->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE,
                               reinterpret_cast<UINT8*>(&area), sizeof area,
                               nullptr)))
      {
        // The coded size can be padded (e.g. 1088 rows for 1080)
        width_ = static_cast<int>(area.Area.cx);
        height_ = static_cast<int>(area.Area.cy);
      }
      return true;
    }
  }
}

bool H264Decoder::Drain(const Picture& picture)
{
  MFT_OUTPUT_STREAM_INFO info{};
  if (FAILED(mft_->GetOutputStreamInfo(0, &info)))
  {
    return false;
  }
  bool provides = (info.dwFlags & (MFT_OUTPUT_STREAM_PROVIDES_SAMPLES |
                                   MFT_OUTPUT_STREAM_CAN_PROVIDE_SAMPLES)) != 0;
  ComPtr<IMFSample> out;
  if (!provides)
  {
    ComPtr<IMFMediaBuffer> b;
    if (FAILED(MFCreateSample(&out)) ||
        FAILED(MFCreateMemoryBuffer(info.cbSize, &b)))
    {
      return false;
    }
    (void)out->AddBuffer(b.Get());
  }
  MFT_OUTPUT_DATA_BUFFER o{};
  o.pSample = out.Get();
  DWORD status = 0;
  HRESULT hr = mft_->ProcessOutput(0, 1, &o, &status);
  if (o.pEvents)
  {
    o.pEvents->Release();
  }
  ComPtr<IMFSample> got;
  // Our own sample is released by `out`.
  got.Attach(provides ? o.pSample : nullptr);
  if (hr == MF_E_TRANSFORM_STREAM_CHANGE)
  {
    return SelectOutput();
  }
  // MF_E_TRANSFORM_NEED_MORE_INPUT: wait for the next access unit.
  if (FAILED(hr))
  {
    return false;
  }
  IMFSample* s = provides ? got.Get() : out.Get();
  ComPtr<IMFMediaBuffer> buffer;
  if (!s || FAILED(s->ConvertToContiguousBuffer(&buffer)))
  {
    return true;
  }
  ComPtr<IMF2DBuffer> two_d;
  BYTE* data = nullptr;
  LONG pitch = 0;
  if (SUCCEEDED(buffer.As(&two_d)) && SUCCEEDED(two_d->Lock2D(&data, &pitch)))
  {
    Nv12ToBgra(data, pitch, width_, height_, plane_rows_, bgra_);
    (void)two_d->Unlock2D();
  }
  else if (DWORD length = 0; SUCCEEDED(buffer->Lock(&data, nullptr, &length)))
  {
    pitch = static_cast<LONG>(
        plane_rows_ > 0 ? length * 2 / 3 / static_cast<DWORD>(plane_rows_) : 0);
    if (pitch >= width_)
    {
      Nv12ToBgra(data, pitch, width_, height_, plane_rows_, bgra_);
    }
    (void)buffer->Unlock();
  }
  if (!bgra_.empty())
  {
    picture(bgra_, width_, height_);
  }
  return true;
}

}  // namespace spanly::platform::win
