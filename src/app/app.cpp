// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/app.hpp"

#include <memory>
#include <string>
#include <utility>

#include "core/discovery/beacon.hpp"
#include "core/discovery/discovery.hpp"
#include "core/discovery/viewer_hosts.hpp"
#include "core/env.hpp"
#include "core/link/listeners.hpp"
#include "core/link/udp_video.hpp"
#include "core/link/usb.hpp"
#include "core/link/usbmux.hpp"

namespace spanly
{

namespace
{

constexpr uint16_t kPort = TcpListener::kWifiPort;

/// The most of it the beacon carries.
constexpr size_t kMaxName = 200;

/// This computer's name as devices know it: in PAIR, as the USB accessory's
/// description, and in the beacon.
std::string PairingName()
{
  // SPANLY_COMPUTER_NAME pretends to be another computer, e.g. to try a device
  // paired with two.
  return Env("SPANLY_COMPUTER_NAME")
      .value_or(platform::ComputerName())
      .substr(0, kMaxName);
}

}  // namespace

App::App(Options opts, platform::Store& store)
    : opts_(std::move(opts)),
      store_(store),
      text_(BestCatalog(platform::PreferredLanguages())),
      settings_(store),
      id_(settings_.computer_id()),
      name_(PairingName()),
      paired_(
          settings_.paired_devices(),
          [this](const std::string& s) { settings_.set_paired_devices(s); }),
      desktop_(platform::Desktop::Create(store)),
      controller_(HostParts()),
      viewer_(ViewerParts()),
      // A new version waits while a device is connected or shown.
      updater_(settings_, text_, [this] {
        return !controller_.Sessions().empty() || controller_.Sharing();
      })
{}

/// The host: devices showing this computer.
Controller::Parts App::HostParts()
{
  std::shared_ptr<UsbLink> usb;
  std::unique_ptr<UsbMux> mux;
  if (opts_.usb)
  {
    usb = UsbLink::Create(
        [this] { return settings_.device_serial().value_or(""); }, name_,
        ToHex(id_));
    mux = std::make_unique<UsbMux>();
  }
  auto wifi = std::make_unique<TcpListener>(
      kPort, [this](const std::string& id) { return paired_.SecretFor(id); },
      id_, UdpEndpoint::Open(opts_.udp));
  auto beacon = std::make_unique<Beacon>(name_, id_, kPort);
  return {
      .opts = opts_,
      .settings = settings_,
      .paired = paired_,
      .displays = *desktop_,
      .text = text_,
      .id = id_,
      .name = name_,
      .pointer = desktop_->MakePointer(),
      .usb = std::move(usb),
      .mux = std::move(mux),
      .wifi = std::move(wifi),
      .beacon = std::move(beacon),
      .streams = Streams(
          {.capture = [this] { return desktop_->MakeCapture(); },
           .encoder =
               [this](int width, int height, int fps, int bitrate,
                      platform::Codec codec, platform::DisplayId display) {
                 return desktop_->MakeEncoder(width, height, fps, bitrate,
                                              codec, display);
               },
           .on_main = platform::RunOnMain}),
      .backend = {
          .session = {.virtual_display =
                          [this](int w, int h, int dpi, bool hi_dpi,
                                 uint32_t serial, int refresh) {
                            return desktop_->MakeDisplay(w, h, dpi, hi_dpi,
                                                         serial, refresh);
                          },
                      .app_sound = platform::AppSound::Create},
          .player = platform::PcmPlayer::Create,
          .video_window = platform::VideoWindow::Create,
          .cpu_encoding = [this](bool on) { desktop_->SetCpuEncoding(on); },
          .speakers =
              [this](bool on) {
                if (on)
                {
                  platform::RestoreSpeakers(store_);
                }
                else
                {
                  platform::MuteSpeakers(store_);
                }
              }},
  };
}

/// The viewer: this computer showing another one.
Viewer::Parts App::ViewerParts()
{
  auto hosts = std::make_shared<ViewerHosts>(
      settings_.viewer_hosts(),
      [this](const std::string& s) { settings_.set_viewer_hosts(s); });
  auto discovery = std::make_unique<Discovery>(ToHex(id_), kPort);
  return {
      .id = id_,
      .name = name_,
      .settings = settings_,
      .text = text_,
      .hosts = std::move(hosts),
      .discovery = std::move(discovery),
      .backend = {.window = platform::ViewerWindow::Create,
                  .player =
                      [](int channels) {
                        return platform::PcmPlayer::Create(channels);
                      }},
  };
}

void App::Start()
{
  controller_.Start();
  platform::OnOpenUrl(
      [this](const std::string& url) { controller_.OpenUrl(url); });
  if (opts_.url)
  {
    controller_.OpenUrl(*opts_.url);
  }
  viewer_.Start();
  updater_.Start();
  menu_ = std::make_unique<Menu>(opts_, settings_, controller_, updater_,
                                 viewer_, text_, platform::Tray::Create);
  menu_->OnboardIfNeeded();
}

}  // namespace spanly
