// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Sound on Windows (WASAPI): the computer's sound for the tablet (loopback
// capture), muting the speakers, playing PCM, and "Spanly Microphone", for
// which Windows needs a virtual audio cable.
//
// Muting the speakers keeps the sound on the tablet: loopback is taken before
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
#include <atomic>
#include <deque>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "platform/platform.hpp"
#include "platform/windows/win.hpp"

namespace spanly::platform {

using Microsoft::WRL::ComPtr;

namespace {

constexpr DWORD kRate = 48000;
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

WAVEFORMATEX PcmFormat(int channels) {
  WAVEFORMATEX f{};
  f.wFormatTag = WAVE_FORMAT_PCM;
  f.nChannels = static_cast<WORD>(channels);
  f.nSamplesPerSec = kRate;
  f.wBitsPerSample = 16;
  f.nBlockAlign = static_cast<WORD>(2 * channels);
  f.nAvgBytesPerSec = kRate * f.nBlockAlign;
  return f;
}

ComPtr<IMMDevice> DefaultOutput() {
  ComPtr<IMMDeviceEnumerator> devices;
  ComPtr<IMMDevice> device;
  if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr,
                                 CLSCTX_ALL, IID_PPV_ARGS(&devices)))) {
    (void)devices->GetDefaultAudioEndpoint(eRender, eConsole, &device);
  }
  return device;
}

/// The active output whose name contains `fragment`, e.g. the virtual cable.
ComPtr<IMMDevice> OutputNamed(const std::wstring& fragment) {
  ComPtr<IMMDeviceEnumerator> devices;
  ComPtr<IMMDeviceCollection> all;
  if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                              IID_PPV_ARGS(&devices))) ||
      FAILED(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &all))) {
    return nullptr;
  }
  UINT count = 0;
  if (FAILED(all->GetCount(&count))) return nullptr;
  for (UINT i = 0; i < count; ++i) {
    ComPtr<IMMDevice> device;
    ComPtr<IPropertyStore> props;
    if (FAILED(all->Item(i, &device)) ||
        FAILED(device->OpenPropertyStore(STGM_READ, &props))) {
      continue;
    }
    PROPVARIANT name;
    PropVariantInit(&name);
    bool match =
        SUCCEEDED(props->GetValue(kFriendlyName, &name)) &&
        name.vt == VT_LPWSTR &&
        std::wstring(name.pwszVal).find(fragment) != std::wstring::npos;
    PropVariantClear(&name);
    if (match) return device;
  }
  return nullptr;
}

ComPtr<IAudioEndpointVolume> OutputVolume() {
  ComPtr<IAudioEndpointVolume> volume;
  if (auto device = DefaultOutput()) {
    (void)device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                           &volume);
  }
  return volume;
}

/// Our own format in shared mode: Windows converts to and from its mix format.
constexpr DWORD kConvert = AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
                           AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;

// MARK: Loopback capture

class WasapiSoundCapture : public win::SoundCapture {
 public:
  explicit WasapiSoundCapture(std::function<void(const Bytes&)> on_audio)
      : on_audio_(std::move(on_audio)) {}

  bool start() {
    std::promise<bool> ready;
    auto started = ready.get_future();
    thread_ = std::thread([this, &ready] { Run(ready); });
    if (started.get()) return true;
    thread_.join();
    return false;
  }

  ~WasapiSoundCapture() override {
    running_ = false;
    if (thread_.joinable()) thread_.join();
  }

  WasapiSoundCapture(const WasapiSoundCapture&) = delete;
  WasapiSoundCapture& operator=(const WasapiSoundCapture&) = delete;

