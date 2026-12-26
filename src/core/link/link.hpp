// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_LINK_HPP_
#define CORE_LINK_LINK_HPP_
// A connection to a device: raw USB accessory (UsbLink) or encrypted Wi-Fi
// (TcpLink). All carry the same messages; received ones arrive
// through the callbacks below, on the link's own thread.

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>

#include "core/protocol/protocol.hpp"

namespace spanly {

class DeviceSession;

/// What a send cost the calling thread, for --stats. Video over UDP goes out
/// there and then; everything else is only queued for the link's writer.
struct SendCost {
  uint32_t datagrams = 0;
  uint32_t refused = 0;  // datagrams the system dropped (its queue was full)
  std::chrono::nanoseconds in_system{};  // in the system's send calls
};

class Link : public std::enable_shared_from_this<Link> {
 public:
  enum class Kind { kNone, kUsb, kWifi };

  virtual ~Link() = default;
  virtual Kind kind() const { return Kind::kNone; }
  /// The device's app has said HELLO on it and it is still open.
  virtual bool Connected() const { return false; }
  /// Queue a message for the device (dropped if the link isn't open). Its
  /// payload is `head` followed by `body`, so a header can go in front of a
  /// frame without copying the frame.
  SendCost Send(Msg type, ByteView head = {}, ByteView body = {}) {
    return Transmit(type, head, body);
  }
  /// The paired device this connection proved to be (hex ID), where it must
  /// prove it (Wi-Fi); "" otherwise.
  virtual std::string DeviceId() const { return {}; }

  static std::shared_ptr<Link> None();
  static const char* KindName(Kind k);

  // Received messages. What a callback is given as a view lies in the link's
  // memory and is gone once it returns.
  std::function<void(const Hello&)> on_hello;
  std::function<void()> on_disconnect;
  std::function<void(uint32_t)> on_ack;
  std::function<void(uint8_t action, float x, float y)> on_touch;
  /// (kind, phase, last, x, y, dx, dy)
  std::function<void(uint8_t, uint8_t, bool, float, float, float, float)>
      on_scroll;
  std::function<void(int8_t direction, float x, float y)> on_zoom;
  std::function<void(const PenEvent&)> on_pen;
  std::function<void(const MouseEvent&)> on_mouse;
  /// (x, y, dx, dy): a wheel, in notches.
  std::function<void(float, float, float, float)> on_wheel;
  std::function<void(const KeyEvent&)> on_key;
  std::function<void(std::span<const Finger>)> on_touches;
  std::function<void(bool)> on_viewing;
  std::function<void(int w, int h)> on_share_size;
  std::function<void(ByteView)> on_share_config;
  std::function<void(ByteView)> on_share_frame;  // flags byte stripped
  std::function<void(uint8_t state, bool control)> on_share_status;
  std::function<void(ByteView)> on_share_audio;
  std::function<void(ByteView)> on_mic_audio;
  std::function<void()> on_keyframe_request;
  /// The device chose extend (0) or mirror (1) for itself.
  std::function<void(uint8_t mode)> on_set_mode;
  /// The device chose its resolution (0 auto, 1 sharpest, 2 lightest), text
  /// size (percent; 0 the system's choice) and frame rate (0 automatic).
  std::function<void(uint8_t resolution, int text_size, int fps)>
      on_set_display_options;

  /// VIEWING that came before the device's HELLO, for its session once there
  /// is one. Main thread.
  std::optional<bool> viewing_before_hello;

  /// The device this connection belongs to (known from its HELLO).
  std::shared_ptr<DeviceSession> Session() const;
  void SetSession(const std::shared_ptr<DeviceSession>& s);

 protected:
  /// What Send does on this kind of link.
  virtual SendCost Transmit(Msg /*type*/, ByteView /*head*/,
                            ByteView /*body*/) {
    return {};
  }
  /// Dispatch every complete message in `reader` to the callbacks.
  void Drain(Reader& reader);
  virtual void HandleMessage(const Message& m);

 private:
  mutable std::mutex session_lock_;
  std::weak_ptr<DeviceSession> session_;
};

}  // namespace spanly

#endif  // CORE_LINK_LINK_HPP_
