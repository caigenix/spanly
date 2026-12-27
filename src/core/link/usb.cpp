// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/usb.hpp"

#include <libusb.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"

namespace spanly
{

namespace
{

constexpr uint16_t kGoogle = 0x18D1;
constexpr uint16_t kApple = 0x05AC;
// Vendors that make Android phones/devices (used together with interface
// sniffing).
constexpr std::array<uint16_t, 22> kAndroidVendors = {
    0x18D1, 0x2717, 0x04E8, 0x22B8, 0x2A70, 0x12D1, 0x0BB4, 0x1004,
    0x0FCE, 0x19D2, 0x2A45, 0x05C6, 0x0E8D, 0x1BBB, 0x17EF, 0x0B05,
    0x22D9, 0x2D95, 0x2AE5, 0x29A9, 0x1949, 0x2916};

/// The product IDs a device has in accessory mode.
constexpr uint16_t kFirstAccessory = 0x2D00;
constexpr uint16_t kLastAccessory = 0x2D05;

/// An adb interface's class, subclass and protocol; PTP and MTP's class.
constexpr uint8_t kAdbClass = 0xFF;
constexpr uint8_t kAdbSubClass = 0x42;
constexpr uint8_t kAdbProtocol = 0x01;
constexpr uint8_t kImageClass = 0x06;

/// Android Open Accessory's requests to the device (USB control transfers).
constexpr uint8_t kVendorIn = 0xC0;
constexpr uint8_t kVendorOut = 0x40;
constexpr uint8_t kGetProtocol = 51;
constexpr uint8_t kSendString = 52;
constexpr uint8_t kStart = 53;
constexpr unsigned kControlTimeoutMs = 1000;

constexpr std::chrono::seconds kScanEvery{1};
/// How long a device takes to come back as an accessory.
constexpr std::chrono::seconds kSwitchTime{10};
/// Before one without accessory mode is asked again.
constexpr std::chrono::hours kLeaveAlone{24};

bool IsAccessory(const libusb_device_descriptor& d)
{
  return d.idVendor == kGoogle && d.idProduct >= kFirstAccessory &&
         d.idProduct <= kLastAccessory;
}

std::string Text(libusb_device_handle* h, uint8_t index)
{
  if (index == 0)
  {
    return {};
  }
  constexpr size_t kMaxDescriptor = 256;  // its length is one byte
  std::array<unsigned char, kMaxDescriptor> buf{};
  int n = libusb_get_string_descriptor_ascii(h, index, buf.data(),
                                             static_cast<int>(buf.size()));
  if (n <= 0)
  {
    return {};
  }
  std::string s(reinterpret_cast<char*>(buf.data()), static_cast<size_t>(n));
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())) != 0)
  {
    s.pop_back();
  }
  return s;
}

std::string Lower(std::string s)
{
  std::ranges::transform(s, s.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return s;
}

std::string DisplayName(libusb_device_handle* h,
                        const libusb_device_descriptor& d)
{
  std::string maker = Text(h, d.iManufacturer);
  std::string product = Text(h, d.iProduct);
  if (product.empty())
  {
    product = "Android device";
  }
  return maker.empty() || Lower(product).starts_with(Lower(maker))
             ? product
             : maker + " " + product;
}

/// A known Android vendor, or an adb / MTP / PTP interface.
bool LooksLikeAndroid(libusb_device* dev, const libusb_device_descriptor& d)
{
  if (d.idVendor == kApple)
  {
    return false;
  }
  if (IsAccessory(d) ||
      std::ranges::find(kAndroidVendors, d.idVendor) != kAndroidVendors.end())
  {
    return true;
  }
  libusb_config_descriptor* cfg = nullptr;
  if (libusb_get_active_config_descriptor(dev, &cfg) != 0)
  {
    return false;
  }
  bool found = false;
  for (unsigned i = 0; i < cfg->bNumInterfaces && !found; ++i)
  {
    const auto& alt = cfg->interface[i].altsetting[0];
    bool adb = alt.bInterfaceClass == kAdbClass &&
               alt.bInterfaceSubClass == kAdbSubClass &&
               alt.bInterfaceProtocol == kAdbProtocol;
    found = adb || alt.bInterfaceClass == kImageClass;
  }
  libusb_free_config_descriptor(cfg);
  return found;
}

/// Why an Android device can't be opened, said once per kind of device
/// (`told`). On Windows the cause is known: libusb only reaches devices through
/// a WinUSB-style driver, and a device in its normal mode has one only for its
/// USB debugging (adb) interface.
void ExplainUnreachable(const libusb_device_descriptor& d, SaidOnce& told)
{
#ifdef _WIN32
  if (!told.First((uint32_t{d.idVendor} << 16U) | d.idProduct))
  {
    return;
  }
  if (IsAccessory(d))
  {
    Log("can't open the device's USB accessory link: it needs the WinUSB "
        "driver "
        "(install Spanly with its setup program, or use Zadig)");
  }
  else
  {
    Log("an Android device ({:04x}:{:04x}) is plugged in, but Windows doesn't "
        "let "
        "Spanly reach it: turn on USB debugging on the device (Settings > "
        "Developer options)",
        d.idVendor, d.idProduct);
  }
#else
  (void)d;
  (void)told;
#endif
}

}  // namespace