 private:
  void Run(std::promise<bool>& ready) {
    win::ComScope com;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioCaptureClient> capture;
    WAVEFORMATEX format = PcmFormat(2);
    auto device = DefaultOutput();
    HRESULT hr = device ? device->Activate(__uuidof(IAudioClient), CLSCTX_ALL,
                                           nullptr, &client)
                        : E_FAIL;
    if (SUCCEEDED(hr)) {
      hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                              AUDCLNT_STREAMFLAGS_LOOPBACK | kConvert,
                              kBufferTime, 0, &format, nullptr);
    }
    if (SUCCEEDED(hr)) hr = client->GetService(IID_PPV_ARGS(&capture));
    if (SUCCEEDED(hr)) hr = client->Start();
    if (FAILED(hr)) {
      Log("sound capture (WASAPI loopback) could not start: 0x{:08x}",
          static_cast<uint32_t>(hr));
      ready.set_value(false);
      return;
    }
    ready.set_value(true);
    constexpr size_t kChunk = kRate / 100 * 4;  // 10 ms of 16-bit stereo
    Bytes pending;
    while (running_) {
      Sleep(5);
      UINT32 packet = 0;
      while (running_ && SUCCEEDED(capture->GetNextPacketSize(&packet)) &&
             packet > 0) {
        BYTE* data = nullptr;
        UINT32 frames = 0;
        DWORD flags = 0;
        if (FAILED(
                capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) {
          break;
        }
        size_t bytes = static_cast<size_t>(frames) * 4;
        if (flags & AUDCLNT_BUFFERFLAGS_SILENT) {
          pending.insert(pending.end(), bytes, 0);
        } else {
          pending.insert(pending.end(), data, data + bytes);
        }
        (void)capture->ReleaseBuffer(frames);
        while (pending.size() >= kChunk) {
          Bytes chunk(pending.begin(),
                      pending.begin() + static_cast<ptrdiff_t>(kChunk));
          pending.erase(pending.begin(),
                        pending.begin() + static_cast<ptrdiff_t>(kChunk));
          if (on_audio_) on_audio_(chunk);
        }
      }
    }
    (void)client->Stop();
  }

  std::function<void(const Bytes&)> on_audio_;
  std::thread thread_;
  std::atomic<bool> running_{true};
};

// MARK: Playback

/// Plays what play() queues, 10 ms at a time; never more than ~150 ms behind
/// (drops instead).
class WasapiPcmPlayer : public PcmPlayer {
 public:
  explicit WasapiPcmPlayer(int channels)
      : channels_(static_cast<size_t>(channels)) {}

  bool Start(ComPtr<IMMDevice> device) {
    std::promise<bool> ready;
    auto started = ready.get_future();
    thread_ = std::thread(
        [this, device = std::move(device), &ready] { Run(device, ready); });
    if (started.get()) return true;
    thread_.join();
    return false;
  }

  ~WasapiPcmPlayer() override {
    running_ = false;
    if (thread_.joinable()) thread_.join();
  }

  WasapiPcmPlayer(const WasapiPcmPlayer&) = delete;
  WasapiPcmPlayer& operator=(const WasapiPcmPlayer&) = delete;

  void Play(const Bytes& pcm) override {
    size_t n = pcm.size() / 2;
    std::scoped_lock l(m_);
    // Behind: drop rather than drift.
    if (samples_.size() / channels_ > kRate * 150 / 1000) return;
    const auto* s = reinterpret_cast<const int16_t*>(pcm.data());
    samples_.insert(samples_.end(), s, s + n);
  }

