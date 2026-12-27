// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Sound on Windows (WASAPI): the computer's sound for the device (loopback
// capture), muting the speakers, playing PCM, and "Spanly Microphone", for
// which Windows needs a virtual audio cable.
//
// Muting the speakers keeps the sound on the device: loopback is taken before
// the endpoint's volume and mute by default (Windows requires drivers to offer
// that tap point).
#include "platform/windows/audio.hpp"

#include <audioclient.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <shellapi.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <future>
#include <limits>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/media/audio_codec.hpp"
#include "core/media/pcm_queue.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform
{

using Microsoft::WRL::ComPtr;

namespace
{

constexpr REFERENCE_TIME kBufferTime = 1'000'000;  // 100 ms, in 100 ns units
// VB-Audio Virtual Cable's playback side.
constexpr const wchar_t* kCableName = L"CABLE Input";
constexpr const char* kCableUrl = "https://vb-audio.com/Cable/";
constexpr const char* kMutedKey = "mutedSpeakers";

// PKEY_Device_FriendlyName, spelled out so no GUID library is needed.
constexpr PROPERTYKEY kFriendlyName{
    {0xa45c254e,
     0xdf1c,
     0x4efd,
     {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}},
    14};

WAVEFORMATEX PcmFormat(int channels)
{
  WAVEFORMATEX f{};
  f.wFormatTag = WAVE_FORMAT_PCM;
  f.nChannels = static_cast<WORD>(channels);
  f.nSamplesPerSec = DWORD{kAudioRate};
  f.wBitsPerSample = std::numeric_limits<uint16_t>::digits;
  f.nBlockAlign = static_cast<WORD>(sizeof(int16_t) * f.nChannels);
  f.nAvgBytesPerSec = f.nSamplesPerSec * f.nBlockAlign;
  return f;
}

ComPtr<IMMDevice> DefaultOutput()
{
  ComPtr<IMMDeviceEnumerator> devices;
  ComPtr<IMMDevice> device;
  if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr,
                                 CLSCTX_ALL, IID_PPV_ARGS(&devices))))
  {
    (void)devices->GetDefaultAudioEndpoint(eRender, eConsole, &device);
  }
  return device;
}

/// The active output whose name contains `fragment`, e.g. the virtual cable.
ComPtr<IMMDevice> OutputNamed(const std::wstring& fragment)
{
  ComPtr<IMMDeviceEnumerator> devices;
  ComPtr<IMMDeviceCollection> all;
  if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                              IID_PPV_ARGS(&devices))) ||
      FAILED(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &all)))
  {
    return nullptr;
  }
  UINT count = 0;
  if (FAILED(all->GetCount(&count)))
  {
    return nullptr;
  }
  for (UINT i = 0; i < count; ++i)
  {
    ComPtr<IMMDevice> device;
    ComPtr<IPropertyStore> props;
    if (FAILED(all->Item(i, &device)) ||
        FAILED(device->OpenPropertyStore(STGM_READ, &props)))
    {
      continue;
    }
    PROPVARIANT name;
    PropVariantInit(&name);
    bool match =
        SUCCEEDED(props->GetValue(kFriendlyName, &name)) &&
        name.vt == VT_LPWSTR &&
        std::wstring(name.pwszVal).find(fragment) != std::wstring::npos;
    PropVariantClear(&name);
    if (match)
    {
      return device;
    }
  }
  return nullptr;
}

ComPtr<IAudioEndpointVolume> OutputVolume()
{
  ComPtr<IAudioEndpointVolume> volume;
  if (auto device = DefaultOutput())
  {
    (void)device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                           &volume);
  }
  return volume;
}

/// Our own format in shared mode: Windows converts to and from its mix format.
constexpr DWORD kConvert = AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
                           AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;

// MARK: Loopback capture

class WasapiSoundCapture : public win::SoundCapture
{
 public:
  explicit WasapiSoundCapture(std::function<void(ByteView)> on_audio)
      : on_audio_(std::move(on_audio))
  {}

  bool start()
  {
    std::promise<bool> ready;
    auto started = ready.get_future();
    thread_ = std::thread([this, &ready] { Run(ready); });
    if (started.get())
    {
      return true;
    }
    thread_.join();
    return false;
  }

