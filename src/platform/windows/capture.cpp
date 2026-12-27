// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Capture on Windows: DXGI Desktop Duplication. Frames arrive only when the
// screen (or, while it is shown, the mouse pointer, which is drawn in here)
// changes, already on the GPU. With a hardware encoder on that GPU they
// stay there: the video processor converts them to NV12 at the stream size (the
// GPU path). Otherwise they're copied to the CPU and converted there for the
// software encoder. The computer's sound comes from WASAPI loopback (see
// audio.cpp).
#include <d3d10_1.h>  // ID3D10Multithread; it includes d3d10.h itself
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/media/nv12.hpp"
#include "platform/platform.hpp"
#include "platform/windows/audio.hpp"
#include "platform/windows/d3d.hpp"
#include "platform/windows/win.hpp"
#include "platform/windows/win_desktop.hpp"

namespace spanly::platform
{

using Microsoft::WRL::ComPtr;

namespace
{

constexpr size_t kPixel = 4;    // bytes: B, G, R, A
constexpr size_t kAlphaAt = 3;  // and before it the colours
constexpr int kOpaque = 255;
constexpr int kByteBits = 8;

// How long to wait for a change, and between looks for one.
constexpr UINT kLongestWait = 100;  // ms
constexpr auto kBetweenLooks = std::chrono::milliseconds(2);
constexpr auto kBeforeRetry = std::chrono::milliseconds(200);

/// The frames going round between the capture, the encoder and what is kept to
/// be sent again: their memory is used again once nobody holds them. The
/// capture's thread only.
class FramePool
{
 public:
  std::shared_ptr<win::WinFrame> Next()
  {
    for (auto& frame : frames_)
    {
      if (!frame)
      {
        frame = std::make_shared<win::WinFrame>();
      }
      if (frame.use_count() > 1)
      {
        continue;
      }
      // What its last holder did with it comes before what is done now.
      std::atomic_thread_fence(std::memory_order_acquire);
      frame->texture.Reset();
      return frame;
    }
    return std::make_shared<win::WinFrame>();
  }

 private:
  static constexpr size_t kFrames = 6;
  std::array<std::shared_ptr<win::WinFrame>, kFrames> frames_;
};

struct Duplicator
{
  ComPtr<ID3D11Device> device;
  ComPtr<ID3D11DeviceContext> context;
  ComPtr<IDXGIOutputDuplication> dup;
  ComPtr<ID3D11Texture2D> staging;
  UINT staging_w = 0;
  UINT staging_h = 0;
  bool gpu = false;  // the GPU path (see the top of the file)
  std::unique_ptr<win::GpuConverter> converter;
  Nv12Rows scaled;  // the CPU path's

  /// `on_cpu`: the pictures stay on the CPU, chosen in the menu.
  bool Open(const std::wstring& device_name, bool on_cpu)
  {
    ComPtr<IDXGIFactory1> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
    {
      return false;
    }
    ComPtr<IDXGIAdapter1> adapter;
    for (UINT a = 0;
         factory->EnumAdapters1(a, &adapter) != DXGI_ERROR_NOT_FOUND; ++a)
    {
      ComPtr<IDXGIOutput> output;
      for (UINT o = 0; adapter->EnumOutputs(o, &output) != DXGI_ERROR_NOT_FOUND;
           ++o)
      {
        DXGI_OUTPUT_DESC desc;
        output->GetDesc(&desc);
        if (device_name != desc.DeviceName)
        {
          continue;
        }
        ComPtr<IDXGIOutput1> output1;
        if (FAILED(output.As(&output1)))
        {
          return false;
        }
        if (FAILED(D3D11CreateDevice(
                adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
                D3D11_CREATE_DEVICE_BGRA_SUPPORT |
                    D3D11_CREATE_DEVICE_VIDEO_SUPPORT,
                nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context)))
        {
          return false;
        }
        if (ComPtr<ID3D10Multithread> mt; SUCCEEDED(device.As(&mt)))
        {
          mt->SetMultithreadProtected(TRUE);
        }
        gpu = !on_cpu && win::HardwareEncoderAvailable(adapter.Get());
        if (!gpu)
        {
          Log("screen capture: on the CPU ({}; colour conversion {})",
              on_cpu ? "chosen in the menu" : "no hardware encoder",
              BgraToNv12UsesSimd() ? "SSSE3" : "plain");
        }
        return SUCCEEDED(output1->DuplicateOutput(device.Get(), &dup));
      }
    }
    return false;
  }

