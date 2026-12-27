// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Sound on Linux: muting the speakers (wpctl on PipeWire, pactl on PulseAudio),
// playing PCM with GStreamer through the PulseAudio API (PipeWire serves it
// too), and "Spanly Microphone": a PipeWire loopback, made while it's in use,
// whose source side apps see as a microphone.
//
// Muting the speakers keeps the sound on the device: the capture reads the
// output's monitor, which PipeWire and PulseAudio fill before the output's
// volume and mute apply.
#include <gst/app/gstappsrc.h>
#include <gst/gst.h>
#include <sys/prctl.h>
#include <sys/wait.h>

#include <array>
#include <csignal>
#include <format>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/media/audio_codec.hpp"
#include "platform/linux/desktop.hpp"
#include "platform/platform.hpp"

namespace spanly::platform
{

namespace
{

constexpr const char* kMutedKey = "mutedSpeakers";
// What we play into.
constexpr const char* kMicrophoneSink = "spanly_microphone_in";
// What apps record from.
constexpr const char* kMicrophoneSource = "spanly_microphone";

/// Whether the default output is muted (nothing if neither tool answers).
std::optional<bool> SpeakersMuted()
{
  if (auto wpctl = desktop::FindProgram("wpctl"); !wpctl.empty())
  {
    // "Volume: 0.40 [MUTED]".
    std::string out = RunProcess(wpctl, {"get-volume", "@DEFAULT_AUDIO_SINK@"});
    if (out.starts_with("Volume:"))
    {
      return out.contains("[MUTED]");
    }
  }
  if (auto pactl = desktop::FindProgram("pactl"); !pactl.empty())
  {
    // "Mute: yes".
    std::string out = RunProcess(pactl, {"get-sink-mute", "@DEFAULT_SINK@"});
    if (out.starts_with("Mute:"))
    {
      return out.contains("yes");
    }
  }
  return std::nullopt;
}

void SetSpeakersMuted(bool on)
{
  if (auto wpctl = desktop::FindProgram("wpctl"); !wpctl.empty())
  {
    RunProcess(wpctl, {"set-mute", "@DEFAULT_AUDIO_SINK@", on ? "1" : "0"});
  }
  else if (auto pactl = desktop::FindProgram("pactl"); !pactl.empty())
  {
    RunProcess(pactl, {"set-sink-mute", "@DEFAULT_SINK@", on ? "1" : "0"});
  }
}

}  // namespace

void MuteSpeakers(Store& store)
{
  if (store.Boolean(kMutedKey).value_or(false))
  {
    return;
  }
  // Already muted by the user (or no way to tell): leave it.
  if (SpeakersMuted().value_or(true))
  {
    return;
  }
  store.Set(kMutedKey, true);
  SetSpeakersMuted(true);
  Log("speakers muted: sound plays on the device only");
}

void RestoreSpeakers(Store& store)
{
  if (!store.Boolean(kMutedKey).value_or(false))
  {
    return;
  }
  store.Set(kMutedKey, false);
  SetSpeakersMuted(false);
  Log("speakers restored");
}

namespace
{

/// `pw-loopback`: a sink we play into and a source ("Spanly Microphone") apps
/// record from. It lives as long as this object; low priorities keep it from
/// becoming the default device.
class Loopback
{
 public:
  static std::unique_ptr<Loopback> Start()
  {
    std::string program = desktop::FindProgram("pw-loopback");
    if (program.empty())
    {
      return nullptr;
    }
    std::string capture = std::format(
        "media.class=Audio/Sink node.name={} node.description=\"Spanly "
        "Microphone (playback from the device)\" audio.position=[MONO] "
        "priority.session=1 priority.driver=1",
        kMicrophoneSink);
    std::string playback = std::format(
        "media.class=Audio/Source node.name={} node.description=\"Spanly "
        "Microphone\" audio.position=[MONO] priority.session=1 "
        "priority.driver=1",
        kMicrophoneSource);
    auto argv = std::to_array<const gchar*>(
        {program.c_str(), "--name", "spanly-microphone", "--channels", "1",
         "--capture-props", capture.c_str(), "--playback-props",
         playback.c_str(), nullptr});
    GPid pid = 0;
    GError* error = nullptr;
    // It goes when Spanly does, even after a crash: an orphan would leave the
    // device behind.
    auto die_with_parent = [](gpointer) { prctl(PR_SET_PDEATHSIG, SIGTERM); };
    auto flags =
        GSpawnFlags(G_SPAWN_DO_NOT_REAP_CHILD | G_SPAWN_STDOUT_TO_DEV_NULL);
    // g_spawn_async takes gchar**, but doesn't write through it.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
    if (!g_spawn_async(nullptr, const_cast<gchar**>(argv.data()), nullptr,
                       flags, die_with_parent, nullptr, &pid, &error))
    {
      Log("Spanly Microphone: {}",
          error ? error->message : "pw-loopback did not start");
      if (error)
      {
        g_error_free(error);
      }
      return nullptr;
    }
    return std::unique_ptr<Loopback>(new Loopback(pid));
  }

