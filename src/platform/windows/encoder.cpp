// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// H.264 and HEVC on Windows. GPU frames go to the GPU's hardware encoder
// (encoder_hw.cpp); CPU frames to Media Foundation's software encoder (licensed
// with Windows; H.264 only: software HEVC is too slow for a live screen):
// low-latency mode, constant bitrate, no B-frames, keyframes on request. Both
// are created on the capture thread with the first frame.
#include <codecapi.h>
#include <initguid.h>  // defines the CODECAPI_* GUIDs used below
#include <mfapi.h>
#include <mferror.h>
#include <mftransform.h>
#include <strmif.h>  // ICodecAPI
#include <wrl/client.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>

#include "core/log.hpp"
#include "core/protocol/nal.hpp"
#include "platform/platform.hpp"
#include "platform/windows/d3d.hpp"
#include "platform/windows/win_desktop.hpp"

namespace spanly::platform
{

using Microsoft::WRL::ComPtr;

namespace
{

void SetCodec(ICodecAPI* codec, const GUID& api, UINT32 value)
{
  if (!codec)
  {
    return;
  }
  VARIANT v;
  VariantInit(&v);
  v.vt = VT_UI4;
  v.ulVal = value;
  codec->SetValue(&api, &v);
}

class CpuEncoder : public Encoder
{
 public:
  CpuEncoder(int w, int h, int fps, int bitrate)
      : w_(w), h_(h), fps_(fps), bitrate_(bitrate)
  {}

  Codec codec() const override { return Codec::kH264; }
  int Width() const override { return w_; }
  int Height() const override { return h_; }
  void RequestKeyframe() override { force_key_ = true; }
  void SetBitrate(int bps) override { bitrate_ = bps; }

  void Encode(const Frame& frame) override
  {
    // A resize is settling.
    if (frame.width != w_ || frame.height != h_)
    {
      return;
    }
    if (!transform_ && !Open())
    {
      return;
    }
    if (int b = bitrate_; b != applied_bitrate_)
    {
      SetCodec(codec_.Get(), CODECAPI_AVEncCommonMeanBitRate,
               static_cast<UINT32>(b));
      applied_bitrate_ = b;
    }
    if (force_key_.exchange(false))
    {
      SetCodec(codec_.Get(), CODECAPI_AVEncVideoForceKeyFrame, 1);
    }
    const auto& nv12 =
        static_cast<const win::WinFrame*>(frame.image.get())->nv12;
    if (nv12.empty())
    {
      return;
    }
    ComPtr<IMFMediaBuffer> buffer;
    if (FAILED(MFCreateMemoryBuffer(static_cast<DWORD>(nv12.size()), &buffer)))
    {
      return;
    }
    BYTE* p = nullptr;
    buffer->Lock(&p, nullptr, nullptr);
    std::memcpy(p, nv12.data(), nv12.size());
    buffer->Unlock();
    buffer->SetCurrentLength(static_cast<DWORD>(nv12.size()));
    ComPtr<IMFSample> sample;
    MFCreateSample(&sample);
    sample->AddBuffer(buffer.Get());
    LONGLONG duration = win::kMediaSecond / fps_;
    sample->SetSampleTime(frame_index_ * duration);
    sample->SetSampleDuration(duration);
    ++frame_index_;
    if (FAILED(transform_->ProcessInput(0, sample.Get(), 0)))
    {
      return;
    }
    Drain(frame.captured);
  }

 private:
  bool Open()
  {
    MFStartup(MF_VERSION, MFSTARTUP_FULL);
    MFT_REGISTER_TYPE_INFO in{MFMediaType_Video, MFVideoFormat_NV12};
    MFT_REGISTER_TYPE_INFO out{MFMediaType_Video, MFVideoFormat_H264};
    IMFActivate** list = nullptr;
    UINT32 count = 0;
    MFTEnumEx(MFT_CATEGORY_VIDEO_ENCODER,
              MFT_ENUM_FLAG_SYNCMFT | MFT_ENUM_FLAG_LOCALMFT |
                  MFT_ENUM_FLAG_SORTANDFILTER,
              &in, &out, &list, &count);
    if (count > 0)
    {
      list[0]->ActivateObject(IID_PPV_ARGS(&transform_));
    }
    for (UINT32 i = 0; i < count; ++i)
    {
      list[i]->Release();
    }
    CoTaskMemFree(list);
    if (!transform_)
    {
      Log("no H.264 encoder (Media Foundation) available");
      return false;
    }
    UINT64 size =
        Pack2UINT32AsUINT64(static_cast<UINT32>(w_), static_cast<UINT32>(h_));
    UINT64 rate = Pack2UINT32AsUINT64(static_cast<UINT32>(fps_), 1);
    ComPtr<IMFMediaType> o;
    ComPtr<IMFMediaType> i;
    MFCreateMediaType(&o);
    o->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    o->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    o->SetUINT32(MF_MT_AVG_BITRATE,
                 static_cast<UINT32>(static_cast<int>(bitrate_)));
    o->SetUINT64(MF_MT_FRAME_SIZE, size);
    o->SetUINT64(MF_MT_FRAME_RATE, rate);
    o->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    o->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_Main);
    MFCreateMediaType(&i);
    i->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    i->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    i->SetUINT64(MF_MT_FRAME_SIZE, size);
    i->SetUINT64(MF_MT_FRAME_RATE, rate);
    i->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    if (FAILED(transform_->SetOutputType(0, o.Get(), 0)) ||
        FAILED(transform_->SetInputType(0, i.Get(), 0)))
    {
      Log("H.264 encoder: {}x{} not supported", w_, h_);
      transform_.Reset();
      return false;
    }
    transform_.As(&codec_);
    SetCodec(codec_.Get(), CODECAPI_AVLowLatencyMode, 1);
    SetCodec(codec_.Get(), CODECAPI_AVEncCommonRateControlMode,
             eAVEncCommonRateControlMode_CBR);
    SetCodec(codec_.Get(), CODECAPI_AVEncCommonMeanBitRate,
             static_cast<UINT32>(static_cast<int>(bitrate_)));
    SetCodec(codec_.Get(), CODECAPI_AVEncMPVGOPSize,
             static_cast<UINT32>(fps_ * kKeyframeSeconds));
    SetCodec(codec_.Get(), CODECAPI_AVEncMPVDefaultBPictureCount, 0);
    applied_bitrate_ = bitrate_;
    transform_->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
    transform_->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0);
    MFT_OUTPUT_STREAM_INFO info{};
    transform_->GetOutputStreamInfo(0, &info);
    out_size_ = std::max<DWORD>(info.cbSize, static_cast<DWORD>(w_ * h_));
    Log("H.264 encoder: software (Media Foundation)");
    return true;
  }

