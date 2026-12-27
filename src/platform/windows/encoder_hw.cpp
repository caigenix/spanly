// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Hardware H.264 and HEVC on Windows (NVIDIA, Intel, AMD) through Media
// Foundation's asynchronous encoders, fed NV12 textures straight from the GPU
// converter: no copy through the CPU. Where an H.264 encoder can hand a
// picture over slice by slice, each slice goes out as soon as it's encoded.
#include <codecapi.h>
#include <d3d10_1.h>  // ID3D10Multithread; it includes d3d10.h itself
#include <dxgi.h>
#include <initguid.h>  // defines the CODECAPI_* GUIDs used below
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>  // IMFShutdown
#include <mftransform.h>
#include <strmif.h>  // ICodecAPI

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "core/log.hpp"
#include "core/protocol/nal.hpp"
#include "core/ring.hpp"
#include "platform/platform.hpp"
#include "platform/windows/d3d.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform::win
{

namespace
{

bool SetCodec(ICodecAPI* codec, const GUID& api, UINT32 value)
{
  if (!codec)
  {
    return false;
  }
  VARIANT v;
  VariantInit(&v);
  v.vt = VT_UI4;
  v.ulVal = value;
  return SUCCEEDED(codec->SetValue(&api, &v));
}

/// Slices a picture is cut into when they go out one by one: each makes the
/// picture slightly bigger, and lets its part go out sooner.
constexpr int kSlices = 4;

const GUID& Subtype(Codec codec)
{
  return codec == Codec::kHevc ? MFVideoFormat_HEVC : MFVideoFormat_H264;
}

const char* Name(Codec codec)
{
  return codec == Codec::kHevc ? "HEVC" : "H.264";
}

ComPtr<IMFActivate> FindEncoder(const LUID& adapter, Codec codec)
{
  MFStartup(MF_VERSION, MFSTARTUP_FULL);
  MFT_REGISTER_TYPE_INFO in{MFMediaType_Video, MFVideoFormat_NV12};
  MFT_REGISTER_TYPE_INFO out{MFMediaType_Video, Subtype(codec)};
  ComPtr<IMFAttributes> filter;
  MFCreateAttributes(&filter, 1);
  filter->SetBlob(MFT_ENUM_ADAPTER_LUID,
                  reinterpret_cast<const UINT8*>(&adapter), sizeof adapter);
  IMFActivate** list = nullptr;
  UINT32 count = 0;
  MFTEnum2(MFT_CATEGORY_VIDEO_ENCODER,
           MFT_ENUM_FLAG_HARDWARE | MFT_ENUM_FLAG_SORTANDFILTER, &in, &out,
           filter.Get(), &list, &count);
  ComPtr<IMFActivate> first;
  if (count > 0)
  {
    first = list[0];
  }
  for (UINT32 i = 0; i < count; ++i)
  {
    list[i]->Release();
  }
  CoTaskMemFree(list);
  return first;
}

LUID AdapterOf(ID3D11Device* device)
{
  ComPtr<IDXGIDevice> dxgi;
  ComPtr<IDXGIAdapter> adapter;
  DXGI_ADAPTER_DESC desc{};
  if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&dxgi))) &&
      SUCCEEDED(dxgi->GetAdapter(&adapter)))
  {
    adapter->GetDesc(&desc);
  }
  return desc.AdapterLuid;
}