std::shared_ptr<UsbLink> UsbLink::Create(std::function<std::string()> serial,
                                         std::string computer_name,
                                         std::string computer_id)
{
  auto link = std::shared_ptr<UsbLink>(new UsbLink(
      std::move(serial), std::move(computer_name), std::move(computer_id)));
  if (libusb_init(&link->ctx_) != 0)
  {
    Log("libusb unavailable; no raw USB link");
    return nullptr;
  }
  return link;
}

void UsbLink::Start()
{
  if (!scanner_.joinable())
  {
    scanner_ = std::thread([this] { ScanLoop(); });
  }
}

UsbLink::~UsbLink()
{
  running_ = false;
  if (scanner_.joinable())
  {
    scanner_.join();  // no new session after this
  }
  {
    // The session's loops all stop once the handle isn't theirs any more (the
    // reader within its read timeout, sooner while the app sends heartbeats);
    // they use this object until then.
    std::scoped_lock l(m_);
    handle_ = nullptr;
  }
  queue_.Close();
  if (session_.joinable())
  {
    session_.join();
  }
  if (ctx_)
  {
    libusb_exit(ctx_);
  }
}

bool UsbLink::Connected() const
{
  std::scoped_lock l(m_);
  return handle_ != nullptr && hello_seen_;
}

std::optional<UsbDevice> UsbLink::Device() const
{
  std::scoped_lock l(m_);
  return hello_seen_ ? open_ : std::nullopt;
}

void UsbLink::ScanLoop()
{
  while (running_)
  {
    bool idle = false;
    {
      std::scoped_lock l(m_);
      idle = handle_ == nullptr && !open_;
    }
    if (idle)
    {
      Scan();
    }
    std::this_thread::sleep_for(kScanEvery);
  }
}

void UsbLink::Scan()
{
  std::string want = serial_ ? serial_() : std::string();
  if (want.empty())
  {
    return;
  }
  libusb_device** list = nullptr;
  ssize_t n = libusb_get_device_list(ctx_, &list);
  for (ssize_t i = 0; i < n; ++i)
  {
    libusb_device_descriptor d{};
    libusb_device_handle* h = nullptr;
    if (libusb_get_device_descriptor(list[i], &d) != 0 || d.iSerialNumber == 0)
    {
      continue;
    }
    if (libusb_open(list[i], &h) != 0)
    {
      if (LooksLikeAndroid(list[i], d))
      {
        ExplainUnreachable(d, unreachable_);
      }
      continue;
    }
    std::string serial = Text(h, d.iSerialNumber);
    libusb_close(h);
    if (serial != want)
    {
      continue;
    }
    bool redo = false;
    if (IsAccessory(d))
    {
      std::scoped_lock l(m_);
      if (silent_opens_[serial] >= 2 && !answered_.contains(serial) &&
          reset_.insert(serial).second)
      {
        redo = true;
        silent_opens_[serial] = 0;
        last_switch_.erase(serial);
      }
    }
    if (redo)
    {
      // Android keeps the accessory it has until it sees a disconnect: reset
      // the port, and set accessory mode up again once the device is back in
      // its normal mode.
      Log("the device doesn't answer on its accessory link; resetting it");
      libusb_device_handle* r = nullptr;
      if (libusb_open(list[i], &r) == 0)
      {
        libusb_reset_device(r);
        libusb_close(r);
      }
    }
    else if (IsAccessory(d))
    {
      Open(list[i]);
    }
    else
    {
      SwitchToAccessory(list[i], want);
    }
    break;
  }
  if (list)
  {
    libusb_free_device_list(list, 1);
  }
}

std::vector<UsbDevice> UsbLink::Devices()
{
  std::vector<UsbDevice> found;
  std::set<std::string> seen;
  libusb_device** list = nullptr;
  ssize_t n = libusb_get_device_list(ctx_, &list);
  for (ssize_t i = 0; i < n; ++i)
  {
    libusb_device_descriptor d{};
    if (libusb_get_device_descriptor(list[i], &d) != 0 ||
        d.iSerialNumber == 0 || !LooksLikeAndroid(list[i], d))
    {
      continue;
    }
    libusb_device_handle* h = nullptr;
    if (libusb_open(list[i], &h) != 0)
    {
      // Already claimed by us (the open accessory link): report what we know.
      std::scoped_lock l(m_);
      if (open_ && seen.insert(open_->serial).second)
      {
        found.push_back(*open_);
      }
      if (!open_)
      {
        ExplainUnreachable(d, unreachable_);
      }
      continue;
    }
    UsbDevice t{Text(h, d.iSerialNumber), DisplayName(h, d), IsAccessory(d)};
    libusb_close(h);
    if (!t.serial.empty() && seen.insert(t.serial).second)
    {
      found.push_back(t);
    }
  }
  if (list)
  {
    libusb_free_device_list(list, 1);
  }
  return found;
}

