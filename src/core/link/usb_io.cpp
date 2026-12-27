// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// UsbLink's session: reading, writing and heartbeats on an open accessory (see
// usb.hpp).
#include <libusb.h>

#include <array>
#include <string>
#include <utility>

#include "core/link/usb.hpp"
#include "core/log.hpp"

namespace spanly
{

void UsbLink::HandleMessage(const Message& m)
{
  if (m.type == Msg::kHello)
  {
    bool first = false;
    {
      std::scoped_lock l(m_);
      first = !hello_seen_;
      hello_seen_ = true;
      if (open_)
      {
        answered_.insert(open_->serial);
      }
    }
    if (first)
    {
      Log("device connected over USB accessory");
    }
  }
  Link::HandleMessage(m);
}

/// The app sends a heartbeat every 0.5 s, so a read only times out when it is
/// gone. (Frequent timeouts are also worth avoiding: libusb on macOS aborts the
/// pipe on each one.)
void UsbLink::ReadLoop(libusb_device_handle* h, uint8_t ep)
{
  constexpr unsigned kReadTimeoutMs = 3000;
  // As much as Android's accessory driver sends at once.
  constexpr size_t kChunkSize = 16384;
  std::array<unsigned char, kChunkSize> chunk{};
  Reader reader;
  while (true)
  {
    {
      std::scoped_lock l(m_);
      if (handle_ != h)
      {
        return;
      }
    }
    int got = 0;
    int r = libusb_bulk_transfer(h, ep, chunk.data(),
                                 static_cast<int>(chunk.size()), &got,
                                 kReadTimeoutMs);
    {
      // Closed while this read was waiting: whatever arrived belongs to the
      // next session.
      std::scoped_lock l(m_);
      if (handle_ != h)
      {
        return;
      }
    }
    if (got > 0)
    {
      reader.Push(ByteView(chunk.data(), static_cast<size_t>(got)));
      Drain(reader);
    }
    if (r == LIBUSB_ERROR_TIMEOUT)
    {
      std::scoped_lock l(m_);
      if (!hello_seen_)
      {
        continue;  // the app isn't running yet
      }
    }
    else if (r == 0)
    {
      continue;
    }
    return Close(h, r == LIBUSB_ERROR_TIMEOUT ? "no heartbeat from the app"
                                              : libusb_error_name(r));
  }
}

SendCost UsbLink::Transmit(Msg type, ByteView head, ByteView body)
{
  {
    std::scoped_lock l(m_);
    if (!handle_ || !hello_seen_)
    {
      return {};
    }
  }
  queue_.Push(type, head, body);
  return {};
}

/// Everything queued goes out in one transfer.
void UsbLink::WriteLoop(libusb_device_handle* h, uint8_t ep, size_t packet)
{
  constexpr unsigned kWriteTimeoutMs = 1000;
  Buffer batch;
  while (queue_.Take(batch) == SendQueue::Taken::kBatch)
  {
    // A transfer that is an exact multiple of the packet size would need a
    // zero-length packet to complete on the device; pad with a NOP message
    // instead.
    if (batch.size() % packet == 0)
    {
      EncodeTo(batch, Msg::kNop);
    }
    size_t off = 0;
    int r = 0;
    while (off < batch.size() && r == 0)
    {
      int sent = 0;
      r = libusb_bulk_transfer(h, ep, batch.data() + off,
                               static_cast<int>(batch.size() - off), &sent,
                               kWriteTimeoutMs);
      off += static_cast<size_t>(sent);
    }
    if (r != 0)
    {
      return Close(h, r == LIBUSB_ERROR_TIMEOUT ? "app stopped reading"
                                                : libusb_error_name(r));
    }
  }
}

/// Until the app says HELLO, keep asking for it (it may still hold a session
/// from before the link reopened). After that a NOP keeps the device's blocking
/// read responsive, and a write that stops being accepted tells us the app went
/// away.
void UsbLink::HeartbeatLoop(libusb_device_handle* h)
{
  while (true)
  {
    std::this_thread::sleep_for(kHeartbeatEvery);
    bool hello = false;
    {
      std::scoped_lock l(m_);
      if (handle_ != h)
      {
        return;
      }
      hello = hello_seen_;
    }
    if (!queue_.Idle())
    {
      continue;  // the writer is busy anyway
    }
    queue_.Push(hello ? Msg::kNop : Msg::kHelloRequest);
  }
}

void UsbLink::Disconnect()
{
  libusb_device_handle* h = nullptr;
  {
    std::scoped_lock l(m_);
    h = handle_;
  }
  if (h)
  {
    Close(h, "forgotten");
  }
}

void UsbLink::Close(libusb_device_handle* h, const std::string& reason)
{
  bool was_connected = false;
  {
    std::scoped_lock l(m_);
    if (handle_ != h)
    {
      return;
    }
    was_connected = hello_seen_;
    if (was_connected && open_)
    {
      silent_opens_.erase(open_->serial);
    }
    handle_ = nullptr;
    hello_seen_ = false;
  }
  queue_.Close();  // wakes the writer
  // Before HELLO this just means the app isn't running yet; retry quietly (and
  // count it).
  if (!was_connected)
  {
    std::scoped_lock l(m_);
    if (open_)
    {
      ++silent_opens_[open_->serial];
    }
    return;
  }
  Log("USB accessory link closed ({})", reason);
  if (on_disconnect)
  {
    on_disconnect();
  }
}

}  // namespace spanly