/// The adapter that owns the monitor `device` (`\\.\DISPLAYn`): the one capture
/// uses for it.
ComPtr<IDXGIAdapter1> AdapterFor(const std::wstring& device)
{
  ComPtr<IDXGIFactory1> factory;
  if (device.empty() || FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
  {
    return nullptr;
  }
  ComPtr<IDXGIAdapter1> adapter;
  for (UINT a = 0; factory->EnumAdapters1(a, &adapter) != DXGI_ERROR_NOT_FOUND;
       ++a)
  {
    ComPtr<IDXGIOutput> output;
    for (UINT o = 0; adapter->EnumOutputs(o, &output) != DXGI_ERROR_NOT_FOUND;
         ++o)
    {
      DXGI_OUTPUT_DESC desc{};
      if (SUCCEEDED(output->GetDesc(&desc)) && device == desc.DeviceName)
      {
        return adapter;
      }
    }
  }
  return nullptr;
}

class HwEncoder : public Encoder
{
 public:
  HwEncoder(int w, int h, int fps, int bitrate, Codec codec)
      : w_(w), h_(h), fps_(fps), codec_type_(codec), bitrate_(bitrate)
  {}

  /// In order: no more pictures in; the encoder finishes the work it has
  /// queued (an asynchronous encoder runs it on its own threads, which crash
  /// if it is released with work still pending, as NVIDIA's does); then it is
  /// shut down and released before the device manager it uses.
  ~HwEncoder() override
  {
    {
      std::scoped_lock l(m_);
      stop_ = true;
    }
    wake_.notify_all();
    if (feeder_.joinable())
    {
      feeder_.join();
    }
    if (transform_ && thread_.joinable())
    {
      transform_->ProcessMessage(MFT_MESSAGE_NOTIFY_END_OF_STREAM, 0);
      if (SUCCEEDED(transform_->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0)))
      {
        std::unique_lock l(m_);
        constexpr auto kLongest = std::chrono::seconds(2);
        drained_cv_.wait_for(l, kLongest, [&] { return drained_; });
      }
      transform_->ProcessMessage(MFT_MESSAGE_NOTIFY_END_STREAMING, 0);
    }
    if (ComPtr<IMFShutdown> s; transform_ && SUCCEEDED(transform_.As(&s)))
    {
      s->Shutdown();  // ends GetEvent
    }
    if (thread_.joinable())
    {
      thread_.join();
    }
    events_.Reset();
    codec_.Reset();
    transform_.Reset();
    manager_.Reset();
  }

  bool Open(ID3D11Device* device)
  {
    auto activate = FindEncoder(AdapterOf(device), codec_type_);
    if (!activate ||
        FAILED(activate->ActivateObject(IID_PPV_ARGS(&transform_))))
    {
      return false;
    }
    ComPtr<IMFAttributes> attrs;
    transform_->GetAttributes(&attrs);
    if (attrs)
    {
      attrs->SetUINT32(MF_TRANSFORM_ASYNC_UNLOCK, TRUE);
    }
    if (ComPtr<ID3D10Multithread> mt;
        SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&mt))))
    {
      // The encoder uses the device on its own threads.
      mt->SetMultithreadProtected(TRUE);
    }
    UINT token = 0;
    if (FAILED(MFCreateDXGIDeviceManager(&token, &manager_)) ||
        FAILED(manager_->ResetDevice(device, token)) ||
        FAILED(transform_->ProcessMessage(
            MFT_MESSAGE_SET_D3D_MANAGER,
            reinterpret_cast<ULONG_PTR>(manager_.Get()))))
    {
      return false;
    }
    UINT64 size =
        Pack2UINT32AsUINT64(static_cast<UINT32>(w_), static_cast<UINT32>(h_));
    UINT64 rate = Pack2UINT32AsUINT64(static_cast<UINT32>(fps_), 1);
    ComPtr<IMFMediaType> o;
    ComPtr<IMFMediaType> i;
    MFCreateMediaType(&o);
    o->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    o->SetGUID(MF_MT_SUBTYPE, Subtype(codec_type_));
    o->SetUINT32(MF_MT_AVG_BITRATE,
                 static_cast<UINT32>(static_cast<int>(bitrate_)));
    o->SetUINT64(MF_MT_FRAME_SIZE, size);
    o->SetUINT64(MF_MT_FRAME_RATE, rate);
    o->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    // 8-bit 4:2:0, what every device's hardware decoder takes.
    o->SetUINT32(MF_MT_MPEG2_PROFILE,
                 codec_type_ == Codec::kHevc
                     ? static_cast<UINT32>(eAVEncH265VProfile_Main_420_8)
                     : static_cast<UINT32>(eAVEncH264VProfile_Main));
    MFCreateMediaType(&i);
    i->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    i->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    i->SetUINT64(MF_MT_FRAME_SIZE, size);
    i->SetUINT64(MF_MT_FRAME_RATE, rate);
    i->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    if (FAILED(transform_->SetOutputType(0, o.Get(), 0)) ||
        FAILED(transform_->SetInputType(0, i.Get(), 0)))
    {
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
    UseSlices();
    applied_bitrate_ = bitrate_;
    MFT_OUTPUT_STREAM_INFO info{};
    transform_->GetOutputStreamInfo(0, &info);
    provides_samples_ =
        (info.dwFlags & (MFT_OUTPUT_STREAM_PROVIDES_SAMPLES |
                         MFT_OUTPUT_STREAM_CAN_PROVIDE_SAMPLES)) != 0;
    out_size_ = std::max<DWORD>(info.cbSize, static_cast<DWORD>(w_ * h_));
    if (FAILED(transform_.As(&events_)))
    {
      return false;
    }
    transform_->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
    transform_->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0);
    thread_ = std::thread([this] { Run(); });
    feeder_ = std::thread([this] { FeedLoop(); });
    return true;
  }

  Codec codec() const override { return codec_type_; }
  int Width() const override { return w_; }
  int Height() const override { return h_; }
  void RequestKeyframe() override { force_key_ = true; }
  void SetBitrate(int bps) override { bitrate_ = bps; }

  /// Keeps only the newest picture: the encoder asks for input when it is ready
  /// for one.
  void Encode(const Frame& frame) override
  {
    auto* f = static_cast<WinFrame*>(frame.image.get());
    if (!f->texture || frame.width != w_ || frame.height != h_)
    {
      return;
    }
    {
      std::scoped_lock l(m_);
      pending_ = frame;
    }
    wake_.notify_one();
  }

 private:
  /// H.264 slices of whole macroblock rows, each handed over as soon as it is
  /// encoded, where the encoder can (most can't: they hand over pictures).
  void UseSlices()
  {
    if (codec_type_ != Codec::kH264 || !codec_ ||
        codec_->IsSupported(&CODECAPI_AVEncSliceGenerationMode) != S_OK)
    {
      return;
    }
    constexpr int kMacroblock = 16;  // pixels, each way
    mb_width_ = (w_ + kMacroblock - 1) / kMacroblock;
    mb_rows_ = (h_ + kMacroblock - 1) / kMacroblock;
    rows_per_slice_ = (mb_rows_ + kSlices - 1) / kSlices;
    // codecapi.h's modes
    constexpr UINT32 kByRows = 2;
    constexpr UINT32 kSliceBySlice = 1;
    slices_ = SetCodec(codec_.Get(), CODECAPI_AVEncSliceControlMode, kByRows) &&
              SetCodec(codec_.Get(), CODECAPI_AVEncSliceControlSize,
                       static_cast<UINT32>(rows_per_slice_)) &&
              SetCodec(codec_.Get(), CODECAPI_AVEncSliceGenerationMode,
                       kSliceBySlice);
    if (slices_)
    {
      Log("H.264 encoder: each slice goes out as soon as it's done");
    }
  }

  /// The encoder's events. Never waits for a picture here: the encoder often
  /// asks for the next input before it reports the last one's output, and
  /// that output must go out now, not when the screen next changes.
  void Run()
  {
    win::ComScope com;
    while (true)
    {
      ComPtr<IMFMediaEvent> event;
      if (FAILED(events_->GetEvent(0, &event)))
      {
        break;  // shut down
      }
      MediaEventType type = MEUnknown;
      event->GetType(&type);
      if (type == METransformNeedInput)
      {
        {
          std::scoped_lock l(m_);
          ++wanted_;
        }
        wake_.notify_all();
      }
      if (type == METransformHaveOutput)
      {
        Drain();
      }
      if (type == METransformDrainComplete)
      {
        {
          std::scoped_lock l(m_);
          drained_ = true;
        }
        drained_cv_.notify_all();
      }
    }
  }

  /// Gives the encoder each new picture once it has asked for one.
  void FeedLoop()
  {
    win::ComScope com;
    while (true)
    {
      Frame frame;
      {
        std::unique_lock l(m_);
        wake_.wait(
            l, [&] { return stop_ || (wanted_ > 0 && pending_.has_value()); });
        if (stop_)
        {
          return;
        }
        frame = *pending_;
        pending_.reset();
        --wanted_;
        captured_.Push(frame.captured);
      }
      Feed(frame);
    }
  }

  void Feed(const Frame& frame)
  {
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
    auto* f = static_cast<WinFrame*>(frame.image.get());
    ComPtr<IMFMediaBuffer> buffer;
    ComPtr<IMFSample> sample;
    if (FAILED(MFCreateDXGISurfaceBuffer(
            __uuidof(ID3D11Texture2D), f->texture.Get(), 0, FALSE, &buffer)) ||
        FAILED(MFCreateSample(&sample)))
    {
      return;
    }
    sample->AddBuffer(buffer.Get());
    LONGLONG duration = kMediaSecond / fps_;
    sample->SetSampleTime(frame_index_++ * duration);
    sample->SetSampleDuration(duration);
    transform_->ProcessInput(0, sample.Get(), 0);
  }

  void Drain()
  {
    MFT_OUTPUT_DATA_BUFFER db{};
    ComPtr<IMFSample> own;
    if (!provides_samples_)
    {
      ComPtr<IMFMediaBuffer> buffer;
      MFCreateSample(&own);
      MFCreateMemoryBuffer(out_size_, &buffer);
      own->AddBuffer(buffer.Get());
      db.pSample = own.Get();
    }
    DWORD status = 0;
    HRESULT hr = transform_->ProcessOutput(0, 1, &db, &status);
    if (db.pEvents)
    {
      db.pEvents->Release();
    }
    ComPtr<IMFSample> out;
    out.Attach(provides_samples_ ? db.pSample : own.Detach());
    if (FAILED(hr) || !out)
    {
      return;
    }
    UINT32 clean = 0;
    out->GetUINT32(MFSampleExtension_CleanPoint, &clean);
    ComPtr<IMFMediaBuffer> contiguous;
    if (FAILED(out->ConvertToContiguousBuffer(&contiguous)))
    {
      return;
    }
    BYTE* p = nullptr;
    DWORD len = 0;
    contiguous->Lock(&p, nullptr, &len);
    split_.Split({p, len}, codec_type_ == Codec::kHevc);
    contiguous->Unlock();
    bool key = clean != 0;
    // Encoders that keep the parameter sets out of the stream give them with
    // the output type instead.
    if (!key)
    {
      split_.config.Clear();
    }
    if (key && split_.config.empty())
    {
      AddSequenceHeader(split_.config);
    }
    if (slices_)
    {
      SendSlices(key);
      return;
    }
    Clock::time_point captured = Clock::now();
    bool closing = false;
    {
      std::scoped_lock l(m_);
      closing = stop_;  // the last ones out while closing go nowhere
      if (!captured_.empty())
      {
        captured = captured_.Front();
        captured_.Pop();
      }
    }
    if (on_frame && !closing && !split_.picture.empty())
    {
      on_frame(split_.picture, key, split_.config, captured);
    }
  }

  /// One or more slices of a picture (split_), as the encoder hands them over:
  /// the first starts at macroblock 0, the last reaches the bottom row.
  void SendSlices(bool key)
  {
    auto starts = H264SliceStarts(split_.picture);
    if (!starts)
    {
      return;
    }
    bool closing = false;
    Clock::time_point captured = Clock::now();
    {
      std::scoped_lock l(m_);
      closing = stop_;
      if (starts->first == 0 && !captured_.empty())
      {
        captured = captured_.Front();
        captured_.Pop();
      }
    }
    if (closing || !on_part)
    {
      return;
    }
    if (starts->first == 0)
    {
      // The last picture never reached its bottom row: end it as it is.
      if (part_ > 0)
      {
        on_part({}, part_key_, {}, part_captured_, part_, true);
      }
      part_ = 0;
      part_key_ = key;
      part_captured_ = captured;
    }
    else if (part_ == 0)
    {
      return;  // the rest of a picture whose start went nowhere
    }
    bool last = static_cast<int>(starts->last) / mb_width_ + rows_per_slice_ >=
                mb_rows_;
    ByteView config;  // with a keyframe's first part
    if (part_ == 0 && part_key_)
    {
      config = split_.config;
    }
    on_part(split_.picture, part_key_, config, part_captured_, part_, last);
    part_ = last ? 0 : static_cast<uint8_t>(part_ + 1);
  }

  /// The output type's parameter sets (MF_MT_MPEG_SEQUENCE_HEADER, Annex-B),
  /// if the encoder gives them there.
  void AddSequenceHeader(Buffer& config) const
  {
    ComPtr<IMFMediaType> type;
    UINT8* blob = nullptr;
    UINT32 size = 0;
    if (FAILED(transform_->GetOutputCurrentType(0, &type)) ||
        FAILED(
            type->GetAllocatedBlob(MF_MT_MPEG_SEQUENCE_HEADER, &blob, &size)))
    {
      return;
    }
    config.Append({blob, size});
    CoTaskMemFree(blob);
  }

  int w_;
  int h_;
  int fps_;
  const Codec codec_type_;
  std::atomic<int> bitrate_;
  int applied_bitrate_ = 0;
  std::atomic<bool> force_key_{true};
  ComPtr<IMFTransform> transform_;
  ComPtr<ICodecAPI> codec_;
  ComPtr<IMFDXGIDeviceManager> manager_;
  ComPtr<IMFMediaEventGenerator> events_;
  bool provides_samples_ = false;
  // Slices handed over one by one (UseSlices): the picture's size in
  // macroblocks, and the picture going out (the encoder's thread).
  bool slices_ = false;
  int mb_width_ = 0;
  int mb_rows_ = 0;
  int rows_per_slice_ = 0;
  uint8_t part_ = 0;  // the next part's number; 0: none under way
  bool part_key_ = false;
  Clock::time_point part_captured_{};
  SplitAccessUnit split_;  // used again for every picture (its thread)
  DWORD out_size_ = 0;
  LONGLONG frame_index_ = 0;
  std::thread thread_;    // the encoder's events (Run)
  std::thread feeder_;    // pictures in (FeedLoop)
  int wanted_ = 0;        // inputs the encoder asked for and hasn't had
  bool drained_ = false;  // its queued work is done (closing)
  std::condition_variable drained_cv_;
  std::mutex m_;
  std::condition_variable wake_;
  bool stop_ = false;
  std::optional<Frame> pending_;
  // When the pictures in the encoder were captured; it holds far fewer.
  static constexpr size_t kMaxInside = 16;
  Ring<Clock::time_point, kMaxInside> captured_;
};

}  // namespace

bool HardwareEncoderAvailable(IDXGIAdapter* adapter, Codec codec)
{
  DXGI_ADAPTER_DESC desc{};
  return adapter && SUCCEEDED(adapter->GetDesc(&desc)) &&
         FindEncoder(desc.AdapterLuid, codec) != nullptr;
}

bool HevcEncoderFor(DisplayId display)
{
  auto adapter = AdapterFor(DisplayDevice(display));
  return adapter && HardwareEncoderAvailable(adapter.Get(), Codec::kH264) &&
         HardwareEncoderAvailable(adapter.Get(), Codec::kHevc);
}

/// A hardware encoder on the frame's GPU, or null (the caller then uses the
/// software one for H.264).
std::unique_ptr<Encoder> MakeHardwareEncoder(ID3D11Device* device, int w, int h,
                                             int fps, int bitrate, Codec codec)
{
  auto e = std::make_unique<HwEncoder>(w, h, fps, bitrate, codec);
  if (!e->Open(device))
  {
    return nullptr;
  }
  Log("{} encoder: hardware (Media Foundation)", Name(codec));
  return e;
}

}  // namespace spanly::platform::win