  ~Loopback()
  {
    kill(pid_, SIGTERM);
    waitpid(pid_, nullptr, 0);
    g_spawn_close_pid(pid_);
  }

  Loopback(const Loopback&) = delete;
  Loopback& operator=(const Loopback&) = delete;

 private:
  explicit Loopback(GPid pid) : pid_(pid) {}
  GPid pid_;
};

/// appsrc -> pulsesink. Never more than ~150 ms behind: the queue drops the
/// oldest sound first.
class GstPcmPlayer : public PcmPlayer
{
 public:
  GstPcmPlayer(GstElement* pipeline, std::unique_ptr<Loopback> loopback)
      : pipeline_(pipeline),
        src_(gst_bin_get_by_name(GST_BIN(pipeline), "src")),
        loopback_(std::move(loopback))
  {
    gst_element_set_state(pipeline_, GST_STATE_PLAYING);
  }

  ~GstPcmPlayer() override
  {
    gst_element_set_state(pipeline_, GST_STATE_NULL);
    gst_object_unref(src_);
    gst_object_unref(pipeline_);
  }

  GstPcmPlayer(const GstPcmPlayer&) = delete;
  GstPcmPlayer& operator=(const GstPcmPlayer&) = delete;

  void Play(ByteView pcm) override
  {
    if (pcm.empty())
    {
      return;
    }
    gst_app_src_push_buffer(GST_APP_SRC(src_),
                            gst_buffer_new_memdup(pcm.data(), pcm.size()));
  }

 private:
  GstElement* pipeline_;
  GstElement* src_;
  std::unique_ptr<Loopback> loopback_;  // stopped after the pipeline
};

}  // namespace

std::unique_ptr<PcmPlayer> PcmPlayer::Create(int channels,
                                             const std::string& device_uid)
{
  gst_init(nullptr, nullptr);
  std::unique_ptr<Loopback> loopback;
  std::string device;
  if (device_uid == kMicrophoneUid)
  {
    loopback = Loopback::Start();
    if (!loopback)
    {
      return nullptr;
    }
    // PipeWire connects the stream once the loopback is up.
    device = kMicrophoneSink;
  }
  else if (!device_uid.empty())
  {
    device = device_uid;
  }
  if (!desktop::HasElement("pulsesink"))
  {
    Log("audio playback needs the GStreamer PulseAudio plugin "
        "(gstreamer1.0-pulseaudio)");
    return nullptr;
  }
  constexpr int kMaxBehind = 150;  // ms
  constexpr int kBytesPerMillisecond = kAudioRate / 1000 * 2;
  int max_bytes = kMaxBehind * kBytesPerMillisecond * channels;
  std::string desc = std::format(
      "appsrc name=src is-live=true format=time do-timestamp=true block=false "
      "max-bytes={} leaky-type=downstream "
      "caps=audio/x-raw,format=S16LE,layout=interleaved,rate=48000,channels={} "
      "! audioconvert ! audioresample ! "
      "pulsesink client-name=Spanly buffer-time=60000 latency-time=10000 "
      "sync=false{}",
      max_bytes, channels, device.empty() ? "" : " device=" + device);
  GError* error = nullptr;
  GstElement* pipeline = gst_parse_launch(desc.c_str(), &error);
  if (!pipeline)
  {
    Log("audio playback: {}", error ? error->message : "pipeline failed");
    if (error)
    {
      g_error_free(error);
    }
    return nullptr;
  }
  if (error)
  {
    g_error_free(error);  // a warning; the pipeline still works
  }
  return std::make_unique<GstPcmPlayer>(pipeline, std::move(loopback));
}

/// Nothing to install: the loopback needs only PipeWire's own tools.
bool MicrophoneInstalled()
{
  return !desktop::FindProgram("pw-loopback").empty();
}

void InstallMicrophone()
{
  Log("Spanly Microphone needs PipeWire's pw-loopback (package pipewire-bin or "
      "pipewire-utils)");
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
