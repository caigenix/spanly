// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Paired devices: forgetting them, and pairing one over Wi-Fi by code (the
// "Pair a Device over Wi-Fi…" message, the code to compare, and the exchange
// with the device on the listener's thread).
#include <chrono>
#include <format>
#include <functional>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "app/host/controller.hpp"
#include "app/i18n.hpp"
#include "core/log.hpp"
#include "core/security/code_pairing.hpp"

namespace spanly
{

void Controller::ForgetDevice(const std::string& id)
{
  if (auto d = paired_.Forget(id))
  {
    Unpair(*d);
  }
}

void Controller::ForgetAllDevices()
{
  for (const auto& d : paired_.ForgetAll())
  {
    Unpair(d);
  }
}

/// Its Wi-Fi connections end; if it is the device chosen for the cable, Spanly
/// lets go of it there too, until it is chosen again (which pairs it again).
void Controller::Unpair(const PairedDevice& d)
{
  Log("forgot {}", d.name);
  wifi_->CloseDevice(d.id);
  CloseCable(d.id);
  if (!d.usb_serial.empty() && d.usb_serial == ChosenSerial())
  {
    settings_.ClearDevice();
    if (usb_)
    {
      usb_->Disconnect();
    }
  }
}

namespace
{

/// How long both users have to compare the codes.
constexpr std::chrono::seconds kAskFor{120};
/// And the time their answer has to get here.
constexpr std::chrono::seconds kAnswerSlack{10};

/// The answer, or false if none came in time.
bool Answer(std::future<bool>& f, std::chrono::seconds wait)
{
  try
  {
    return f.wait_for(wait) == std::future_status::ready && f.get();
  }
  catch (const std::future_error&)
  {
    return false;  // the question went away unanswered
  }
}

}  // namespace

void Controller::OpenPairing()
{
  if (pairable_)
  {
    return;
  }
  if (!settings_.wifi())
  {
    SetWifi(true);
  }
  pairable_ = true;
  beacon_->SetPairable(true);
  Log("open to pairing by code");
  auto close = std::make_shared<std::function<void()>>();
  close_open_message_ = close;
  platform::Confirm(
      text_.Tr("Pair a Device over Wi-Fi"),
      text_.Trf(
          "On the device, open Spanly and tap “{0}” under “Pair "
          "with a device nearby”. On another computer, choose Show Another "
          "Computer’s Screen › Pair with {0}… in its Spanly menu. Both "
          "screens then show a code to compare.\n\nDevices nearby can find "
          "this computer while this message is open.",
          name_),
      text_.Tr("Stop Pairing"), "", close);
  if (close_open_message_ == close)
  {
    close_open_message_.reset();
  }
  if (code_question_)
  {
    return ShowCode();  // a device asked: its code now
  }
  // The user stopped: a device still on its way gets no.
  ClosePairing();
}

void Controller::ClosePairing()
{
  if (close_open_message_ && *close_open_message_)
  {
    (*close_open_message_)();
  }
  if (!pairable_.exchange(false))
  {
    return;
  }
  beacon_->SetPairable(false);
  Log("closed to pairing by code");
}

/// The device's code, to compare with the one on its screen.
void Controller::ShowCode()
{
  auto q = std::exchange(code_question_, std::nullopt);
  if (!q)
  {
    return;
  }
  auto close = std::make_shared<std::function<void()>>();
  close_code_ = close;
  bool yes = platform::Confirm(
      text_.Trf("Pair with “{}”?", q->name),
      text_.Trf(
          "Code: {} {}\n\nCheck that “{}” shows the same code, then choose "
          "Pair here and on the device.",
          q->code.substr(0, 3), q->code.substr(3), q->name),
      text_.Tr("Pair"), text_.Tr("Cancel"), close);
  if (close_code_ == close)
  {
    close_code_.reset();
  }
  q->answer->set_value(yes);
}

/// The device's user said no (or nobody answered): the question goes away.
void Controller::TakeBackCode()
{
  if (auto q = std::exchange(code_question_, std::nullopt))
  {
    q->answer->set_value(false);
  }
  if (close_code_ && *close_code_)
  {
    (*close_code_)();
  }
}

void Controller::PairByCode(net::Socket s, const std::string& peer)
{
  // Open only while the user has "Pair a Device" open, and for one at a time.
  if (!pairable_ || pairing_busy_.exchange(true))
  {
    return;
  }
  struct Done
  {
    Controller* c;
    explicit Done(Controller* owner) : c(owner) {}
    Done(const Done&) = delete;
    Done& operator=(const Done&) = delete;
    ~Done()
    {
      c->pairing_busy_ = false;
      // Over unless the "Pair a Device" message is still up (the device left
      // before its code showed: another may try).
      platform::RunOnMain([c = c] {
        if (!c->close_open_message_)
        {
          c->ClosePairing();
        }
      });
    }
  } done{this};

  pairing::Host side(s, {computer_id_, name_});
  auto agreement = side.Start();
  if (!agreement)
  {
    Log("pairing with {}: it left before both had a code", peer);
    return;
  }
  std::string id = ToHex(agreement->peer.id);
  std::string name = agreement->peer.name;
  Log("{} ({}) asks to pair", name, peer);
  auto asked = std::make_shared<std::promise<bool>>();
  std::future<bool> user = asked->get_future();
  platform::RunOnMain(
      [this, q = CodeQuestion{name, agreement->code, std::move(asked)}] {
        code_question_ = q;
        if (close_open_message_)
        {
          // OpenPairing shows the code once its message is gone.
          if (*close_open_message_)
          {
            (*close_open_message_)();
          }
        }
        else
        {
          TakeBackCode();  // the user stopped pairing meanwhile
        }
      });

  // The device's user may answer first: if they said no, the question here
  // goes away.
  net::SetReceiveTimeout(
      s, static_cast<int>(
             std::chrono::milliseconds(kAskFor + kAnswerSlack).count()));
  std::promise<bool> viewer;
  std::future<bool> viewer_said = viewer.get_future();
  std::thread reader([this, &side, &viewer] {
    bool yes = side.ViewerAnswer();
    if (!yes)
    {
      platform::RunOnMain([this] { TakeBackCode(); });
    }
    viewer.set_value(yes);
  });
  bool here = Answer(user, kAskFor);
  if (!here)
  {
    platform::RunOnMain([this] { TakeBackCode(); });
  }
  bool both = here && Answer(viewer_said, kAskFor);
  std::optional<Bytes> secret;
  if (both)
  {
    secret = paired_.Pair(id, name, "", true);
  }
  side.Finish(secret);
  s.Shutdown();  // the reader has its answer, or gives up now
  reader.join();
  if (both)
  {
    Log("paired with {} by code", name);
  }
  else
  {
    Log("{} wasn't paired", name);
  }
}

}  // namespace spanly
