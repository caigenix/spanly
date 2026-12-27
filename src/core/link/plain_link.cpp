// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/plain_link.hpp"

#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "core/log.hpp"

namespace spanly
{

PlainLink::PlainLink(net::Socket socket, std::string serial)
    : socket_(std::move(socket)), serial_(std::move(serial))
{
  net::SetNoDelay(socket_);
}

PlainLink::~PlainLink() = default;

void PlainLink::Start()
{
  auto self = std::static_pointer_cast<PlainLink>(shared_from_this());
  std::thread([self] { self->ReadLoop(); }).detach();
  std::thread([self] { self->WriteLoop(); }).detach();
}

bool PlainLink::Connected() const
{
  std::scoped_lock l(m_);
  return hello_seen_ && !closed_;
}

SendCost PlainLink::Transmit(Msg type, ByteView head, ByteView body)
{
  queue_.Push(type, head, body);  // dropped once closed
  return {};
}

void PlainLink::Close(const std::string& reason)
{
  bool was_up = false;
  {
    std::scoped_lock l(m_);
    if (closed_)
    {
      return;
    }
    closed_ = true;
    was_up = hello_seen_;
  }
  queue_.Close();      // wakes the writer
  socket_.Shutdown();  // wakes the reader
  if (on_closed)
  {
    on_closed();
  }
  if (!was_up)
  {
    return;
  }
  Log("USB link to the iPad or iPhone closed ({})", reason);
  if (on_disconnect)
  {
    on_disconnect();
  }
}

void PlainLink::HandleMessage(const Message& m)
{
  if (m.type == Msg::kHello)
  {
    bool first = false;
    {
      std::scoped_lock l(m_);
      first = !hello_seen_;
      hello_seen_ = true;
    }
    if (first)
    {
      Log("iPad or iPhone connected over USB");
    }
  }
  Link::HandleMessage(m);
}

void PlainLink::ReadLoop()
{
  constexpr int kWaitMs = 1000;
  net::SetReceiveTimeout(socket_, kWaitMs);
  Reader reader;
  net::ReadChunk chunk{};
  while (true)
  {
    int64_t n = net::Receive(socket_, chunk.data(), chunk.size());
    {
      std::scoped_lock l(m_);
      if (closed_)
      {
        return;
      }
    }
    if (n == 0)
    {
      return Close("connection ended");
    }
    if (n < 0)
    {
      auto silent =
          Clock::now().time_since_epoch().count() - last_receive_.load();
      if (Clock::duration(silent) > kSilence)
      {
        return Close("no heartbeat");
      }
      continue;  // receive timeout: check again
    }
    last_receive_ = Clock::now().time_since_epoch().count();
    reader.Push(ByteView(chunk.data(), static_cast<size_t>(n)));
    Drain(reader);
  }
}

/// HELLO_REQUEST until the app says HELLO (it waits for its user to agree
/// first), then a heartbeat whenever nothing else went out for 0.5 s.
/// Everything queued goes out in one write.
void PlainLink::WriteLoop()
{
  Buffer batch;
  while (true)
  {
    SendQueue::Taken taken = queue_.Take(batch, kHeartbeatEvery);
    if (taken == SendQueue::Taken::kClosed)
    {
      return;
    }
    if (taken == SendQueue::Taken::kTimeout)
    {
      EncodeTo(batch, SaidHello() ? Msg::kNop : Msg::kHelloRequest);
    }
    if (!net::SendAll(socket_, batch))
    {
      return Close("write failed");
    }
  }
}

}  // namespace spanly
