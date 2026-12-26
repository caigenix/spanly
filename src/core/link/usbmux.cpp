// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/usbmux.hpp"

#include <algorithm>
#include <chrono>
#include <exception>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"

namespace spanly {
namespace usbmux {

namespace {

constexpr uint32_t kVersion = 1;  // plist messages
constexpr uint32_t kPlistMessage = 8;
constexpr size_t kHeader = 16;

void PutLe(Bytes& out, uint32_t v) {
  for (unsigned i = 0; i < 4; ++i)
    out.push_back(static_cast<uint8_t>(v >> (8U * i)));
}

uint32_t LeAt(const uint8_t* p) {
  return static_cast<uint32_t>(p[0]) | static_cast<uint32_t>(p[1]) << 8U |
         static_cast<uint32_t>(p[2]) << 16U |
         static_cast<uint32_t>(p[3]) << 24U;
}

std::string Escape(const std::string& s) {
  std::string out;
  for (char c : s) {
    switch (c) {
      case '&':
        out += "&amp;";
        break;
      case '<':
        out += "&lt;";
        break;
      case '>':
        out += "&gt;";
        break;
      default:
        out += c;
    }
  }
  return out;
}

/// The text of the element right after `<key>key</key>`, if it is `tag`.
std::optional<std::string> Value(const std::string& plist,
                                 const std::string& key,
                                 const std::string& tag) {
  size_t at = plist.find("<key>" + key + "</key>");
  if (at == std::string::npos) return std::nullopt;
  at = plist.find('<', at + key.size() + 11);
  std::string open = "<" + tag + ">";
  if (at == std::string::npos || plist.compare(at, open.size(), open) != 0)
    return std::nullopt;
  at += open.size();
  size_t end = plist.find("</" + tag + ">", at);
  if (end == std::string::npos) return std::nullopt;
  return plist.substr(at, end - at);
}

/// One whole message from `s`, or none if it went away.
std::optional<std::string> Read(const net::Socket& s) {
  Bytes header(kHeader);
  for (size_t got = 0; got < header.size();) {
    int64_t n = net::Receive(s, header.data() + got, header.size() - got);
    if (n <= 0) return std::nullopt;
    got += static_cast<size_t>(n);
  }
  uint32_t length = LeAt(header.data());
  if (length < kHeader || length > (1U << 20)) return std::nullopt;
  std::string body(length - kHeader, '\0');
  for (size_t got = 0; got < body.size();) {
    int64_t n = net::Receive(s, reinterpret_cast<uint8_t*>(body.data()) + got,
                             body.size() - got);
    if (n <= 0) return std::nullopt;
    got += static_cast<size_t>(n);
  }
  return body;
}

std::string Request(const std::string& type,
                    std::map<std::string, int64_t> integers = {}) {
  integers.emplace("kLibUSBMuxVersion", 3);
  return Plist({{"MessageType", type},
                {"ClientVersionString", "spanly"},
                {"ProgName", "Spanly"}},
               integers);
}

}  // namespace

Bytes Packet(const std::string& plist, uint32_t tag) {
  Bytes out;
  PutLe(out, static_cast<uint32_t>(kHeader + plist.size()));
  PutLe(out, kVersion);
  PutLe(out, kPlistMessage);
  PutLe(out, tag);
  out.insert(out.end(), plist.begin(), plist.end());
  return out;
}

std::string Plist(const std::map<std::string, std::string>& strings,
                  const std::map<std::string, int64_t>& integers) {
  std::string out =
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
      "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
      "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
      "<plist version=\"1.0\"><dict>";
  for (const auto& [key, value] : strings)
    out += "<key>" + key + "</key><string>" + Escape(value) + "</string>";
  for (const auto& [key, value] : integers) {
    out += "<key>" + key + "</key><integer>" + std::to_string(value) +
           "</integer>";
  }
  return out + "</dict></plist>\n";
}

std::optional<std::string> String(const std::string& plist,
                                  const std::string& key) {
  return Value(plist, key, "string");
}

std::optional<int64_t> Integer(const std::string& plist,
                               const std::string& key) {
  auto v = Value(plist, key, "integer");
  if (!v || v->empty()) return std::nullopt;
  try {
    return std::stoll(*v);
  } catch (const std::exception&) {
    return std::nullopt;
  }
}

net::Socket Open() {
#ifdef _WIN32
  return net::ConnectLoopback(27015);  // Apple Mobile Device Service
#else
  return net::ConnectUnix("/var/run/usbmuxd");
#endif
}

}  // namespace usbmux

UsbMux::UsbMux(std::function<net::Socket()> open) : open_(std::move(open)) {}

UsbMux::~UsbMux() {
  running_ = false;
  {
    std::scoped_lock l(m_);
    listening_.Shutdown();  // wakes the watcher
  }
  if (watcher_.joinable()) watcher_.join();
  if (connector_.joinable()) connector_.join();
  // Their on_closed points here: no link may outlive this.
  std::vector<std::shared_ptr<PlainLink>> open;
  {
    std::scoped_lock l(m_);
    for (auto& [id, d] : devices_) {
      if (auto link = d.link.lock()) open.push_back(link);
    }
  }
  for (auto& link : open) {
    link->on_closed = nullptr;
    link->Close("Spanly is quitting");
  }
}

void UsbMux::Start() {
  if (running_.exchange(true)) return;
  watcher_ = std::thread([this] { Watch(); });
  connector_ = std::thread([this] {
    while (running_) {
      TryDevices();
      for (int i = 0; i < 20 && running_; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  });
}

void UsbMux::Leave(const std::string& serial) {
  std::scoped_lock l(m_);
  left_.insert(serial);
}

/// Follows devices coming and going; reconnects to usbmuxd if it restarts (or
/// isn't there yet: Apple Devices installed later on Windows).
void UsbMux::Watch() {
  bool told = false;
  while (running_) {
    net::Socket s = open_();
    if (!s.Valid() || !Listen(s)) {
      if (!told) Log("iPad and iPhone over USB: usbmuxd isn't running");
      told = true;
      for (int i = 0; i < 50 && running_; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
      continue;
    }
    told = false;
    net::SetReceiveTimeout(s, 0);  // events come when they come
    {
      std::scoped_lock l(m_);
      if (!running_) return;
      listening_ = std::move(s);
    }
    while (running_) {
      auto event = usbmux::Read(listening_);
      if (!event) break;  // usbmuxd went away (or we are stopping)
      Event(*event);
    }
    std::scoped_lock l(m_);
    devices_.clear();
    listening_.Close();
  }
}

bool UsbMux::Listen(const net::Socket& s) {
  net::SetReceiveTimeout(s, 3000);
  if (!net::SendAll(s, usbmux::Packet(usbmux::Request("Listen"), 1)))
    return false;
  auto reply = usbmux::Read(s);
  return reply && usbmux::Integer(*reply, "Number") == 0;
}

void UsbMux::Event(const std::string& plist) {
  auto type = usbmux::String(plist, "MessageType");
  auto id = usbmux::Integer(plist, "DeviceID");
  if (!type || !id) return;
  std::shared_ptr<PlainLink> unplugged;
  {
    std::scoped_lock l(m_);
    if (*type == "Attached" &&
        usbmux::String(plist, "ConnectionType").value_or("USB") == "USB") {
      std::string serial = usbmux::String(plist, "SerialNumber").value_or("");
      devices_[*id] = Device{serial, {}, 0, {}};
    } else if (*type == "Detached") {
      if (auto it = devices_.find(*id); it != devices_.end()) {
        left_.erase(it->second.serial);  // plugged in again: ask again
        unplugged = it->second.link.lock();
        devices_.erase(it);
      }
    }
  }
  // Without the lock, which its on_closed takes.
  if (unplugged) unplugged->Close("unplugged");
}

/// Each device plugged in that has no link yet: is the Spanly app open on it?
void UsbMux::TryDevices() {
  std::vector<std::pair<int64_t, std::string>> idle;
  auto now = std::chrono::steady_clock::now();
  {
    std::scoped_lock l(m_);
    for (const auto& [id, d] : devices_) {
      if (!d.link.expired() || left_.contains(d.serial) || now < d.next_try)
        continue;
      idle.emplace_back(id, d.serial);
    }
  }
  for (const auto& [id, serial] : idle) {
    net::Socket s = Connect(id, usbmux::kAppPort);
    if (!s.Valid()) continue;
    auto link = std::make_shared<PlainLink>(std::move(s), serial);
    std::weak_ptr<PlainLink> weak = link;
    // Set before the watcher can find the link, and close it.
    link->on_closed = [this, id, weak] {
      auto l = weak.lock();
      bool hello = l && l->SaidHello();
      std::scoped_lock lock(m_);
      auto it = devices_.find(id);
      if (it == devices_.end()) return;
      Device& d = it->second;
      d.silent = hello ? 0 : d.silent + 1;
      // 4 s, 8 s, ... up to a minute, while its user hasn't agreed.
      int wait = hello ? 0 : std::min(60, 2 << std::min(d.silent, 5));
      d.next_try =
          std::chrono::steady_clock::now() + std::chrono::seconds(wait);
    };
    int silent = 0;
    {
      std::scoped_lock l(m_);
      auto it = devices_.find(id);
      if (it == devices_.end()) continue;  // unplugged meanwhile
      it->second.link = link;
      silent = it->second.silent;
    }
    if (silent == 0)
      Log("Spanly answered on the iPad or iPhone on USB ({})", serial);
    if (on_link) on_link(link);
  }
}

net::Socket UsbMux::Connect(int64_t id, uint16_t port) const {
  net::Socket s = open_();
  if (!s.Valid()) return {};
  net::SetReceiveTimeout(s, 3000);
  // usbmuxd wants the port in network byte order, read as a host integer.
  auto swapped = static_cast<int64_t>(((port & 0xFFU) << 8U) | (port >> 8U));
  std::string request =
      usbmux::Request("Connect", {{"DeviceID", id}, {"PortNumber", swapped}});
  if (!net::SendAll(s, usbmux::Packet(request, 2))) return {};
  auto reply = usbmux::Read(s);
  if (!reply || usbmux::Integer(*reply, "Number") != 0) return {};
  return s;  // from here on, the app's own connection
}

}  // namespace spanly