  void Drain(Clock::time_point captured)
  {
    while (true)
    {
      ComPtr<IMFSample> out;
      ComPtr<IMFMediaBuffer> buffer;
      MFCreateSample(&out);
      MFCreateMemoryBuffer(out_size_, &buffer);
      out->AddBuffer(buffer.Get());
      MFT_OUTPUT_DATA_BUFFER db{0, out.Get(), 0, nullptr};
      DWORD status = 0;
      HRESULT hr = transform_->ProcessOutput(0, 1, &db, &status);
      if (db.pEvents)
      {
        db.pEvents->Release();
      }
      if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT || FAILED(hr))
      {
        return;
      }
      UINT32 clean = 0;
      out->GetUINT32(MFSampleExtension_CleanPoint, &clean);
      ComPtr<IMFMediaBuffer> contiguous;
      out->ConvertToContiguousBuffer(&contiguous);
      BYTE* p = nullptr;
      DWORD len = 0;
      contiguous->Lock(&p, nullptr, &len);
      split_.Split({p, len});
      contiguous->Unlock();
      bool key = clean != 0;
      if (!key)
      {
        split_.config.Clear();
      }
      if (on_frame && !split_.picture.empty())
      {
        on_frame(split_.picture, key, split_.config, captured);
      }
    }
  }

  int w_;
  int h_;
  int fps_;
  std::atomic<int> bitrate_;
  int applied_bitrate_ = 0;
  std::atomic<bool> force_key_{true};
  ComPtr<IMFTransform> transform_;
  ComPtr<ICodecAPI> codec_;
  LONGLONG frame_index_ = 0;
  DWORD out_size_ = 0;
  SplitAccessUnit split_;  // used again for every picture
};

/// Chooses with the first frame: the hardware encoder for GPU frames, else the
/// software one. HEVC has only the hardware one: without it, it fails, and the
/// session asks for H.264 instead.
class WinEncoder : public Encoder
{
 public:
  WinEncoder(int w, int h, int fps, int bitrate, Codec codec)
      : w_(w), h_(h), fps_(fps), bitrate_(bitrate), codec_(codec)
  {}
  Codec codec() const override { return codec_; }
  int Width() const override { return w_; }
  int Height() const override { return h_; }
  void RequestKeyframe() override
  {
    if (inner_)
    {
      inner_->RequestKeyframe();
    }
  }
  void SetBitrate(int bps) override
  {
    bitrate_ = bps;
    if (inner_)
    {
      inner_->SetBitrate(bps);
    }
  }
  void Encode(const Frame& frame) override
  {
    if (failed_)
    {
      return;
    }
    if (!inner_)
    {
      auto* f = static_cast<win::WinFrame*>(frame.image.get());
      if (f->texture)
      {
        ComPtr<ID3D11Device> device;
        f->texture->GetDevice(&device);
        inner_ = win::MakeHardwareEncoder(device.Get(), w_, h_, fps_, bitrate_,
                                          codec_);
      }
      if (!inner_ && codec_ != Codec::kH264)
      {
        failed_ = true;
        if (on_failure)
        {
          on_failure();
        }
        return;
      }
      if (!inner_)
      {
        inner_ = std::make_unique<CpuEncoder>(w_, h_, fps_, bitrate_);
      }
      inner_->on_frame = [this](ByteView au, bool key, ByteView config,
                                Clock::time_point t) {
        if (on_frame)
        {
          on_frame(au, key, config, t);
        }
      };
      inner_->on_part = [this](ByteView data, bool key, ByteView config,
                               Clock::time_point t, uint8_t part, bool last) {
        if (on_part)
        {
          on_part(data, key, config, t, part, last);
        }
      };
    }
    inner_->Encode(frame);
  }

 private:
  int w_;
  int h_;
  int fps_;
  int bitrate_;
  const Codec codec_;
  std::unique_ptr<Encoder> inner_;  // capture thread
  bool failed_ = false;             // capture thread
};

}  // namespace

std::unique_ptr<Encoder> WinDesktop::MakeEncoder(int width, int height, int fps,
                                                 int bitrate, Codec codec,
                                                 DisplayId display)
{
  // HEVC where the display's GPU encodes it (the software encoder has H.264
  // only); else the session asks for H.264.
  if (codec == Codec::kHevc &&
      (*cpu_encoding_ || !win::HevcEncoderFor(display)))
  {
    return nullptr;
  }
  return std::make_unique<WinEncoder>(width, height, fps, bitrate, codec);
}

}  // namespace spanly::platform
