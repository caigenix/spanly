// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_USB_HPP_
#define CORE_LINK_USB_HPP_
// Raw USB to the device in Android Open Accessory (AOA) mode: the fast path
// (close to USB 2.0 speed, no per-packet round trips). The chosen device
// (matched by USB serial number, so no other Android device is ever touched) is
// asked to re-enumerate as an accessory; then messages go over its bulk
// endpoints.
//
// Linux needs read/write access to the device
// (packaging/linux/70-spanly.rules). Windows needs the WinUSB driver on the
// accessory interface.

#include <atomic>
#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/link/link.hpp"
#include "core/link/send_queue.hpp"

struct libusb_context;
struct libusb_device;
struct libusb_device_handle;

namespace spanly
{

/// An Android device on USB that could be used as the device.
struct UsbDevice
{
  std::string serial;
  std::string name;
  bool accessory_mode = false;
};

/// What has been said already: of each thing, by number, the first time only.
/// Any thread.
class SaidOnce
{
 public:
  bool First(uint32_t what)
  {
    std::scoped_lock l(m_);
    return said_.insert(what).second;
  }

 private:
  std::mutex m_;
  std::set<uint32_t> said_;
};

class UsbLink : public Link
{
 public:
  static constexpr const char* kManufacturer = "caigenix";
  static constexpr const char* kModel = "Spanly";

  /// `serial` names the device to use (the chosen one); empty: none.
  /// `computerName` and `computerId` (hex) go to the device as the accessory's
  /// description and serial, so it knows which computer is on the cable before
  /// it connects (and can ask before leaving another one). Nothing is opened
  /// until start(): set the callbacks first, or a device that answers at once
  /// loses its HELLO.
  static std::shared_ptr<UsbLink> Create(std::function<std::string()> serial,
                                         std::string computer_name,
                                         std::string computer_id);
  /// Start looking for the device (once).
  void Start();
  UsbLink(const UsbLink&) = delete;
  UsbLink& operator=(const UsbLink&) = delete;
  ~UsbLink() override;

  Kind kind() const override { return Kind::kUsb; }
  bool Connected() const override;

  /// The device the accessory link is open to (once its app has said HELLO).
  std::optional<UsbDevice> Device() const;
  /// Android devices currently plugged in, for the device menu.
  std::vector<UsbDevice> Devices();
  /// Let go of the open device now (it was forgotten); it is opened again only
  /// once it is chosen again.
  void Disconnect();

 protected:
  SendCost Transmit(Msg type, ByteView head, ByteView body) override;
  void HandleMessage(const Message& m) override;

 private:
  UsbLink(std::function<std::string()> serial, std::string computer_name,
          std::string computer_id)
      : serial_(std::move(serial)),
        computer_name_(std::move(computer_name)),
        computer_id_(std::move(computer_id))
  {}
  void ScanLoop();
  void Scan();
  void SwitchToAccessory(libusb_device* dev, const std::string& serial);
  void Open(libusb_device* dev);
  void ReadLoop(libusb_device_handle* h, uint8_t ep);
  void WriteLoop(libusb_device_handle* h, uint8_t ep, size_t packet);
  void HeartbeatLoop(libusb_device_handle* h);
  void Close(libusb_device_handle* h, const std::string& reason);

  libusb_context* ctx_ = nullptr;
  std::function<std::string()> serial_;
  std::string computer_name_;
  std::string computer_id_;
  std::atomic<bool> running_{true};
  std::thread scanner_;
  // The open device's reader, which runs its writer and heartbeat.
  std::thread session_;
  // Scanner thread only.
  std::map<std::string, std::chrono::steady_clock::time_point> last_switch_;

  // The open session's; reopened for each.
  SendQueue queue_;
  mutable std::mutex m_;
  libusb_device_handle* handle_ = nullptr;
  bool hello_seen_ = false;
  std::optional<UsbDevice> open_;
  /// Accessory sessions in a row that ended without a HELLO, per device: a
  /// device left in accessory mode by an older version (other identity strings)
  /// ignores us, and is reset once. A device that has answered in this run is
  /// never reset: its app was closed on purpose, and a reset would make Android
  /// open it again.
  std::map<std::string, int> silent_opens_;
  std::set<std::string> answered_;
  std::set<std::string> reset_;
  SaidOnce unreachable_;  // kinds of device that can't be opened (Windows)
};

}  // namespace spanly

#endif  // CORE_LINK_USB_HPP_