  // The mouse pointer: Desktop Duplication leaves it out of the picture and
  // reports its shape and position instead, so it is drawn in here (on a copy
  // of the picture: `desktop` stays clean for the pointer's next position).
  ComPtr<ID3D11Texture2D> desktop;
  ComPtr<ID3D11Texture2D> composed;
  ComPtr<ID3D11Texture2D> patch;
  UINT patch_w = 0;
  UINT patch_h = 0;
  std::vector<uint8_t> shape;
  DXGI_OUTDUPL_POINTER_SHAPE_INFO shape_info{};
  POINT pointer{};
  bool pointer_visible = false;
  bool drawn = false;  // the last picture sent has the pointer in it

  /// Wait up to `ms` for a changed picture (or pointer, when it is shown):
  /// 1 = new picture in `out`, 0 = nothing changed, -1 = lost.
  int Next(UINT ms, int w, int h, bool show_pointer, win::WinFrame& out)
  {
    DXGI_OUTDUPL_FRAME_INFO info{};
    ComPtr<IDXGIResource> resource;
    // Asked without waiting, and slept on between: a waiting AcquireNextFrame
    // holds the device, and the encoder (which shares it) would stall behind
    // it for as long as the screen is still.
    HRESULT hr = DXGI_ERROR_WAIT_TIMEOUT;
    for (auto end = Clock::now() + std::chrono::milliseconds(ms);;)
    {
      hr = dup->AcquireNextFrame(0, &info, &resource);
      if (hr != DXGI_ERROR_WAIT_TIMEOUT || Clock::now() >= end)
      {
        break;
      }
      std::this_thread::sleep_for(kBetweenLooks);
    }
    bool picture = false;
    bool pointer_moved = false;
    if (hr == DXGI_ERROR_WAIT_TIMEOUT)
    {
      // Nothing new, but the pointer may have to come or go.
    }
    else if (FAILED(hr))
    {
      return -1;
    }
    else
    {
      if (info.LastMouseUpdateTime.QuadPart != 0)
      {
        pointer_visible = info.PointerPosition.Visible != 0;
        pointer = info.PointerPosition.Position;
        pointer_moved = true;
      }
      if (info.PointerShapeBufferSize > 0)
      {
        shape.resize(info.PointerShapeBufferSize);
        UINT needed = 0;
        if (FAILED(dup->GetFramePointerShape(static_cast<UINT>(shape.size()),
                                             shape.data(), &needed,
                                             &shape_info)))
        {
          shape.clear();
        }
        pointer_moved = true;
      }
      if (info.LastPresentTime.QuadPart != 0)
      {
        ComPtr<ID3D11Texture2D> tex;
        resource.As(&tex);
        picture = tex && Keep(tex.Get());
      }
      dup->ReleaseFrame();
    }
    if (!desktop)
    {
      return 0;
    }
    bool with_pointer = show_pointer && pointer_visible && !shape.empty();
    if (!picture && with_pointer == drawn && !(pointer_moved && with_pointer))
    {
      return 0;
    }
    ID3D11Texture2D* tex = desktop.Get();
    if (with_pointer)
    {
      context->CopyResource(composed.Get(), desktop.Get());
      DrawPointer(composed.Get());
      tex = composed.Get();
    }
    drawn = with_pointer;
    D3D11_TEXTURE2D_DESC d{};
    tex->GetDesc(&d);
    if (gpu)
    {
      if (!converter || converter->SrcW() != static_cast<int>(d.Width) ||
          converter->SrcH() != static_cast<int>(d.Height) ||
          converter->DstW() != w || converter->DstH() != h)
      {
        converter =
            win::GpuConverter::Create(device.Get(), static_cast<int>(d.Width),
                                      static_cast<int>(d.Height), w, h);
      }
      if (converter)
      {
        out.texture = converter->Convert(tex);
        // Hand the GPU the work now: Direct3D otherwise batches it until more
        // comes, and the encoder (on the same device) would only get this
        // picture when the screen next changes.
        context->Flush();
        return out.texture ? 1 : 0;
      }
      gpu = false;  // no video processor for this: the CPU path from now on
      Log("screen capture: converting on the CPU (the GPU's video processor "
          "isn't available)");
    }
    if (!staging || staging_w != d.Width || staging_h != d.Height)
    {
      D3D11_TEXTURE2D_DESC sd = d;
      sd.MipLevels = sd.ArraySize = 1;
      sd.SampleDesc = {1, 0};
      sd.Usage = D3D11_USAGE_STAGING;
      sd.BindFlags = 0;
      sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
      sd.MiscFlags = 0;
      staging.Reset();
      if (FAILED(device->CreateTexture2D(&sd, nullptr, &staging)))
      {
        return -1;
      }
      staging_w = d.Width;
      staging_h = d.Height;
    }
    context->CopyResource(staging.Get(), tex);
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
    {
      return -1;
    }
    BgraToNv12(static_cast<const uint8_t*>(mapped.pData),
               static_cast<int>(d.Width), static_cast<int>(d.Height),
               static_cast<int>(mapped.RowPitch), w, h, scaled, out.nv12);
    context->Unmap(staging.Get(), 0);
    return 1;
  }

