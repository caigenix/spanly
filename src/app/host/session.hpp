// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_HOST_SESSION_HPP_
#define APP_HOST_SESSION_HPP_
// One tablet: the connection it is using (the one it last said HELLO on), its
// virtual display, and the capture -> encode -> send pipeline for it. Main
// thread, except for the capture and encoder callbacks.

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/host/stats.hpp"
#include "core/link/link.hpp"
#include "core/media/audio_codec.hpp"
#include "core/protocol/flow.hpp"
#include "platform/platform.hpp"

namespace spanly {

class Controller;

class TabletSession : public std::enable_shared_from_this<TabletSession> {
 public:
  TabletSession(std::string id, Controller& controller);
  TabletSession(const TabletSession&) = delete;
  TabletSession& operator=(const TabletSession&) = delete;
  ~TabletSession();

  const std::string& Id() const { return id_; }

  /// The tablet said HELLO on `l`: that is where it listens now.
  void Activate(const std::shared_ptr<Link>& l);
  /// Its current connection (Link::none() when it has none).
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
  /// Serial number of its virtual display: the OS keeps each tablet's
  /// arrangement.
  uint32_t Serial() const;

  void OnHello(const Hello& h);
  /// Mirror mode shows the main screen instead of a virtual display of its own.
  bool Mirroring() const;
  /// Tell the tablet its mode and the choices (tablets that understand MODE).
  void SendMode() const;
  /// Tell the tablet its resolution and text size and which it can choose
  /// (tablets that understand DISPLAY_OPTIONS).
  void SendDisplayOptions() const;
  /// Give its display the text size chosen for it.
  void ApplyTextSize();
  void SetViewing(bool on);
  void Acked(uint32_t frame_id);
  /// The tablet lost a frame (video over UDP).
  void RequestKeyframe();
  /// Make the display again (e.g. Retina switched on), keeping the tablet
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

  void AdaptBitrate();
  void UpdateCursorVisibility(platform::Point cursor, bool touch_active);
  void SetDisplayAwake(bool on);
  void PlaceDisplay(const std::string& position,
                    const std::vector<platform::DisplayId>& others);

  platform::DisplayId display_id() const { return display_id_; }
  std::optional<platform::DisplayId> VirtualDisplayId() const;
  std::pair<int, int> Size() const { return size_; }
  platform::Codec codec() const;
  Stats& stats() { return stats_; }
  /// Frames per second now, and the most this tablet can take.
  int CurrentFps() const;
  int MaxFps() const;
  /// Its virtual display refreshes this often, at least the frame rate.
  int DisplayRefresh() const;
  /// The frame rate changed: a faster display if it needs one, else capture
  /// again at the new rate.
  void ApplyFrameRate();

 private:
  void StartPipeline();
  /// Capture the computer's whole sound with the screen (not "Automatic").
  bool CapturesSound() const;
  void SendAudio(const Bytes& pcm);
  void FollowLink();
  void StartStream();
  void SendSize() const;
  /// A picture, or part `part` of one (FRAME_PART, unless it's all of it).
  void Send(ByteView au, bool key, const std::optional<Bytes>& config,
            Clock::time_point captured, uint8_t part = 0, bool last = true);
  void OnCapturedFrame(const platform::Frame& f);
  std::optional<std::tuple<platform::DisplayId, int, int>> FindDisplay() const;
  std::pair<int, int> StreamSize() const;
  std::shared_ptr<platform::Encoder> MakeEncoder(int w, int h,
                                                 double bitrate_mbps,
                                                 platform::DisplayId display);
  std::shared_ptr<platform::Encoder> encoder() const;
  bool WantHiDpi() const;
  double BitrateMbps() const;
  double MaxBitrateMbps() const;
  platform::Codec WantedCodec() const;

  const std::string id_;
  Controller& c_;
  std::unique_ptr<platform::Capture> capture_;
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
  std::shared_ptr<platform::Encoder> encoder_;

  std::optional<Hello> last_hello_;
  std::pair<int, int> size_{0, 0};
  std::pair<int, int> pixels_{0, 0};  // the captured display's size in pixels
  platform::DisplayId display_id_ = 0;
  bool tablet_hevc_ = false;
  std::atomic<bool> hevc_failed_{false};  // HEVC was tried here and failed
  double active_bitrate_ = 0;
  double current_bitrate_ = 0;
  uint64_t restart_generation_ = 0;
  uint64_t teardown_generation_ = 0;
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
