// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/viewer/viewer.hpp"

#include <algorithm>
#include <chrono>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "app/i18n.hpp"
#include "core/log.hpp"
#include "core/security/code_pairing.hpp"

namespace spanly
{

using std::chrono_literals::operator""s;

namespace
{

constexpr uint16_t kPort = 27184;   // hosts' Wi-Fi port and beacon
constexpr auto kGiveUpAfter = 30s;  // reconnecting a lost connection
/// Connecting, connecting to pair, and each step of pairing.
constexpr int kConnectMs = 4000;
constexpr int kPairConnectMs = 3000;
constexpr int kPairStepMs = 5000;
/// How long the users have to compare the codes.
constexpr auto kAskFor = 130s;
constexpr auto kAskForMs =
    static_cast<int>(std::chrono::milliseconds(kAskFor).count());

/// As the user would type it back: the port only when it isn't the usual one.
std::string AddressText(const HostAddress& a)
{
  bool v6 = a.host.contains(':');
  if (a.port == kPort)
  {
    return a.host;
  }
  return (v6 ? "[" + a.host + "]" : a.host) + ":" + std::to_string(a.port);
}

}  // namespace

Viewer::Viewer(Parts parts)
    : own_id_(std::move(parts.id)),
      own_hex_(ToHex(own_id_)),
      own_name_(std::move(parts.name)),
      settings_(parts.settings),
      text_(parts.text),
      hosts_(std::move(parts.hosts)),
      discovery_(std::move(parts.discovery)),
      backend_(std::move(parts.backend)),
      full_screen_(settings_.viewer_full_screen())
{}

void Viewer::Tell(const std::string& title, const std::string& message) const
{
  platform::Confirm(title, message, text_.Tr("OK"), "");
}

Viewer::~Viewer()
{
  *alive_ = false;
  try
  {
    if (session_)
    {
      session_->Stop();
    }
    // Nothing more to do while going away.
  }
  // NOLINTNEXTLINE(bugprone-empty-catch)
  catch (...)
  {}
}

void Viewer::Start()
{
  discovery_->Start();
}

std::string Viewer::DisplayName(const std::string& host_id) const
{
  if (auto h = hosts_->Find(host_id))
  {
    return h->name;
  }
  auto nearby = discovery_->Nearby();
  auto n = std::ranges::find(nearby, host_id, &NearbyHost::id);
  return n != nearby.end() ? n->name : text_.Tr("Other computer");
}

std::optional<HostAddress> Viewer::AddressOf(const ViewerHost& h) const
{
  auto nearby = discovery_->Nearby();
  auto n = std::ranges::find(nearby, h.id, &NearbyHost::id);
  if (n != nearby.end())
  {
    return HostAddress{n->address, kPort};
  }
  if (h.address.empty())
  {
    return std::nullopt;
  }
  return ParseAddress(h.address, kPort);
}

// MARK: Connecting

void Viewer::Connect(const Target& t)
{
  if (connecting_)
  {
    return;
  }
  connecting_ = true;
  Log("viewer: connecting to {} port {}", t.address.host, t.address.port);
  // The thread owns what it uses: the menu may be gone by the time it ends.
  std::thread([this, t, hosts = hosts_, alive = alive_, own = own_id_] {
    std::shared_ptr<ViewerLink> link;
    std::optional<std::string> id;
    std::optional<Failure> why;
    net::Socket s = ConnectTcp(t.address.host, t.address.port, kConnectMs);
    if (!s.Valid())
    {
      why = Failure::kUnreachable;
    }
    else
    {
      link = std::make_shared<ViewerLink>(
          std::move(s), own,
          [hosts](const std::string& host) { return hosts->SecretFor(host); });
      id = link->Handshake();
      if (!id)
      {
        why = Failure::kNotPaired;
      }
      else if (!t.host_id.empty() && *id != t.host_id)
      {
        why = Failure::kOtherComputer;
      }
    }
    platform::RunOnMain([this, t, link, id, why, alive] {
      if (!*alive)
      {
        return;
      }
      connecting_ = false;
      if (!why)
      {
        return Connected(t, link, *id);
      }
      if (link)
      {
        link->Close(Reason(*why));
      }
      Failed(t, *why);
    });
  }).detach();
}

void Viewer::Connected(const Target& t, const std::shared_ptr<ViewerLink>& link,
                       const std::string& host_id)
{
  hosts_->Used(host_id, "");
  if (t.typed)
  {
    hosts_->Remember(host_id, AddressText(t.address));
  }
  Target known = t;
  known.host_id = host_id;
  if (session_ && session_->HostId() == host_id)  // back after a drop
  {
    Log("viewer: reconnected to {}", session_->HostName());
    target_ = known;
    lost_at_ = {};
    session_->Attach(link);
    return;
  }
  if (session_)
  {
    StopShowing();
  }
  std::string name = DisplayName(host_id);
  ViewerSession::Events events{
      .lost = [this](const std::string& reason) { Lost(reason); },
      .closed =
          [this] {
            session_.reset();
            target_.reset();
          },
      .full_screen = [this](bool on) { SetFullScreen(on); },
  };
  auto session = std::make_shared<ViewerSession>(
      host_id, name, own_hex_, own_name_, text_, std::move(events), backend_);
  if (!session->Open(full_screen_))
  {
    link->Close("no window");
    Tell(text_.Tr("Can't show another computer's screen here"),
         text_.Tr(
             "This computer has no way to show video in a window (on Linux, "
             "GStreamer and GTK are needed)."));
    return;
  }
  Log("viewer: showing {}", name);
  session_ = session;
  target_ = known;
  lost_at_ = {};
  session_->Attach(link);
}

const char* Viewer::Reason(Failure why)
{
  switch (why)
  {
    case Failure::kUnreachable:
      return "unreachable";
    case Failure::kNotPaired:
      return "not paired";
    case Failure::kOtherComputer:
      return "another computer";
  }
  return "";
}

void Viewer::Failed(const Target& t, Failure why)
{
  Log("viewer: couldn't connect to {}: {}", t.address.host, Reason(why));
  // A session that lost its connection keeps trying for a while.
  if (session_ && lost_at_ != Clock::time_point{})
  {
    platform::RunAfter(2, [this, alive = alive_] {
      if (*alive)
      {
        Retry();
      }
    });
    return;
  }
  std::string name =
      t.host_id.empty() ? AddressText(t.address) : DisplayName(t.host_id);
  switch (why)
  {
    case Failure::kUnreachable:
      return Tell(
          text_.Trf("Couldn't reach {}", name),
          text_.Tr(
              "Check that the other computer is on, that Spanly runs there "
              "with “Allow Wi-Fi Connection” on, and that this computer can "
              "reach it (TCP port 27184)."));
    case Failure::kOtherComputer:
      return Tell(text_.Trf("Couldn't reach {}", name),
                  text_.Tr("Another computer answered at that address."));
    case Failure::kNotPaired:
      return Tell(
          text_.Trf("{} didn't accept this computer", name),
          text_.Tr(
              "Pair this computer with it first: on the other computer, choose "
              "Paired Devices › Pair a Device over Wi-Fi…, then choose “Pair "
              "with …” here."));
  }
}

void Viewer::Lost(const std::string& reason)
{
  if (!session_)
  {
    return;
  }
  Log("viewer: lost {} ({}); reconnecting", session_->HostName(), reason);
  if (lost_at_ == Clock::time_point{})
  {
    lost_at_ = Clock::now();
  }
  platform::RunAfter(1, [this, alive = alive_] {
    if (*alive)
    {
      Retry();
    }
  });
}

void Viewer::Retry()
{
  if (!session_ || !target_ || session_->Connected())
  {
    return;
  }
  if (Clock::now() - lost_at_ > kGiveUpAfter)
  {
    std::string name = session_->HostName();
    Log("viewer: gave up reconnecting to {}", name);
    StopShowing();
    Tell(text_.Trf("Lost the connection to {}", name),
         text_.Tr("Its screen is no longer shown here."));
    return;
  }
  Target t = *target_;
  // Its beacon says where it is now (its address may have changed).
  if (auto h = hosts_->Find(t.host_id); h && !t.typed)
  {
    if (auto a = AddressOf(*h))
    {
      t.address = *a;
    }
  }
  Connect(t);
}

void Viewer::StopShowing()
{
  if (session_)
  {
    Log("viewer: stopped showing {}", session_->HostName());
    session_->Stop();
  }
  session_.reset();
  target_.reset();
  lost_at_ = {};
}

void Viewer::SetFullScreen(bool on)
{
  full_screen_ = on;
  settings_.set_viewer_full_screen(on);
  if (session_)
  {
    session_->SetFullScreen(on);
  }
}

// MARK: Pairing

void Viewer::Pair(const NearbyHost& host)
{
  if (pairing_.exchange(true))
  {
    return;
  }
  std::thread([this, host, text = text_, hosts = hosts_, alive = alive_,
               self = pairing::Peer{own_id_, own_name_}] {
    net::Socket s = ConnectTcp(host.address, kPort, kPairConnectMs);
    std::optional<pairing::Agreement> agreement;
    std::optional<Bytes> secret;
    bool yes = false;
    if (s.Valid())
    {
      net::SetReceiveTimeout(s, kPairStepMs);
      pairing::Viewer side(s, self);
      agreement = side.Start();
      if (agreement)
      {
        auto answer = std::make_shared<std::promise<bool>>();
        std::future<bool> said = answer->get_future();
        std::string code = agreement->code;
        std::string name = agreement->peer.name;
        platform::RunOnMain([text, answer, code, name] {
          answer->set_value(platform::Confirm(
              text.Trf("Pair with “{}”?", name),
              text.Trf(
                  "Code: {} {}\n\nCheck that “{}” shows the same code, then "
                  "choose Pair here and on the other computer.",
                  code.substr(0, 3), code.substr(3), name),
              text.Tr("Pair"), text.Tr("Cancel")));
        });
        yes = said.wait_for(kAskFor) == std::future_status::ready && said.get();
        net::SetReceiveTimeout(s, kAskForMs);  // the other user may still look
        secret = side.Finish(yes);
      }
    }
    platform::RunOnMain([this, host, hosts, alive, agreement, secret, yes] {
      if (!*alive)
      {
        return;
      }
      pairing_ = false;
      if (!agreement)
      {
        Log("viewer: pairing with {} didn't start", host.name);
        Tell(text_.Trf("Couldn't pair with {}", host.name),
             text_.Tr("Keep “Pair a Device over Wi-Fi…” open on the other "
                      "computer, then try again."));
        return;
      }
      std::string id = ToHex(agreement->peer.id);
      if (!secret || secret->size() != kSecretSize)
      {
        Log("viewer: {} wasn't paired", agreement->peer.name);
        if (yes)
        {
          Tell(text_.Trf("{} wasn't paired", agreement->peer.name),
               text_.Tr("Pairing needs both computers to agree."));
        }
        return;
      }
      hosts->Pair(id, agreement->peer.name, *secret);
      Log("viewer: paired with {} by code", agreement->peer.name);
      Connect({id, {host.address, kPort}, false});
    });
  }).detach();
}

void Viewer::ConnectByAddress()
{
  auto hosts = hosts_->List();
  auto h = std::ranges::find_if(
      hosts, [](const ViewerHost& one) { return !one.address.empty(); });
  std::string last = h != hosts.end() ? h->address : "";
  auto text = platform::AskText(
      text_.Tr("Connect by Address"),
      text_.Tr(
          "The other computer's name or IP address, as this computer can reach "
          "it: through a VPN such as Tailscale, or a port forwarded to it. Add "
          ":port if it isn't 27184.\n\nThis computer must be paired with it "
          "already."),
      last, text_.Tr("Connect"), text_.Tr("Cancel"));
  if (!text)
  {
    return;
  }
  auto address = ParseAddress(*text, kPort);
  if (!address)
  {
    Tell(text_.Tr("That isn't an address"),
         text_.Tr("Type a name or an IP address, with :port if needed."));
    return;
  }
  Connect({"", *address, true});
}

void Viewer::Forget(const ViewerHost& host)
{
  if (!platform::Confirm(text_.Trf("Forget {}?", host.name),
                         text_.Tr("To show its screen here again, pair with it "
                                  "again."),
                         text_.Tr("Forget"), text_.Tr("Cancel")))
  {
    return;
  }
  if (session_ && session_->HostId() == host.id)
  {
    StopShowing();
  }
  hosts_->Forget(host.id);
  Log("viewer: forgot {}", host.name);
}

}  // namespace spanly