  ~WasapiSoundCapture() override
  {
    running_ = false;
    if (thread_.joinable())
    {
      thread_.join();
    }
  }

  WasapiSoundCapture(const WasapiSoundCapture&) = delete;
  WasapiSoundCapture& operator=(const WasapiSoundCapture&) = delete;

 private:
  void Run(std::promise<bool>& ready)
  {
    win::ComScope com;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioCaptureClient> capture;
    WAVEFORMATEX format = PcmFormat(kAudioChannels);
    auto device = DefaultOutput();
    HRESULT hr = device ? device->Activate(__uuidof(IAudioClient), CLSCTX_ALL,
                                           nullptr, &client)
                        : E_FAIL;
    if (SUCCEEDED(hr))
    {
      hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                              AUDCLNT_STREAMFLAGS_LOOPBACK | kConvert,
                              kBufferTime, 0, &format, nullptr);
    }
    if (SUCCEEDED(hr))
    {
      hr = client->GetService(IID_PPV_ARGS(&capture));
    }
    if (SUCCEEDED(hr))
    {
      hr = client->Start();
    }
    if (FAILED(hr))
    {
      Log("sound capture (WASAPI loopback) could not start: 0x{:08x}",
          static_cast<uint32_t>(hr));
      ready.set_value(false);
      return;
    }
    ready.set_value(true);
    constexpr DWORD kBetweenLooks = 5;              // ms
    std::array<uint8_t, kAudioFrameBytes> chunk{};  // 10 ms
    size_t have = 0;
    while (running_)
    {
      Sleep(kBetweenLooks);
      UINT32 packet = 0;
      while (running_ && SUCCEEDED(capture->GetNextPacketSize(&packet)) &&
             packet > 0)
      {
        BYTE* data = nullptr;
        UINT32 frames = 0;
        DWORD flags = 0;
        if (FAILED(
                capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr)))
        {
          break;
        }
        bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0;
        size_t bytes = size_t{frames} * format.nBlockAlign;
        for (size_t at = 0; at < bytes;)
        {
          size_t n = std::min(bytes - at, chunk.size() - have);
          if (silent)
          {
            std::memset(chunk.data() + have, 0, n);
          }
          else
          {
            std::memcpy(chunk.data() + have, data + at, n);
          }
          at += n;
          have += n;
          if (have < chunk.size())
          {
            break;
          }
          have = 0;
          if (on_audio_)
          {
            on_audio_(chunk);
          }
        }
        (void)capture->ReleaseBuffer(frames);
      }
    }
    (void)client->Stop();
  }

  std::function<void(ByteView)> on_audio_;
  std::thread thread_;
  std::atomic<bool> running_{true};
};

// MARK: Playback

/// Plays what play() queues, 10 ms at a time; never more than ~150 ms behind
/// (drops instead).
class WasapiPcmPlayer : public PcmPlayer
{
 public:
  explicit WasapiPcmPlayer(int channels)
      : channels_(static_cast<size_t>(channels)), waiting_(channels_)
  {}

  bool Start(ComPtr<IMMDevice> device)
  {
    std::promise<bool> ready;
    auto started = ready.get_future();
    thread_ = std::thread(
        [this, device = std::move(device), &ready] { Run(device, ready); });
    if (started.get())
    {
      return true;
    }
    thread_.join();
    return false;
  }

  ~WasapiPcmPlayer() override
  {
    running_ = false;
    if (thread_.joinable())
    {
      thread_.join();
    }
  }

  WasapiPcmPlayer(const WasapiPcmPlayer&) = delete;
  WasapiPcmPlayer& operator=(const WasapiPcmPlayer&) = delete;

  void Play(ByteView pcm) override { waiting_.Push(pcm); }