  /// Copies the duplication's picture into `desktop` (it must be released at
  /// once), making `desktop` and `composed` to match it if needed.
  bool Keep(ID3D11Texture2D* tex)
  {
    D3D11_TEXTURE2D_DESC d{};
    tex->GetDesc(&d);
    D3D11_TEXTURE2D_DESC have{};
    if (desktop)
    {
      desktop->GetDesc(&have);
    }
    if (!desktop || have.Width != d.Width || have.Height != d.Height ||
        have.Format != d.Format)
    {
      D3D11_TEXTURE2D_DESC nd = d;
      nd.MipLevels = nd.ArraySize = 1;
      nd.SampleDesc = {1, 0};
      nd.Usage = D3D11_USAGE_DEFAULT;
      nd.CPUAccessFlags = 0;
      nd.MiscFlags = 0;
      desktop.Reset();
      composed.Reset();
      if (FAILED(device->CreateTexture2D(&nd, nullptr, &desktop)) ||
          FAILED(device->CreateTexture2D(&nd, nullptr, &composed)))
      {
        desktop.Reset();
        return false;
      }
    }
    context->CopyResource(desktop.Get(), tex);
    return true;
  }

  /// Draws the pointer's shape into `target` at its position: the few pixels
  /// under it go through the CPU and back.
  void DrawPointer(ID3D11Texture2D* target)
  {
    D3D11_TEXTURE2D_DESC d{};
    target->GetDesc(&d);
    bool mono = shape_info.Type == DXGI_OUTDUPL_POINTER_SHAPE_TYPE_MONOCHROME;
    int sw = static_cast<int>(shape_info.Width);
    int sh = static_cast<int>(mono ? shape_info.Height / 2 : shape_info.Height);
    int left = std::max<int>(pointer.x, 0);
    int top = std::max<int>(pointer.y, 0);
    int right = std::min<int>(pointer.x + sw, static_cast<int>(d.Width));
    int bottom = std::min<int>(pointer.y + sh, static_cast<int>(d.Height));
    if (right <= left || bottom <= top)
    {
      return;
    }
    auto pw = static_cast<UINT>(right - left);
    auto ph = static_cast<UINT>(bottom - top);
    if (!patch || patch_w < pw || patch_h < ph)
    {
      constexpr UINT kUsualPointer = 64;  // pixels, each way
      D3D11_TEXTURE2D_DESC pd = d;
      pd.Width = patch_w = std::max(pw, kUsualPointer);
      pd.Height = patch_h = std::max(ph, kUsualPointer);
      pd.MipLevels = pd.ArraySize = 1;
      pd.SampleDesc = {1, 0};
      pd.Usage = D3D11_USAGE_STAGING;
      pd.BindFlags = 0;
      pd.CPUAccessFlags = D3D11_CPU_ACCESS_READ | D3D11_CPU_ACCESS_WRITE;
      pd.MiscFlags = 0;
      patch.Reset();
      if (FAILED(device->CreateTexture2D(&pd, nullptr, &patch)))
      {
        return;
      }
    }
    D3D11_BOX box{static_cast<UINT>(left),  static_cast<UINT>(top),    0,
                  static_cast<UINT>(right), static_cast<UINT>(bottom), 1};
    context->CopySubresourceRegion(patch.Get(), 0, 0, 0, 0, target, 0, &box);
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(context->Map(patch.Get(), 0, D3D11_MAP_READ_WRITE, 0, &m)))
    {
      return;
    }
    const UINT pitch = shape_info.Pitch;
    for (int y = top; y < bottom; ++y)
    {
      auto* row = static_cast<uint8_t*>(m.pData) +
                  static_cast<size_t>(y - top) * m.RowPitch;
      int sy = y - pointer.y;
      for (int x = left; x < right; ++x)
      {
        uint8_t* p = row + static_cast<size_t>(x - left) * kPixel;
        int sx = x - pointer.x;
        if (mono)
        {
          // AND mask above the XOR mask, a bit a pixel.
          size_t byte = static_cast<size_t>(sx / kByteBits);
          int bit = kByteBits - 1 - sx % kByteBits;
          bool and_bit =
              (shape[static_cast<size_t>(sy) * pitch + byte] >> bit) & 1;
          bool xor_bit =
              (shape[static_cast<size_t>(sy + sh) * pitch + byte] >> bit) & 1;
          for (size_t c = 0; c < kAlphaAt; ++c)
          {
            uint8_t v = and_bit ? p[c] : 0;
            p[c] = xor_bit ? static_cast<uint8_t>(~v) : v;
          }
          continue;
        }
        const uint8_t* s = shape.data() + static_cast<size_t>(sy) * pitch +
                           static_cast<size_t>(sx) * kPixel;
        if (shape_info.Type == DXGI_OUTDUPL_POINTER_SHAPE_TYPE_MASKED_COLOR)
        {
          // Alpha 0: the shape's colour; 0xFF: XOR with the screen.
          for (size_t c = 0; c < kAlphaAt; ++c)
          {
            p[c] = s[kAlphaAt] ? static_cast<uint8_t>(p[c] ^ s[c]) : s[c];
          }
        }
        else  // colour, with alpha
        {
          int a = s[kAlphaAt];
          for (size_t c = 0; c < kAlphaAt; ++c)
          {
            p[c] = static_cast<uint8_t>(
                (s[c] * a + p[c] * (kOpaque - a) + kOpaque / 2) / kOpaque);
          }
        }
      }
    }
    context->Unmap(patch.Get(), 0);
    D3D11_BOX from{0, 0, 0, pw, ph, 1};
    context->CopySubresourceRegion(target, 0, static_cast<UINT>(left),
                                   static_cast<UINT>(top), 0, patch.Get(), 0,
                                   &from);
  }
};

class DxgiCapture : public Capture
{
 public:
  explicit DxgiCapture(std::shared_ptr<const std::atomic<bool>> cpu_encoding)
      : cpu_encoding_(std::move(cpu_encoding))
  {}
  ~DxgiCapture() override { Halt(); }

