// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_UPDATER_HPP_
#define APP_UPDATER_HPP_
// New versions of Spanly (core/security/update.hpp). Once a day, unless that is
// turned off in the menu, Spanly reads the latest release's update file. A
// newer version is offered in a message, but only while no device is connected,
// so a restart never takes a screen away in the middle of its use. Once the
// user agrees, its download is fetched and checked, then installed over this
// copy (platform::InstallUpdate), and the new version opens in Spanly's place.
// Where this copy can't be updated in place (platform::UpdateDownload), the
// release's download page opens instead. "Check for Updates…" in the menu
// looks at once, and also says when there is nothing new. Main thread, apart
// from the downloads.

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app/i18n.hpp"
#include "app/settings.hpp"
#include "core/security/update.hpp"
#include "platform/platform.hpp"

namespace spanly
{

class Updater
{
 public:
  /// `busy`: a device is connected, or its screen shown: a new version found
  /// by the daily check waits until it isn't before it is offered.
  Updater(Settings& settings, Language text, std::function<bool()> busy);
  ~Updater();
  Updater(const Updater&) = delete;
  Updater& operator=(const Updater&) = delete;

  /// Whether this copy offers updates: a published version of Spanly built
  /// with the key to check them (CMakeLists.txt, SPANLY_UPDATE_KEY), or any
  /// version when SPANLY_UPDATE_URL names an update file to try.
  bool Enabled() const;
  /// The daily check, from a little after now.
  void Start();
  /// For the menu: the new version to install, "Check for Updates…" and
  /// checking automatically; nothing where updates are off.
  std::vector<platform::MenuItem> MenuItems();

 private:
  enum class State
  {
    kIdle,
    kChecking,
    kDownloading,
    kInstalling
  };

  void Tick();
  /// Read the update file. `asked` (from the menu): say what was found, also
  /// when it is nothing new, and offer a new version at once.
  void Check(bool asked);
  void Checked(std::optional<update::Release> release, bool asked);
  /// Can install the new version here, not only open its page.
  bool CanInstall() const;
  /// Ask whether to install the new version (or open its page).
  void Offer();
  void Install();
  void Downloaded(const std::string& path, const std::string& version,
                  const std::string& page);

  Settings& settings_;
  const Language text_;
  std::function<bool()> busy_;
  const std::optional<update::Version> version_;  // this copy's
  const Bytes key_;
  const std::string url_;
  std::string download_;  // platform::UpdateDownload(), found at Start()
  State state_ = State::kIdle;
  std::optional<update::Release> available_;  // newer than this copy
  bool offer_waiting_ = false;  // found by the daily check, not yet offered
  bool asking_ = false;         // the offer's message is open
  int64_t tried_at_ = 0;        // the last check, done or not
  // False once this is gone, for what runs after it (downloads, timers).
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

}  // namespace spanly

#endif  // APP_UPDATER_HPP_
