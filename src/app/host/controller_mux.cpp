// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// iPads and iPhones on the cable (core/link/usbmux.hpp): the computer says who
// it is as soon as the Spanly app answers, the device's user agrees on the
// device, and the first time ours agrees here too; then it is paired, as an
// Android device on the accessory is, and can use Wi-Fi from then on.
#include <memory>
#include <string>

#include "app/host/controller.hpp"
#include "app/i18n.hpp"
#include "core/log.hpp"

namespace spanly {

void Controller::StartMux() {
  mux_ = std::make_unique<UsbMux>();
  mux_->on_link = [this](const std::shared_ptr<PlainLink>& l) {
    Wire(l);
    // Who is on the cable, before the device decides whether to say HELLO.
    Bytes identity = computer_id_;
    identity.insert(identity.end(), name_.begin(), name_.end());
    l->Send(Msg::kIdentity, identity);
    l->Start();
  };
  mux_->Start();
}

/// Main thread. True once the device on `l` may stream: it was paired on the
/// cable, or the user here just agreed (then it is paired now, with a new
/// secret if it was paired another way before). It gets PAIR, its Wi-Fi secret,
/// at each HELLO on the cable.
bool Controller::TrustCable(const Hello& h,
                            const std::shared_ptr<PlainLink>& l) {
  if (h.id.empty()) return false;
  std::string name = h.name.empty() ? Tr("iPad or iPhone") : h.name;
  if (!paired_.PairedOnCable(h.id, l->Serial())) {
    if (!asking_.insert(l->Serial()).second) return false;  // asking already
    bool yes = platform::Confirm(
        Trf("Use “{}” as a second screen?", name),
        Tr("It is plugged into this computer with Spanly open. Both then "
           "remember each other, and it can also connect over Wi-Fi."),
        Tr("Use as Second Screen"), Tr("Don't Allow"));
    asking_.erase(l->Serial());
    if (!yes) {
      Log("not using {} (on USB)", name);
      l->Send(Msg::kDenied);
      mux_->Leave(l->Serial());  // until it is unplugged
      return false;
    }
    Log("paired with {} over USB", name);
  }
  Bytes pair = paired_.Pair(h.id, name, l->Serial(), false);
  pair.insert(pair.end(), name_.begin(), name_.end());
  l->Send(Msg::kPair, pair);
  return true;
}

/// A forgotten device lets go of the cable too (it asks again next time).
void Controller::CloseCable(const std::string& id) {
  for (const auto& s : sessions_) {
    if (s->Id() != id) continue;
    if (auto l = std::dynamic_pointer_cast<PlainLink>(s->link()))
      l->Close("forgotten");
  }
}

}  // namespace spanly
