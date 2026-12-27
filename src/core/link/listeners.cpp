// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/listeners.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/security/code_pairing.hpp"

namespace spanly
{

TcpListener::TcpListener(uint16_t port, TcpLink::SecretLookup secret,
                         Bytes host_id, UdpEndpoint& udp)
    : port_(port),
      secret_(std::move(secret)),
      host_id_(std::move(host_id)),
      udp_(udp)
{}

TcpListener::~TcpListener()
{
  try
  {
    SetEnabled(false);
    // Nothing more to do while shutting down.
  }
  // NOLINTNEXTLINE(bugprone-empty-catch)
  catch (...)
  {}
}

bool TcpListener::SetEnabled(bool enabled)
{
  if (enabled == running_)
  {
    return true;
  }
  if (enabled)
  {
    socket_ = net::ListenTcp(port_, false);
    if (!socket_.Valid())
    {
      Log("could not listen on port {} (is Spanly already running?)", port_);
      return false;
    }
    running_ = true;
    thread_ = std::thread([this] { AcceptLoop(); });
    return true;
  }
  running_ = false;
  if (thread_.joinable())
  {
    thread_.join();
  }
  socket_.Close();
  std::vector<std::weak_ptr<TcpLink>> links;
  {
    std::scoped_lock l(m_);
    links.swap(links_);
  }
  for (auto& w : links)
  {
    if (auto link = w.lock())
    {
      link->Close("listener stopped");
    }
  }
  return true;
}

void TcpListener::CloseDevice(const std::string& id)
{
  std::vector<std::shared_ptr<TcpLink>> gone;
  {
    std::scoped_lock l(m_);
    for (auto& w : links_)
    {
      if (auto link = w.lock(); link && link->DeviceId() == id)
      {
        gone.push_back(link);
      }
    }
  }
  for (auto& link : gone)
  {
    link->Close("no longer paired");
  }
}

void TcpListener::AcceptLoop()
{
  constexpr int kWaitMs = 500;  // then it looks whether to stop
  while (running_)
  {
    std::string peer;
    net::Socket s = net::Accept(socket_, kWaitMs, &peer);
    if (!s.Valid())
    {
      continue;
    }
    if (*unproven_ >= kMaxUnproven)
    {
      continue;  // closes it
    }
    ++*unproven_;
    std::shared_ptr<void> place(nullptr,
                                [count = unproven_](void*) { --*count; });
    // Its first bytes say what it wants: read them on a thread of its own, so
    // a device that says nothing holds up no other.
    std::thread([this, s = std::move(s), peer,
                 place = std::move(place)]() mutable {
      Route(std::move(s), peer, std::move(place));
    }).detach();
  }
}

void TcpListener::Route(net::Socket s, const std::string& peer,
                        std::shared_ptr<void> place)
{
  constexpr int kSayWhatMs = 3000;
  net::SetReceiveTimeout(s, kSayWhatMs);
  static_assert(pairing::kMagic.size() == crypto::kMagic.size());
  std::array<uint8_t, crypto::kMagic.size()> magic{};
  if (!net::ReceiveAll(s, magic))
  {
    return;
  }
  std::string_view first(reinterpret_cast<const char*>(magic.data()),
                         magic.size());
  if (first == pairing::kMagic)
  {
    if (running_ && on_pairing)
    {
      on_pairing(std::move(s), peer);
    }
    return;
  }
  if (first != crypto::kMagic)
  {
    return;
  }
  auto link = std::make_shared<TcpLink>(std::move(s), secret_, peer, host_id_,
                                        udp_, Bytes(magic.begin(), magic.end()),
                                        std::move(place), unpaired_);
  {
    std::scoped_lock l(m_);
    if (!running_)
    {
      return;  // stopped meanwhile
    }
    std::erase_if(links_, [](auto& w) { return w.expired(); });
    links_.push_back(link);
  }
  if (on_connection)
  {
    on_connection(link);
  }
  link->Start();
}

}  // namespace spanly
