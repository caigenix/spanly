// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/updater.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "app/i18n.hpp"
#include "core/env.hpp"
#include "core/log.hpp"
#include "spanly/update.hpp"
#include "spanly/version.hpp"

namespace spanly
{

using platform::MenuItem;
namespace fs = std::filesystem;

namespace
{

constexpr double kFirstCheck = 30;  // seconds after Spanly starts
constexpr double kTick = 60;
constexpr int64_t kCheckEvery = int64_t{24} * 60 * 60;
constexpr int64_t kRetryEvery = int64_t{60} * 60;  // after a check that failed
constexpr size_t kMaxUpdateFile = size_t{64} * 1024;

int64_t Now()
{
  return std::chrono::duration_cast<std::chrono::seconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

/// Paths are UTF-8 strings in Spanly; std::filesystem takes them as such only
/// from char8_t (on Windows a plain string is the ANSI code page).
fs::path Path(const std::string& utf8)
{
  return {std::u8string(utf8.begin(), utf8.end())};
}

std::string Utf8(const fs::path& p)
{
  std::u8string s = p.u8string();
  return {s.begin(), s.end()};
}

/// Keep a checked download in the update folder, alone (earlier ones go);
/// its path, or empty if it couldn't be written.
std::string Save(const std::string& name, const std::string& data)
{
  fs::path dir = Path(platform::UpdateDirectory());
  std::error_code ec;
  for (const auto& old : fs::directory_iterator(dir, ec))
  {
    fs::remove_all(old.path(), ec);
  }
  fs::path file = dir / Path(name);
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  out.write(data.data(), static_cast<std::streamsize>(data.size()));
  out.close();
  if (!out)
  {
    Log("updates: could not write {}", Utf8(file));
    return {};
  }
  return Utf8(file);
}

/// Says the new version couldn't be installed, and offers its download page.
void ShowFailure(const Language& text, const std::string& version,
                 const std::string& page)
{
  // TRANSLATORS: {} is the new version, e.g. 1.3.0.
  std::string title = text.Trf("Spanly {} couldn't be installed", version);
  if (platform::Ask(
          title,
          text.Tr("Try again later, or get it from its download page. "
                  "Spanly's log says what went wrong."),
          text.Tr("Open Download Page"), text.Tr("Cancel")))
  {
    platform::OpenLink(page);
  }
}

}  // namespace

Updater::Updater(Settings& settings, Language text, std::function<bool()> busy)
    : settings_(settings),
      text_(text),
      busy_(std::move(busy)),
      version_(update::Version::Parse(kVersion)),
      key_(update::FromPem(kUpdateKey).value_or(Bytes{})),
      url_(Env("SPANLY_UPDATE_URL").value_or(std::string(kUpdateUrl)))
{}

Updater::~Updater()
{
  *alive_ = false;
}

bool Updater::Enabled() const
{
  return !key_.empty() && version_ &&
         (version_->Published() || Env("SPANLY_UPDATE_URL"));
}

void Updater::Start()
{
  if (!Enabled())
  {
    Log("updates: off ({})",
        key_.empty() ? "built without the update key" : "not a release");
    return;
  }
  download_ = platform::UpdateDownload();
  Log("updates: from {}; {}", url_,
      download_.empty() ? "this copy can't be updated in place"
                        : "installed with " + download_);
  // Downloads left from an earlier update.
  std::error_code ec;
  for (const auto& old :
       fs::directory_iterator(Path(platform::UpdateDirectory()), ec))
  {
    fs::remove_all(old.path(), ec);
  }
  platform::RunAfter(kFirstCheck, [this, alive = alive_] {
    if (*alive)
    {
      Tick();
    }
  });
}

void Updater::Tick()
{
  int64_t now = Now();
  int64_t since = now - settings_.update_checked_at();
  // (A check "in the future" is from a clock that was wrong.)
  if (settings_.update_checks() && state_ == State::kIdle &&
      (since >= kCheckEvery || since < 0) && now - tried_at_ >= kRetryEvery)
  {
    Check(false);
  }
  if (offer_waiting_ && state_ == State::kIdle && !busy_())
  {
    Offer();
  }
  platform::RunAfter(kTick, [this, alive = alive_] {
    if (*alive)
    {
      Tick();
    }
  });
}

void Updater::Check(bool asked)
{
  if (state_ != State::kIdle)
  {
    return;
  }
  state_ = State::kChecking;
  tried_at_ = Now();
  // The thread keeps what it uses: this may be gone by the time it ends.
  std::thread([this, asked, url = url_, key = key_, alive = alive_] {
    std::optional<update::Release> release;
    if (auto text = platform::Fetch(url, kMaxUpdateFile))
    {
      release = update::ReadUpdateFile(*text, key);
      if (!release)
      {
        Log("updates: {} is not an update file signed with Spanly's key", url);
      }
    }
    else
    {
      Log("updates: could not fetch {}", url);
    }
    platform::RunOnMain([this, release, asked, alive] {
      if (*alive)
      {
        Checked(release, asked);
      }
    });
  }).detach();
}

void Updater::Checked(std::optional<update::Release> release, bool asked)
{
  state_ = State::kIdle;
  if (!release)
  {
    if (asked)
    {
      platform::Confirm(text_.Tr("Spanly couldn't check for updates"),
                        text_.Tr("Check the internet connection, or try again "
                                 "later."),
                        text_.Tr("OK"), "");
    }
    return;
  }
  settings_.set_update_checked_at(Now());
  if (!version_ || !release->version.NewerThan(*version_))
  {
    available_.reset();
    Log("updates: {} is the newest ({} here)", release->version_text, kVersion);
    if (asked)
    {
      // TRANSLATORS: {} is the version installed now, e.g. 1.2.3.
      std::string message = text_.Trf("Version {} is the newest.", kVersion);
      platform::Confirm(text_.Tr("Spanly is up to date"), message,
                        text_.Tr("OK"), "");
    }
    return;
  }
  if (!available_ || available_->version_text != release->version_text)
  {
    Log("updates: Spanly {} is available", release->version_text);
  }
  available_ = std::move(release);
  if (asked)
  {
    Offer();
    return;
  }
  offer_waiting_ = settings_.declined_update() != available_->version_text;
  if (offer_waiting_ && !busy_())
  {
    Offer();
  }
}

bool Updater::CanInstall() const
{
  return available_ && !download_.empty() &&
         available_->Find(download_) != nullptr;
}

void Updater::Offer()
{
  offer_waiting_ = false;
  if (!available_ || state_ != State::kIdle || asking_)
  {
    return;
  }
  // A copy: the message is modal, and a check may replace available_ while
  // it is open.
  const update::Release offered = *available_;
  bool here = CanInstall();
  // TRANSLATORS: {} is the new version, e.g. 1.3.0.
  std::string title = text_.Trf("Spanly {} is available", offered.version_text);
  std::string message =
      here
          // TRANSLATORS: {} is the version installed now, e.g. 1.2.3.
          ? text_.Trf(
                "You have version {}. Spanly installs the new one and opens "
                "again; devices connected to it disconnect for a moment and "
                "then reconnect by themselves.",
                kVersion)
          // TRANSLATORS: {} is the version installed now, e.g. 1.2.3.
          : text_.Trf(
                "You have version {}. Get the new one from its download "
                "page.",
                kVersion);
  asking_ = true;
  bool yes = platform::Ask(
      title, message,
      here ? text_.Tr("Install and Restart") : text_.Tr("Open Download Page"),
      text_.Tr("Not Now"));
  asking_ = false;
  if (!yes)
  {
    settings_.set_declined_update(offered.version_text);
  }
  else if (here)
  {
    Install();
  }
  else
  {
    platform::OpenLink(offered.page);
  }
}

void Updater::Install()
{
  if (!available_ || download_.empty() || state_ != State::kIdle)
  {
    return;
  }
  const update::Download* found = available_->Find(download_);
  if (!found)
  {
    return;
  }
  const update::Download d = *found;
  std::string version = available_->version_text;
  std::string page = available_->page;
  state_ = State::kDownloading;
  Log("updates: downloading {}", d.url);
  std::thread([this, d, version, page, alive = alive_] {
    std::string path;
    auto data = platform::Fetch(d.url, d.size);
    if (!data)
    {
      Log("updates: could not download {}", d.url);
    }
    else if (!update::Matches(
                 ByteView(reinterpret_cast<const uint8_t*>(data->data()),
                          data->size()),
                 d))
    {
      Log("updates: {} is not the download the update file describes", d.url);
    }
    else
    {
      path = Save(d.name, *data);
    }
    platform::RunOnMain([this, path, version, page, alive] {
      if (*alive)
      {
        Downloaded(path, version, page);
      }
    });
  }).detach();
}

void Updater::Downloaded(const std::string& path, const std::string& version,
                         const std::string& page)
{
  if (path.empty())
  {
    state_ = State::kIdle;
    ShowFailure(text_, version, page);
    return;
  }
  state_ = State::kInstalling;
  Log("updates: installing Spanly {} from {}", version, path);
  platform::InstallUpdate(
      path, [this, version, page, alive = alive_](bool cancelled) {
        if (!*alive)
        {
          return;
        }
        state_ = State::kIdle;
        if (cancelled)
        {
          Log("updates: not installed: the password was not given");
        }
        else
        {
          ShowFailure(text_, version, page);
        }
      });
}

std::vector<MenuItem> Updater::MenuItems()
{
  std::vector<MenuItem> items;
  if (!Enabled())
  {
    return items;
  }
  if (available_)
  {
    const std::string& v = available_->version_text;
    if (state_ == State::kDownloading)
    {
      // TRANSLATORS: {} is the new version, e.g. 1.3.0.
      std::string title = text_.Trf("Downloading Spanly {}…", v);
      items.push_back(MenuItem::Item(title, {}, false, false));
    }
    else if (state_ == State::kInstalling)
    {
      // TRANSLATORS: {} is the new version, e.g. 1.3.0.
      std::string title = text_.Trf("Installing Spanly {}…", v);
      items.push_back(MenuItem::Item(title, {}, false, false));
    }
    else if (CanInstall())
    {
      // TRANSLATORS: {} is the new version, e.g. 1.3.0.
      std::string title = text_.Trf("Install Spanly {}…", v);
      items.push_back(MenuItem::Item(title, [this] { Offer(); }));
    }
    else
    {
      // TRANSLATORS: {} is the new version, e.g. 1.3.0. Opens its download
      // page.
      std::string title = text_.Trf("Download Spanly {}…", v);
      items.push_back(MenuItem::Item(
          title, [page = available_->page] { platform::OpenLink(page); }));
    }
  }
  bool checking = state_ == State::kChecking;
  items.push_back(MenuItem::Item(
      checking ? text_.Tr("Checking for Updates…")
               : text_.Tr("Check for Updates…"),
      [this] { Check(true); }, false, state_ == State::kIdle));
  items.push_back(MenuItem::Item(
      text_.Tr("Check for Updates Automatically"),
      [this] { settings_.set_update_checks(!settings_.update_checks()); },
      settings_.update_checks()));
  return items;
}

}  // namespace spanly