  void Start(DisplayId id, int width, int height, int fps, bool audio,
             std::function<void(const std::string&)> done) override
  {
    Halt();
    std::wstring device = DisplayDevice(id);
    if (device.empty())
    {
      return done("display not found");
    }
    w_ = width;
    h_ = height;
    if (audio)
    {
      sound_ = win::SoundCapture::Start([this](ByteView pcm) {
        if (on_audio)
        {
          on_audio(pcm);
        }
      });
    }
    running_ = true;
    thread_ = std::thread([this, device, fps, done = std::move(done)] {
      Loop(device, fps, done);
    });
  }

  void Resize(int width, int height) override
  {
    w_ = width;
    h_ = height;
  }
  /// The pointer goes into the picture (Duplicator::DrawPointer) while shown.
  void SetShowsCursor(bool show) override { show_pointer_ = show; }

  void Stop(std::function<void()> done) override
  {
    Halt();
    done();
  }

  void ResendLast() override
  {
    std::optional<Frame> f;
    {
      std::scoped_lock l(m_);
      f = last_;
    }
    if (f && on_frame)
    {
      f->captured = Clock::now();
      on_frame(*f);
    }
  }

 private:
  void Halt()
  {
    sound_.reset();
    running_ = false;
    if (thread_.joinable())
    {
      thread_.join();
    }
    std::scoped_lock l(m_);
    last_.reset();
  }