/// AOA handshake: GET_PROTOCOL, SEND_STRING x6, START.
void UsbLink::SwitchToAccessory(libusb_device* dev, const std::string& serial)
{
  auto last = last_switch_.find(serial);
  if (last != last_switch_.end() &&
      std::chrono::steady_clock::now() < last->second + kSwitchTime)
  {
    return;  // re-enumerating
  }
  libusb_device_handle* h = nullptr;
  if (libusb_open(dev, &h) != 0)
  {
    return;
  }
  std::array<unsigned char, 2> version{};
  if (libusb_control_transfer(h, kVendorIn, kGetProtocol, 0, 0, version.data(),
                              2, kControlTimeoutMs) != 2 ||
      version[0] < 1)
  {
    Log("the device does not support USB accessory mode");
    last_switch_[serial] = std::chrono::steady_clock::now() + kLeaveAlone;
    libusb_close(h);
    return;
  }
  // Description and serial: this computer's name and ID (the app matches on
  // manufacturer and model).
  const std::array<std::string, 6> strings = {
      kManufacturer,
      kModel,
      computer_name_.empty() ? "Spanly second display" : computer_name_,
      "1.0",
      "https://github.com/caigenix/spanly",
      computer_id_.empty() ? "spanly" : computer_id_};
  for (size_t i = 0; i < strings.size(); ++i)
  {
    std::string s = strings[i];
    libusb_control_transfer(
        h, kVendorOut, kSendString, 0, static_cast<uint16_t>(i),
        reinterpret_cast<unsigned char*>(s.data()),
        static_cast<uint16_t>(s.size() + 1), kControlTimeoutMs);
  }
  libusb_control_transfer(h, kVendorOut, kStart, 0, 0, nullptr, 0,
                          kControlTimeoutMs);
  libusb_close(h);
  last_switch_[serial] = std::chrono::steady_clock::now();
  Log("asked the device to switch to USB accessory mode");
}

void UsbLink::Open(libusb_device* dev)
{
  libusb_device_handle* h = nullptr;
  if (libusb_open(dev, &h) != 0)
  {
    return;
  }
  libusb_device_descriptor d{};
  libusb_get_device_descriptor(dev, &d);
  UsbDevice info{Text(h, d.iSerialNumber), DisplayName(h, d), true};

  // Interface 0 is the accessory interface (interface 1, if present, is adb).
  libusb_config_descriptor* cfg = nullptr;
  // The endpoint's packet size: USB 2.0's for bulk transfers, and USB 1.1's
  // (the least there is).
  constexpr size_t kUsb2Packet = 512;
  constexpr size_t kUsb1Packet = 64;
  uint8_t in = 0;
  uint8_t out = 0;
  size_t packet = kUsb2Packet;
  if (libusb_get_active_config_descriptor(dev, &cfg) == 0)
  {
    const auto& alt = cfg->interface[0].altsetting[0];
    for (unsigned e = 0; e < alt.bNumEndpoints; ++e)
    {
      const auto& ep = alt.endpoint[e];
      if ((ep.bmAttributes & 3) != LIBUSB_TRANSFER_TYPE_BULK)
      {
        continue;
      }
      if ((ep.bEndpointAddress & LIBUSB_ENDPOINT_IN) != 0)
      {
        in = ep.bEndpointAddress;
      }
      else
      {
        out = ep.bEndpointAddress;
        packet = std::max<size_t>(ep.wMaxPacketSize, kUsb1Packet);
      }
    }
    libusb_free_config_descriptor(cfg);
  }
  libusb_set_auto_detach_kernel_driver(h, 1);  // Linux only; harmless elsewhere
  int claimed = in != 0 && out != 0 ? libusb_claim_interface(h, 0)
                                    : LIBUSB_ERROR_NOT_FOUND;
  if (claimed != 0)
  {
    Log("could not claim the device's accessory interface: {}{}",
        libusb_error_name(claimed),
#ifdef _WIN32
        " (it needs the WinUSB driver: install Spanly with its setup program, "
        "or use Zadig)");
#else
        "");
#endif
    libusb_close(h);
    return;
  }
  {
    std::scoped_lock l(m_);
    handle_ = h;
    open_ = info;
    hello_seen_ = false;
  }
  queue_.Reopen();
  // The reader owns the handle: it starts the writer and heartbeat, and cleans
  // up after both. (The previous session has ended: open() runs only once it
  // has let go of the device.)
  if (session_.joinable())
  {
    session_.join();
  }
  session_ = std::thread([this, h, in, out, packet] {
    std::thread writer([this, h, out, packet] { WriteLoop(h, out, packet); });
    std::thread heartbeat([this, h] { HeartbeatLoop(h); });
    ReadLoop(h, in);
    writer.join();
    heartbeat.join();
    libusb_release_interface(h, 0);
    libusb_close(h);
    std::scoped_lock l(m_);
    open_.reset();  // the scanner may open the device again
  });
}

}  // namespace spanly
