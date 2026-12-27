// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_VIEWER_VIEWER_SESSION_HPP_
#define APP_VIEWER_VIEWER_SESSION_HPP_
// Showing one other computer's screen (PROTOCOL.md, "A computer as the
// viewer"): its window, and the connection that feeds it. The picture goes
// straight from the connection's thread to the window's decoder; this
// computer's mouse and keyboard go back while the window has focus. When the
// connection drops, the window stays (its title says so) while Viewer tries
// to reconnect and hands it a new one (Attach). Main thread, except where
// noted.

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

#include "app/i18n.hpp"
#include "core/link/tcp_client.hpp"
#include "core/media/audio_codec.hpp"
#include "platform/platform.hpp"
#include "platform/viewer.hpp"

namespace spanly
{

/// What the host said it offers (MODE and DISPLAY_OPTIONS).
struct HostChoices
{
  Mode mode = Mode::kExtend;
  uint8_t modes = 0;  // bit 0 extend, bit 1 mirror
  Quality resolution = Quality::kAuto;
  uint16_t text_size = 0;  // percent, 0 = the host's own choice
  uint8_t frame_rate = 0;  // 0 automatic
  uint8_t can_choose = 0;  // bit 0 resolution, bit 1 text size, bit 2 rate
  bool known = false;      // DISPLAY_OPTIONS came
};

class ViewerSession : public std::enable_shared_from_this<ViewerSession>
{
 public:
  struct Events
  {
    /// The connection ended (any reason but Stop()): try to reconnect.
    std::function<void(const std::string& reason)> lost;
    /// The user closed the window: the session is over.
    std::function<void()> closed;
    /// Full screen turned on or off from the window (its chord).
    std::function<void(bool full_screen)> full_screen;
  };

  /// What a session shows the other computer with: the system's, or a test's.
  struct Backend
  {
    /// platform::ViewerWindow::Create
    std::function<std::unique_ptr<platform::ViewerWindow>(
        const std::string& title, platform::ViewerWindow::Input input)>
        window;
    /// platform::PcmPlayer::Create
    std::function<std::unique_ptr<platform::PcmPlayer>(int channels)> player;
  };

  /// `own_id` (hex) and `own_name` go in HELLO. `backend` outlives it.
  ViewerSession(std::string host_id, std::string host_name, std::string own_id,
                std::string own_name, Language text, Events events,
                const Backend& backend);
  ~ViewerSession();
  ViewerSession(const ViewerSession&) = delete;
  ViewerSession& operator=(const ViewerSession&) = delete;

  /// Open the window (false if this computer can't show video).
  bool Open(bool full_screen);
  /// Use `link` (its handshake done) from now on: say HELLO and stream.
  void Attach(const std::shared_ptr<ViewerLink>& link);
  /// End it: the connection closes and the window goes.
  void Stop();

  const std::string& HostId() const { return host_id_; }
  const std::string& HostName() const { return host_name_; }
  bool Connected() const;
  HostChoices Choices() const;
  void SetMode(Mode mode);
  void SetResolution(Quality resolution);
  void SetFullScreen(bool on);

 private:
  void Handle(const std::shared_ptr<ViewerLink>& from, const Message& m);
  void SendHello();
  void Send(Msg type, ByteView payload = {}) const;
  std::shared_ptr<ViewerLink> Link() const;
  void UpdateTitle();
  platform::ViewerWindow::Input WindowInput();

  const std::string host_id_;
  std::string host_name_;
  const std::string own_id_, own_name_;
  const Language text_;
  Events events_;
  const Backend& backend_;
  // The window; the connection's thread feeds its decoder, so it goes away
  // only under video_m_.
  std::mutex video_m_;
  std::unique_ptr<platform::ViewerWindow> window_;
  // A picture coming in parts (FRAME_PART), under video_m_: its ID, the next
  // part it needs, and the parts so far.
  uint32_t part_frame_ = 0;
  int next_part_ = -1;  // -1: none under way
  Buffer parts_;
  std::unique_ptr<platform::PcmPlayer> sound_;  // connection's thread
  AudioDecoder sound_decoder_;                  // the host's Opus, ditto
  platform::ScreenInfo hello_screen_;           // as the last HELLO said
  bool stopped_ = false;

  mutable std::mutex m_;  // guards what the connection's thread touches
  std::shared_ptr<ViewerLink> link_;
  HostChoices choices_;
};

}  // namespace spanly

#endif  // APP_VIEWER_VIEWER_SESSION_HPP_
