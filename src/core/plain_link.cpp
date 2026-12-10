// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/plain_link.hpp"

#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "core/log.hpp"

namespace spanly {

using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""s;

PlainLink::PlainLink(net::Socket socket, std::string serial)
    : socket_(std::move(socket)), serial_(std::move(serial)) {
  net::SetNoDelay(socket_);
}

PlainLink::~PlainLink() = default;

void PlainLink::Start() {
  auto self = std::static_pointer_cast<PlainLink>(shared_from_this());
  std::thread([self] { self->ReadLoop(); }).detach();
  std::thread([self] { self->WriteLoop(); }).detach();
}

bool PlainLink::Connected() const {
  std::scoped_lock l(m_);
  return hello_seen_ && !closed_;
}

size_t PlainLink::Backlog() const {
  std::scoped_lock l(m_);
  return pending_;
}

void PlainLink::Transmit(Msg type, ByteView payload) {
  std::scoped_lock l(m_);
  if (closed_) return;
  queue_.push_back(Encode(type, payload));
  ++pending_;
  wake_.notify_one();
}

void PlainLink::Close(const std::string& reason) {
  bool was_up = false;
  {
    std::scoped_lock l(m_);
    if (closed_) return;
    closed_ = true;
    was_up = hello_seen_;
    queue_.clear();
    pending_ = 0;
    wake_.notify_all();
  }
  socket_.Shutdown();  // wakes the reader
  if (on_closed) on_closed();
  if (!was_up) return;
  Log("USB link to the iPad or iPhone closed ({})", reason);
  if (on_disconnect) on_disconnect();
}

void PlainLink::HandleMessage(const Message& m) {
  if (m.type == static_cast<uint8_t>(Msg::kHello)) {
    bool first = false;
    {
      std::scoped_lock l(m_);
      first = !hello_seen_;
      hello_seen_ = true;
    }
    if (first) Log("iPad or iPhone connected over USB");
  }
  Link::HandleMessage(m);
}

void PlainLink::ReadLoop() {
  net::SetReceiveTimeout(socket_, 1000);
  Reader reader;
  Bytes chunk(64 * 1024);
  while (true) {
    int64_t n = net::Receive(socket_, chunk.data(), chunk.size());
    {
      std::scoped_lock l(m_);
      if (closed_) return;
    }
    if (n == 0) return Close("connection ended");
    if (n < 0) {
      auto silent =
          Clock::now().time_since_epoch().count() - last_receive_.load();
      if (Clock::duration(silent) > 4s) return Close("no heartbeat");
      continue;  // receive timeout: check again
    }
    last_receive_ = Clock::now().time_since_epoch().count();
    reader.Push(ByteView(chunk.data(), static_cast<size_t>(n)));
    Drain(reader);
  }
}

/// HELLO_REQUEST until the app says HELLO (it waits for its user to agree
/// first), then a heartbeat whenever nothing else went out for 0.5 s.
void PlainLink::WriteLoop() {
  while (true) {
    Bytes next;
    {
      std::unique_lock l(m_);
      if (!wake_.wait_for(l, 500ms,
                          [&] { return closed_ || !queue_.empty(); })) {
        queue_.push_back(Encode(hello_seen_ ? Msg::kNop : Msg::kHelloRequest));
        ++pending_;
      }
      if (closed_) return;
      next = std::move(queue_.front());
      queue_.pop_front();
    }
    bool ok = net::SendAll(socket_, next);
    {
      std::scoped_lock l(m_);
      if (pending_ > 0) --pending_;
    }
    if (!ok) return Close("write failed");
  }
}

}  // namespace spanly
