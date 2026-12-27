// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_HOST_SESSION_HPP_
#define APP_HOST_SESSION_HPP_
// One device: the connection it is using (the one it last said HELLO on), its
// virtual display, and the stream it is in (app/host/stream.hpp: the capture
// -> encode pipeline, its own or one it shares). Main thread, except for the
// stream's callbacks.

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/host/stats.hpp"
#include "app/host/stream.hpp"
#include "app/options.hpp"
#include "app/settings.hpp"
#include "core/link/link.hpp"
#include "core/media/audio_codec.hpp"
#include "core/protocol/flow.hpp"
#include "platform/platform.hpp"

namespace spanly
{

class DeviceSession;

/// What a session needs of the one that keeps them all (Controller). Main
/// thread.
class SessionHost
{
 public:
  virtual ~SessionHost() = default;
  virtual bool OnBattery() const = 0;
  /// The computer's display is awake.
  virtual bool DisplayOn() const = 0;
  /// Where the devices' displays go beside the main one, and those there now.
  virtual platform::Placement Position() const = 0;
  virtual std::vector<platform::DisplayId> VirtualDisplays() const = 0;
  /// The device sound, microphone and "Show {}’s Screen" go to: the first one
  /// connected.
  virtual std::shared_ptr<DeviceSession> Primary() const = 0;
  /// The name on USB of the device `link` goes to, if `link` is the Android
  /// accessory.
  virtual std::optional<std::string> AccessoryName(
      const std::shared_ptr<Link>& link) const = 0;
  virtual void UpdateSpeakers() = 0;
  virtual void UpdateMicrophone() = 0;
  /// `s` has stopped and its device is gone: let go of it.
  virtual void Remove(const std::shared_ptr<DeviceSession>& s) = 0;
};

class DeviceSession : public std::enable_shared_from_this<DeviceSession>,
                      public StreamMember
{
 public:
  /// Devices whose app sends no ID (older versions) share this one.
  static constexpr const char* kAnonymousDevice = "anonymous";

  /// What a session makes while it runs: the system's, or a test's.
  struct Backend
  {
    /// platform::Desktop::MakeDisplay
    std::function<std::unique_ptr<platform::VirtualDisplay>(
        int device_w, int device_h, int dpi, bool hi_dpi, uint32_t serial,
        int refresh)>
        virtual_display;
    /// platform::AppSound::Create
    std::function<std::unique_ptr<platform::AppSound>()> app_sound;
  };

  /// What every session is given; all of it outlives them.
  struct Parts
  {
    const Options& opts;
    const Settings& settings;
    Streams& streams;
    platform::Displays& displays;
    const Backend& backend;
    SessionHost& host;
  };

  DeviceSession(std::string id, const Parts& parts);
  DeviceSession(const DeviceSession&) = delete;
  DeviceSession& operator=(const DeviceSession&) = delete;
  ~DeviceSession() override;

  const std::string& Id() const { return id_; }

  /// The device said HELLO on `l`: that is where it listens now.
  void Activate(const std::shared_ptr<Link>& l);
  /// Its current connection (one that goes nowhere when it has none).
  std::shared_ptr<Link> link() const;
  bool OnUsb() const { return link()->kind() == Link::Kind::kUsb; }
  bool OnWifi() const { return link()->kind() == Link::Kind::kWifi; }
  bool Streaming() const;
  /// The user stopped sharing (from the system): no display or stream until
  /// resume().
  bool Paused() const { return paused_; }
  void Pause();
  void Resume();
  std::string Name() const;
  /// Serial number of its virtual display: the OS keeps each device's
  /// arrangement.
  uint32_t Serial() const;

  void OnHello(const Hello& h);
  /// Mirror mode shows the main screen instead of a virtual display of its own.
  bool Mirroring() const;
  /// Tell the device its mode and the choices (devices that understand MODE).
  void SendMode() const;
  /// Tell the device its resolution and text size and which it can choose
  /// (devices that understand DISPLAY_OPTIONS).
  void SendDisplayOptions() const;
  /// Give its display the text size chosen for it.
  void ApplyTextSize();
  void SetViewing(bool on);
  void Acked(uint32_t frame_id);
  /// The device lost a frame (video over UDP).
  void RequestKeyframe();
  /// Make the display again (e.g. Retina switched on), keeping the device
  /// connected.
  void RecreateDisplay();
  /// Restart capture with the current settings (e.g. sound on/off), keeping the
  /// display.
  void RestartCapture();
  /// "Automatic" sound: play these apps' sound here (those with their frontmost
  /// window on this device's display) instead of on the computer; nullopt
  /// gives all sound back to the computer.
  void FollowApps(const std::optional<std::vector<platform::App>>& apps);
  void ScheduleRestart(double delay = 1);
  void ScheduleTeardown();
  /// Stop streaming and remove the display; `done` runs on the main thread.
  void Stop(std::function<void()> done);

  static constexpr int BitsPerSecond(double mbps)
  {
    constexpr double kMega = 1e6;
    return static_cast<int>(mbps * kMega);
  }
  void AdaptBitrate();
  void UpdateCursorVisibility(platform::Point cursor, bool touch_active);
  void SetDisplayAwake(bool on);
  void PlaceDisplay(platform::Placement position,
                    const std::vector<platform::DisplayId>& others);

  platform::DisplayId display_id() const { return display_id_; }
  std::optional<platform::DisplayId> VirtualDisplayId() const;
  std::pair<int, int> Size() const { return size_; }
  platform::Codec codec() const;
  Stats& stats() { return stats_; }
  /// Frames per second now, and the most this device can take.
  int CurrentFps() const;
  int MaxFps() const;
  /// Its virtual display refreshes this often, at least the frame rate.
  int DisplayRefresh() const;
  /// The frame rate changed: a faster display if it needs one, else capture
  /// again at the new rate.
  void ApplyFrameRate();

  // StreamMember: what its stream asks of it, and tells it.
  bool Watching() override;
  bool Behind() override;
  void Skipped() override;
  /// A picture, or part `part` of one (FRAME_PART, unless it's all of it).
  void Picture(ByteView au, bool key, ByteView config,
               Clock::time_point captured, uint8_t part, bool last) override;
  void Sound(ByteView pcm) override { SendAudio(pcm); }
  void Started(const std::shared_ptr<Stream>& from,
               const std::string& error) override;
  void Stopped(const std::shared_ptr<Stream>& from, bool by_user) override;
  void EncoderFailed(const std::shared_ptr<Stream>& from) override;

 private:
  void StartPipeline();
  /// Main thread: the stream it joined runs.
  void OnStreamStarted(const std::shared_ptr<Stream>& from,
                       const std::string& error);
  /// Start the pipeline again after `delay`. `fresh`: in a capture started
  /// since (the reason may be the capture itself); otherwise any stream with
  /// the right settings will do.
  void Reschedule(double delay, bool fresh);
  /// Out of its stream; `done` (any thread) once out.
  void LeaveStream(std::function<void()> done);
  /// Capture the computer's whole sound with the screen (not "Automatic").
  bool CapturesSound() const;
  void SendAudio(ByteView pcm);
  void FollowLink();
  void StartStream();
  void SendSize() const;
  std::optional<std::tuple<platform::DisplayId, int, int>> FindDisplay() const;
  std::pair<int, int> StreamSize() const;
  /// DISPLAY: the computer's display is on, or off (the device's may sleep).
  void SendDisplay(bool on) const;
  /// How many frames may be on their way to it.
  uint32_t MaxInFlight() const;
  std::shared_ptr<Stream> stream() const;
  bool WantHiDpi() const;
  double BitrateMbps() const;
  double MaxBitrateMbps() const;
  platform::Codec WantedCodec() const;

  const std::string id_;
  const Options& opts_;
  const Settings& settings_;
  Streams& streams_;
  platform::Displays& displays_;
  /// What it is when it has no connection.
  const std::shared_ptr<Link> none_ = std::make_shared<Link>();
  const Backend& backend_;
  SessionHost& host_;
  std::unique_ptr<platform::AppSound> app_sound_;
  std::vector<std::string> app_names_;  // whose sound plays here, for the log
  std::unique_ptr<platform::VirtualDisplay> virtual_;
  FlowControl flow_;
  Stats stats_;
  // The whole sound's capture or the apps' (one at a time, but either thread).
  std::mutex audio_m_;
  AudioEncoder audio_encoder_;  // guarded by audio_m_

  mutable std::mutex m_;  // guards the fields other threads read
  std::weak_ptr<Link> active_;
  std::shared_ptr<Stream> stream_;

  std::optional<Hello> last_hello_;
  std::pair<int, int> size_{0, 0};
  std::pair<int, int> pixels_{0, 0};  // the captured display's size in pixels
  platform::DisplayId display_id_ = 0;
  bool device_hevc_ = false;
  std::atomic<bool> hevc_failed_{false};  // HEVC was tried here and failed
  double active_bitrate_ = 0;
  double current_bitrate_ = 0;
  uint64_t restart_generation_ = 0;
  uint64_t restart_mark_ = 0;  // Streams::Mark, when a fresh restart was asked
  uint64_t teardown_generation_ = 0;
  bool send_size_ = false;  // SIZE once its stream runs
  bool sound_ = false;      // its stream brings it the computer's sound
  std::atomic<bool> viewing_{true};
  std::atomic<bool> paused_{false};
  std::atomic<bool> waiting_for_key_{false};
  // The picture going out in parts (encoder thread): its ID, whether its first
  // part was skipped, and what its parts cost, for --stats.
  uint32_t part_frame_ = 0;
  bool skipping_parts_ = false;
  size_t part_bytes_ = 0;
  SendCost part_cost_;
  std::chrono::nanoseconds part_time_{};
};

}  // namespace spanly

#endif  // APP_HOST_SESSION_HPP_
