// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/listeners.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"

namespace spanly {

TcpListener::TcpListener(uint16_t port, std::function<Bytes()> secret)
    : port_(port), secret_(std::move(secret)) {}

TcpListener::~TcpListener() {
  try {
    SetEnabled(false);
    // Nothing more to do while shutting down.
    // NOLINTNEXTLINE(bugprone-empty-catch)
  } catch (...) {
  }
}

bool TcpListener::SetEnabled(bool enabled) {
  if (enabled == running_) return true;
  if (enabled) {
    socket_ = net::ListenTcp(port_, false);
    if (!socket_.Valid()) {
      Log("could not listen on port {} (is Spanly already running?)", port_);
      return false;
    }
    running_ = true;
    thread_ = std::thread([this] { AcceptLoop(); });
    return true;
  }
  running_ = false;
  if (thread_.joinable()) thread_.join();
  socket_.Close();
  std::vector<std::weak_ptr<TcpLink>> links;
  {
    std::scoped_lock l(m_);
    links.swap(links_);
  }
  for (auto& w : links) {
    if (auto link = w.lock()) link->Close("listener stopped");
  }
  return true;
}

void TcpListener::AcceptLoop() {
  while (running_) {
    std::string peer;
    net::Socket s = net::Accept(socket_, 500, &peer);
    if (!s.Valid()) continue;
    auto link = std::make_shared<TcpLink>(std::move(s), secret_(), peer);
    {
      std::scoped_lock l(m_);
      std::erase_if(links_, [](auto& w) { return w.expired(); });
      links_.push_back(link);
    }
    if (on_connection) on_connection(link);
    link->Start();
  }
}

}  // namespace spanly