  void Loop(const std::wstring& device, int fps,
            const std::function<void(const std::string&)>& done)
  {
    win::ComScope com;  // the encoder runs on this thread too
    Duplicator dup;
    if (!dup.Open(device, *cpu_encoding_))
    {
      running_ = false;
      done("screen capture (DXGI) could not start");
      return;
    }
    done("");
    auto interval = Clock::duration(std::chrono::seconds(1)) / std::max(fps, 1);
    auto last = Clock::now() - interval;
    // A picture that came too soon after the last one: sent when its turn
    // comes, unless a newer one replaces it (the last of a burst, e.g. where
    // the pointer stopped, must not be lost).
    FramePool frames;
    std::shared_ptr<win::WinFrame> pending;
    int pending_w = 0;
    int pending_h = 0;
    while (running_)
    {
      int w = w_;
      int h = h_;
      auto buffer = frames.Next();
      UINT wait = kLongestWait;
      if (pending)
      {
        auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
            last + interval - Clock::now());
        wait = static_cast<UINT>(
            std::clamp<int64_t>(left.count(), 0, kLongestWait));
      }
      int r = dup.Next(wait, w, h, show_pointer_, *buffer);
      if (r == 0 && pending && Clock::now() - last >= interval)
      {
        buffer = std::move(pending);
        w = pending_w;
        h = pending_h;
        r = 1;
      }
      // Lost, e.g. the resolution changed or a full-screen app took over.
      if (r < 0)
      {
        std::this_thread::sleep_for(kBeforeRetry);
        pending.reset();
        dup = Duplicator{};
        if (!dup.Open(device, *cpu_encoding_))
        {
          Log("screen capture interrupted; retrying");
        }
        continue;
      }
      if (r == 0)
      {
        continue;
      }
      if (Clock::now() - last < interval)
      {
        pending = std::move(buffer);
        pending_w = w;
        pending_h = h;
        continue;
      }
      pending.reset();
      last = Clock::now();
      Frame f{std::static_pointer_cast<void>(buffer), w, h, last};
      {
        std::scoped_lock l(m_);
        last_ = f;
      }
      if (on_frame)
      {
        on_frame(f);
      }
    }
  }

  /// WinDesktop's: whether the menu chose the CPU.
  const std::shared_ptr<const std::atomic<bool>> cpu_encoding_;
  std::thread thread_;
  std::unique_ptr<win::SoundCapture> sound_;
  std::atomic<bool> running_{false};
  std::atomic<int> w_{0};
  std::atomic<int> h_{0};
  std::atomic<bool> show_pointer_{false};
  std::mutex m_;
  std::optional<Frame> last_;
};

}  // namespace

std::unique_ptr<Capture> WinDesktop::MakeCapture()
{
  return std::make_unique<DxgiCapture>(cpu_encoding_);
}

}  // namespace spanly::platform
