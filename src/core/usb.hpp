// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_CORE_USB_HPP_
#define SRC_CORE_USB_HPP_
// Raw USB to the tablet in Android Open Accessory (AOA) mode: the fast path
// (close to USB 2.0 speed, no per-packet round trips). The chosen tablet
// (matched by USB serial number, so no other Android device is ever touched) is
// asked to re-enumerate as an accessory; then messages go over its bulk
// endpoints.
//
// Linux needs read/write access to the device
// (packaging/linux/70-spanly.rules). Windows needs the WinUSB driver on the
// accessory interface.

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/link.hpp"

struct libusb_context;
struct libusb_device;
struct libusb_device_handle;

namespace spanly {

/// An Android device on USB that could be used as the tablet.
struct UsbTablet {
  std::string serial;
  std::string name;
  bool accessory_mode = false;
};

class UsbLink : public Link {
 public:
  static constexpr const char* kManufacturer = "caigenix";
  static constexpr const char* kModel = "Spanly";

  /// `serial` names the tablet to use (the chosen one); empty: none.
  /// `computerName` and `computerId` (hex) go to the tablet as the accessory's
  /// description and serial, so it knows which computer is on the cable before
  /// it connects (and can ask before leaving another one). Nothing is opened
  /// until start(): set the callbacks first, or a tablet that answers at once
  /// loses its HELLO.
  static std::shared_ptr<UsbLink> Create(std::function<std::string()> serial,
                                         std::string computer_name,
                                         std::string computer_id);
  /// Start looking for the tablet (once).
  void Start();
  UsbLink(const UsbLink&) = delete;
  UsbLink& operator=(const UsbLink&) = delete;
  ~UsbLink() override;

  Kind kind() const override { return Kind::kUsb; }
  bool Connected() const override;
  size_t Backlog() const override;

  /// The tablet the accessory link is open to (once its app has said HELLO).
  std::optional<UsbTablet> Tablet() const;
  /// Android devices currently plugged in, for the device menu.
  std::vector<UsbTablet> Tablets();
  /// Let go of the open tablet now (it was forgotten); it is opened again only
  /// once it is chosen again.
  void Disconnect();

 protected:
  void Transmit(Msg type, ByteView payload) override;
  void HandleMessage(const Message& m) override;

 private:
  UsbLink(std::function<std::string()> serial, std::string computer_name,
          std::string computer_id)
      : serial_(std::move(serial)),
        computer_name_(std::move(computer_name)),
        computer_id_(std::move(computer_id)) {}
  void ScanLoop();
  void Scan();
  void SwitchToAccessory(libusb_device* dev, const std::string& serial);
  void Open(libusb_device* dev);
  void ReadLoop(libusb_device_handle* h, uint8_t ep);
  void WriteLoop(libusb_device_handle* h, uint8_t ep, size_t packet);
  void HeartbeatLoop(libusb_device_handle* h);
  void Close(libusb_device_handle* h, const std::string& reason);
  void Queue(Msg type, ByteView payload);

  libusb_context* ctx_ = nullptr;
  std::function<std::string()> serial_;
  std::string computer_name_;
  std::string computer_id_;
  std::atomic<bool> running_{true};
  std::thread scanner_;
  // The open tablet's reader, which runs its writer and heartbeat.
  std::thread session_;
  // Scanner thread only.
  std::map<std::string, std::chrono::steady_clock::time_point> last_switch_;

  mutable std::mutex m_;
  std::condition_variable wake_;
  std::deque<Bytes> queue_;
  size_t pending_ = 0;
  libusb_device_handle* handle_ = nullptr;
  bool hello_seen_ = false;
  std::optional<UsbTablet> open_;
  /// Accessory sessions in a row that ended without a HELLO, per tablet: a
  /// tablet left in accessory mode by an older version (other identity strings)
  /// ignores us, and is reset once. A tablet that has answered in this run is
  /// never reset: its app was closed on purpose, and a reset would make Android
  /// open it again.
  std::map<std::string, int> silent_opens_;
  std::set<std::string> answered_;
  std::set<std::string> reset_;
};

}  // namespace spanly

#endif  // SRC_CORE_USB_HPP_