 private:
  // The thread keeps its own reference.
  // NOLINTNEXTLINE(performance-unnecessary-value-param)
  void Run(ComPtr<IMMDevice> device, std::promise<bool>& ready) {
    win::ComScope com;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioRenderClient> render;
    WAVEFORMATEX format = PcmFormat(static_cast<int>(channels_));
    HRESULT hr =
        device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client);
    if (SUCCEEDED(hr)) {
      hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, kConvert, kBufferTime,
                              0, &format, nullptr);
    }
    UINT32 buffer_frames = 0;
    if (SUCCEEDED(hr)) hr = client->GetBufferSize(&buffer_frames);
    if (SUCCEEDED(hr)) hr = client->GetService(IID_PPV_ARGS(&render));
    if (SUCCEEDED(hr)) hr = client->Start();
    if (FAILED(hr)) {
      Log("audio playback (WASAPI) could not start: 0x{:08x}",
          static_cast<uint32_t>(hr));
      ready.set_value(false);
      return;
    }
    ready.set_value(true);
    // Keep ~40 ms in the device: enough to ride out a late wake-up, little
    // enough to stay in sync.
    const UINT32 target = std::min<UINT32>(buffer_frames, kRate * 40 / 1000);
    while (running_) {
      Sleep(10);
      UINT32 padding = 0;
      if (FAILED(client->GetCurrentPadding(&padding)) || padding >= target)
        continue;
      std::scoped_lock l(m_);
      auto frames = static_cast<UINT32>(
          std::min<size_t>(target - padding, samples_.size() / channels_));
      if (frames == 0) continue;
      BYTE* data = nullptr;
      if (FAILED(render->GetBuffer(frames, &data))) continue;
      auto* out = reinterpret_cast<int16_t*>(data);
      size_t n = static_cast<size_t>(frames) * channels_;
      std::copy_n(samples_.begin(), n, out);
      samples_.erase(samples_.begin(),
                     samples_.begin() + static_cast<ptrdiff_t>(n));
      (void)render->ReleaseBuffer(frames, 0);
    }
    (void)client->Stop();
  }

  size_t channels_;
  std::thread thread_;
  std::atomic<bool> running_{true};
  std::mutex m_;
  std::deque<int16_t> samples_;
};

}  // namespace

std::unique_ptr<win::SoundCapture> win::SoundCapture::Start(
    std::function<void(const Bytes&)> on_audio) {
  auto c = std::make_unique<WasapiSoundCapture>(std::move(on_audio));
  if (!c->start()) return nullptr;
  return c;
}

void MuteSpeakers() {
  auto& store = Store::Shared();
  if (store.Boolean(kMutedKey).value_or(false)) return;
  win::ComScope com;
  auto volume = OutputVolume();
  BOOL muted = FALSE;
  // Already muted by the user: leave it.
  if (!volume || FAILED(volume->GetMute(&muted)) || muted) return;
  store.Set(kMutedKey, true);
  (void)volume->SetMute(TRUE, nullptr);
  Log("speakers muted: sound plays on the device only");
}

void RestoreSpeakers() {
  auto& store = Store::Shared();
  if (!store.Boolean(kMutedKey).value_or(false)) return;
  store.Set(kMutedKey, false);
  win::ComScope com;
  if (auto volume = OutputVolume()) (void)volume->SetMute(FALSE, nullptr);
  Log("speakers restored");
}

std::unique_ptr<PcmPlayer> PcmPlayer::Create(int channels,
                                             const std::string& device_uid) {
  win::ComScope com;
  ComPtr<IMMDevice> device =
      device_uid == kMicrophoneUid ? OutputNamed(kCableName) : DefaultOutput();
  if (!device) return nullptr;
  auto p = std::make_unique<WasapiPcmPlayer>(channels);
  if (!p->Start(std::move(device))) return nullptr;
  return p;
}

/// The tablet's microphone plays into VB-Audio Virtual Cable; apps record from
/// "CABLE Output".
bool MicrophoneInstalled() {
  win::ComScope com;
  return OutputNamed(kCableName) != nullptr;
}

void InstallMicrophone() {
  if (Ask("Install a virtual microphone",
          "Windows needs a virtual audio cable to use your device as a "
          "microphone. Install the free VB-Audio "
          "Virtual Cable, then choose “CABLE Output” as the microphone in your "
          "apps.",
          "Open Download Page", "Cancel")) {
    ShellExecuteW(nullptr, L"open", win::Wide(kCableUrl).c_str(), nullptr,
                  nullptr, SW_SHOWNORMAL);
  }
}

// "Automatic" sound isn't available here yet (Supports(Feature::kAppSound)).
std::vector<App> AppsOnDisplay(DisplayId) { return {}; }
std::unique_ptr<AppSound> AppSound::Create() { return nullptr; }

}  // namespace spanly::platform
