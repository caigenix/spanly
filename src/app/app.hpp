// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_APP_HPP_
#define APP_APP_HPP_
// The composition root: the one place that makes Spanly's parts and gives each
// what it works with. Every part takes what it needs in its constructor, and
// makes what it needs while it runs with functions it is given (its Backend),
// so no part reaches for another through a global, and a test can give its own
// (tests/host_test.cpp). A new part is made here, and handed to its users.

#include <memory>
#include <string>

#include "app/host/controller.hpp"
#include "app/i18n.hpp"
#include "app/menu.hpp"
#include "app/options.hpp"
#include "app/settings.hpp"
#include "app/updater.hpp"
#include "app/viewer/viewer.hpp"
#include "core/security/paired.hpp"
#include "platform/platform.hpp"

namespace spanly {

class App {
 public:
  /// Before the event loop runs. `store` outlives it.
  App(Options opts, platform::Store& store);

  /// On the main thread, once the event loop runs.
  void Start();

 private:
  Controller::Parts HostParts();
  Viewer::Parts ViewerParts();

  // Each after what it is given: they go in the opposite order.
  const Options opts_;
  platform::Store& store_;
  const Language text_;  // the menu's and the messages'
  Settings settings_;
  const Bytes id_;          // this computer's, for devices and other computers
  const std::string name_;  // likewise
  PairedDevices paired_;
  const std::unique_ptr<platform::Desktop> desktop_;
  Controller controller_;
  Viewer viewer_;  // this computer showing another one
  Updater updater_;
  std::unique_ptr<Menu> menu_;  // from Start() on
};

}  // namespace spanly

#endif  // APP_APP_HPP_