 private:
  // The thread keeps its own reference.
  // NOLINTNEXTLINE(performance-unnecessary-value-param)
  void Run(ComPtr<IMMDevice> device, std::promise<bool>& ready)
  {
    win::ComScope com;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioRenderClient> render;
    WAVEFORMATEX format = PcmFormat(static_cast<int>(channels_));
    HRESULT hr =
        device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client);
    if (SUCCEEDED(hr))
    {
      hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, kConvert, kBufferTime,
                              0, &format, nullptr);
    }
    UINT32 buffer_frames = 0;
    if (SUCCEEDED(hr))
    {
      hr = client->GetBufferSize(&buffer_frames);
    }
    if (SUCCEEDED(hr))
    {
      hr = client->GetService(IID_PPV_ARGS(&render));
    }
    if (SUCCEEDED(hr))
    {
      hr = client->Start();
    }
    if (FAILED(hr))
    {
      Log("audio playback (WASAPI) could not start: 0x{:08x}",
          static_cast<uint32_t>(hr));
      ready.set_value(false);
      return;
    }
    ready.set_value(true);
    // Keep ~40 ms in the device: enough to ride out a late wake-up, little
    // enough to stay in sync.
    constexpr UINT32 kInDevice = 40 * (kAudioRate / 1000);
    constexpr DWORD kBetweenFills = 10;  // ms
    const UINT32 target = std::min(buffer_frames, kInDevice);
    while (running_)
    {
      Sleep(kBetweenFills);
      UINT32 padding = 0;
      if (FAILED(client->GetCurrentPadding(&padding)) || padding >= target)
      {
        continue;
      }
      auto frames = static_cast<UINT32>(
          std::min<size_t>(target - padding, waiting_.Frames()));
      if (frames == 0)
      {
        continue;
      }
      BYTE* data = nullptr;
      if (FAILED(render->GetBuffer(frames, &data)))
      {
        continue;
      }
      waiting_.Pop(reinterpret_cast<int16_t*>(data), frames * channels_);
      (void)render->ReleaseBuffer(frames, 0);
    }
    (void)client->Stop();
  }

  size_t channels_;
  std::thread thread_;
  std::atomic<bool> running_{true};
  PcmQueue waiting_;
};

}  // namespace

std::unique_ptr<win::SoundCapture> win::SoundCapture::Start(
    std::function<void(ByteView)> on_audio)
{
  auto c = std::make_unique<WasapiSoundCapture>(std::move(on_audio));
  if (!c->start())
  {
    return nullptr;
  }
  return c;
}

void MuteSpeakers(Store& store)
{
  if (store.Boolean(kMutedKey).value_or(false))
  {
    return;
  }
  win::ComScope com;
  auto volume = OutputVolume();
  BOOL muted = FALSE;
  // Already muted by the user: leave it.
  if (!volume || FAILED(volume->GetMute(&muted)) || muted)
  {
    return;
  }
  store.Set(kMutedKey, true);
  (void)volume->SetMute(TRUE, nullptr);
  Log("speakers muted: sound plays on the device only");
}

void RestoreSpeakers(Store& store)
{
  if (!store.Boolean(kMutedKey).value_or(false))
  {
    return;
  }
  store.Set(kMutedKey, false);
  win::ComScope com;
  if (auto volume = OutputVolume())
  {
    (void)volume->SetMute(FALSE, nullptr);
  }
  Log("speakers restored");
}

std::unique_ptr<PcmPlayer> PcmPlayer::Create(int channels,
                                             const std::string& device_uid)
{
  win::ComScope com;
  ComPtr<IMMDevice> device =
      device_uid == kMicrophoneUid ? OutputNamed(kCableName) : DefaultOutput();
  if (!device)
  {
    return nullptr;
  }
  auto p = std::make_unique<WasapiPcmPlayer>(channels);
  if (!p->Start(std::move(device)))
  {
    return nullptr;
  }
  return p;
}

/// The device's microphone plays into VB-Audio Virtual Cable; apps record from
/// "CABLE Output".
bool MicrophoneInstalled()
{
  win::ComScope com;
  return OutputNamed(kCableName) != nullptr;
}

void InstallMicrophone()
{
  if (Ask("Install a virtual microphone",
          "Windows needs a virtual audio cable to use your device as a "
          "microphone. Install the free VB-Audio "
          "Virtual Cable, then choose “CABLE Output” as the microphone in your "
          "apps.",
          "Open Download Page", "Cancel"))
  {
    ShellExecuteW(nullptr, L"open", win::Wide(kCableUrl).c_str(), nullptr,
                  nullptr, SW_SHOWNORMAL);
  }
}

// "Automatic" sound isn't available here yet (Supports(Feature::kAppSound)).
std::vector<App> AppsOnDisplay(DisplayId)
{
  return {};
}
std::unique_ptr<AppSound> AppSound::Create()
{
  return nullptr;
}

}  // namespace spanly::platform
