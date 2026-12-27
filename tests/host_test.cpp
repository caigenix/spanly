// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The host put together as App does (src/app/app.cpp), with the test's own
// store, display, capture, encoder and pointer: a paired device connects over
// Wi-Fi, gets a display and its picture, controls the computer, and leaves.
// Run under ThreadSanitizer in CI.
#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/host/controller.hpp"
#include "core/link/tcp_client.hpp"
#include "tests/bytes.hpp"
#include "tests/fake_platform.hpp"
#include "tests/udp_endpoint.hpp"

namespace spanly
{
namespace
{

using std::chrono_literals::operator""s;

Bytes Filled(size_t n, uint8_t value)
{
  Bytes b(n, value);  // not {n, value}: that would be two bytes
  return b;
}
Bytes HostId()
{
  return Filled(16, 0x22);
}
Bytes DeviceId()
{
  return Filled(16, 0x11);
}

/// Settings kept in memory.
class MemoryStore : public platform::Store
{
 public:
  std::optional<std::string> String(const std::string& key) override
  {
    return Find(strings_, key);
  }
  std::optional<Bytes> Data(const std::string& key) override
  {
    return Find(data_, key);
  }
  std::optional<bool> Boolean(const std::string& key) override
  {
    return Find(booleans_, key);
  }
  void Set(const std::string& key, const std::string& value) override
  {
    strings_[key] = value;
  }
  void Set(const std::string& key, const Bytes& value) override
  {
    data_[key] = value;
  }
  void Set(const std::string& key, bool value) override
  {
    booleans_[key] = value;
  }
  void Remove(const std::string& key) override
  {
    strings_.erase(key);
    data_.erase(key);
    booleans_.erase(key);
  }

 private:
  template <class T>
  static std::optional<T> Find(const std::map<std::string, T>& in,
                               const std::string& key)
  {
    auto it = in.find(key);
    return it == in.end() ? std::nullopt : std::optional(it->second);
  }

  std::map<std::string, std::string> strings_;
  std::map<std::string, Bytes> data_;
  std::map<std::string, bool> booleans_;
};

/// What the host made of the system it was given. Main thread.
struct Made
{
  int displays = 0;  // there now
  int displays_ever = 0;
  int display_w = 0;
  int display_h = 0;
  bool speakers = true;   // the computer's own sound is on
  bool on_cpu = false;    // the menu chose the CPU to encode
  uint32_t captured = 0;  // the display being captured, 0: none
  std::vector<std::pair<uint32_t, float>> touches;  // display, x
};

constexpr platform::DisplayId kVirtual = 7;

/// One 2560x1440 display.
class FakeDisplays : public platform::Displays
{
 public:
  platform::DisplayId Main() override { return 1; }
  std::optional<std::pair<int, int>> Pixels(
      platform::DisplayId /*id*/) const override
  {
    return std::pair{2560, 1440};
  }
  platform::Rect Bounds(platform::DisplayId /*id*/) const override
  {
    return {.x = 0, .y = 0, .w = 2560, .h = 1440};
  }
  std::optional<platform::DisplayId> Named(
      const std::string& /*fragment*/) const override
  {
    return std::nullopt;
  }
  platform::Point Cursor() const override { return {}; }
};

class FakeDisplay : public platform::VirtualDisplay
{
 public:
  FakeDisplay(Made& made, int w, int h) : made_(made), w_(w), h_(h)
  {
    ++made_.displays;
    ++made_.displays_ever;
    made_.display_w = w;
    made_.display_h = h;
  }
  FakeDisplay(const FakeDisplay&) = delete;
  FakeDisplay& operator=(const FakeDisplay&) = delete;
  ~FakeDisplay() override { --made_.displays; }
  platform::DisplayId Id() const override { return kVirtual; }
  int DeviceW() const override { return w_; }
  int DeviceH() const override { return h_; }
  bool HiDpi() const override { return false; }
  bool Resize(int device_w, int device_h) override
  {
    w_ = device_w;
    h_ = device_h;
    made_.display_w = w_;
    made_.display_h = h_;
    return true;
  }
  void SelectMode() override {}
  void Place(platform::Placement /*position*/,
             const std::vector<platform::DisplayId>& /*others*/) override
  {}

 private:
  Made& made_;
  int w_;
  int h_;
};

/// A still screen: a picture only when asked for the last one.
class FakeCapture : public platform::Capture
{
 public:
  explicit FakeCapture(Made& made) : made_(made) {}
  void Start(platform::DisplayId id, int width, int height, int /*fps*/,
             bool /*audio*/,
             std::function<void(const std::string&)> done) override
  {
    made_.captured = id;
    Resize(width, height);
    done("");
  }
  void Resize(int width, int height) override
  {
    width_ = width;
    height_ = height;
  }
  void SetShowsCursor(bool /*show*/) override {}
  void Stop(std::function<void()> done) override
  {
    made_.captured = 0;
    done();
  }
  void ResendLast() override
  {
    on_frame(platform::Frame{.image = nullptr,
                             .width = width_,
                             .height = height_,
                             .captured = Clock::now()});
  }

 private:
  Made& made_;
  int width_ = 0;
  int height_ = 0;
};

/// Every picture a keyframe.
class FakeEncoder : public platform::Encoder
{
 public:
  FakeEncoder(int width, int height) : width_(width), height_(height) {}
  platform::Codec codec() const override { return platform::Codec::kH264; }
  int Width() const override { return width_; }
  int Height() const override { return height_; }
  void Encode(const platform::Frame& frame) override
  {
    on_frame(Bytes{0, 0, 1, 0x65}, true, Bytes{0, 0, 1, 0x67}, frame.captured);
  }
  void RequestKeyframe() override {}
  void SetBitrate(int /*bits_per_second*/) override {}

 private:
  int width_;
  int height_;
};

class FakePointer : public platform::Pointer
{
 public:
  explicit FakePointer(Made& made) : made_(made) {}
  void Touch(TouchAction /*action*/, float x, float /*y*/) override
  {
    made_.touches.emplace_back(display, x);
  }
  void Scroll(ScrollKind /*kind*/, ScrollPhase /*phase*/, bool /*last*/,
              float /*x*/, float /*y*/, float /*dx*/, float /*dy*/) override
  {}
  void Zoom(ZoomStep /*step*/, float /*x*/, float /*y*/) override {}
  void Pen(const PenEvent& /*e*/) override {}
  void Mouse(const MouseEvent& /*e*/) override {}
  void Wheel(float /*x*/, float /*y*/, float /*dx*/, float /*dy*/) override {}
  void Key(uint16_t /*usage*/, bool /*pressed*/) override {}
  void Text(const std::string& /*utf8*/) override {}
  void ReleaseAll() override {}
  bool TouchActive() const override { return false; }

 private:
  Made& made_;
};

/// The host on a free port, with everything it works with the test's.
class HostTest : public ::testing::Test
{
 protected:
  HostTest()
  {
    opts_.linger_seconds = 0;
    secret_ = paired_.Pair(ToHex(DeviceId()), "Tablet", "", true);
    auto pointer = std::make_unique<FakePointer>(made_);
    pointer_ = pointer.get();
    auto wifi = std::make_unique<TcpListener>(
        port_, [this](const std::string& id) { return paired_.SecretFor(id); },
        HostId(), TestUdp());
    auto beacon = std::make_unique<Beacon>("Studio", HostId(), port_);
    controller_ = std::make_unique<Controller>(Controller::Parts{
        .opts = opts_,
        .settings = settings_,
        .paired = paired_,
        .displays = displays_,
        .text = Language(),
        .id = HostId(),
        .name = "Studio",
        .pointer = std::move(pointer),
        .usb = nullptr,
        .mux = nullptr,
        .wifi = std::move(wifi),
        .beacon = std::move(beacon),
        .streams = Streams(
            {.capture = [this] { return std::make_unique<FakeCapture>(made_); },
             .encoder =
                 [](int width, int height, int /*fps*/, int /*bitrate*/,
                    platform::Codec /*codec*/,
                    platform::DisplayId /*display*/) {
                   return std::make_unique<FakeEncoder>(width, height);
                 },
             .on_main = platform::RunOnMain}),
        .backend = {
            .session = {.virtual_display =
                            [this](int w, int h, int /*dpi*/, bool /*hi_dpi*/,
                                   uint32_t /*serial*/, int /*refresh*/) {
                              return std::make_unique<FakeDisplay>(made_, w, h);
                            },
                        .app_sound = [] { return nullptr; }},
            .player = [](int /*channels*/,
                         const std::string& /*uid*/) { return nullptr; },
            .video_window =
                [](const std::string& /*title*/,
                   const platform::VideoWindow::Input& /*input*/) {
                  return nullptr;
                },
            .cpu_encoding = [this](bool on) { made_.on_cpu = on; },
            .speakers = [this](bool on) { made_.speakers = on; }},
    });
  }

  void TearDown() override
  {
    if (device_)
    {
      device_->Close("test over");
    }
    // The host lets go of a device that left; then nothing waits for it.
    EXPECT_TRUE(fake::RunMainUntil(
        [this] { return controller_->Sessions().empty(); }, 10s));
    controller_.reset();
    fake::ClearMain();
  }

  /// The paired device connects and says HELLO.
  void Join()
  {
    net::Socket s = net::ConnectLoopback(port_);
    if (!s.Valid())
    {
      GTEST_SKIP() << "no port to listen on";
    }
    device_ = std::make_shared<ViewerLink>(
        std::move(s), DeviceId(), [this](const std::string& id) {
          return id == ToHex(HostId()) ? std::optional(secret_) : std::nullopt;
        });
    device_->on_message = [this](const Message& m) {
      std::scoped_lock l(got_m_);
      got_.push_back(Keep(m));
    };
    ASSERT_TRUE(device_->Handshake());
    device_->Start();
    SayHello(2560, 1440);
  }

  /// HELLO, also when the device turned.
  void SayHello(int width, int height)
  {
    Hello h;
    h.w = width;
    h.h = height;
    h.dpi = 109;
    h.caps = 4 | 8 | kCanDisplayOptions;  // IDENTITY and MODE too
    h.id = ToHex(DeviceId());
    h.name = "Tablet";
    device_->Send(Msg::kHello, h.Encode());
  }

  /// The first message of this type the device got; waits for it.
  std::optional<KeptMessage> Next(Msg type)
  {
    auto find = [&]() -> std::optional<KeptMessage> {
      std::scoped_lock l(got_m_);
      auto it = std::ranges::find(got_, type, &KeptMessage::type);
      return it == got_.end() ? std::nullopt : std::optional(*it);
    };
    fake::RunMainUntil([&] { return find().has_value(); }, 10s);
    return find();
  }

  // Any free port: taken by a listener of our own, then given to the host's.
  const uint16_t port_ = net::LocalPort(net::ListenTcp(0, true));
  MemoryStore store_;
  Settings settings_{store_};
  Options opts_;
  PairedDevices paired_{
      "", [this](const std::string& s) { settings_.set_paired_devices(s); }};
  Bytes secret_;
  Made made_;
  FakeDisplays displays_;
  FakePointer* pointer_ = nullptr;  // the controller's
  std::unique_ptr<Controller> controller_;
  std::mutex got_m_;
  std::vector<KeptMessage> got_;  // guarded by got_m_
  // Last, so it goes first: its reader thread fills got_ until it ends.
  std::shared_ptr<ViewerLink> device_;
};

TEST_F(HostTest, APairedDeviceGetsADisplayOfItsOwnAndItsPicture)
{
  controller_->Start();
  Join();
  if (IsSkipped())
  {
    return;
  }
  auto identity = Next(Msg::kIdentity);
  ASSERT_TRUE(identity.has_value());
  Bytes expected = HostId();
  const std::string name = "Studio";
  expected.insert(expected.end(), name.begin(), name.end());
  EXPECT_EQ(identity->payload, expected);
  ASSERT_TRUE(Next(Msg::kMode).has_value());

  auto size = Next(Msg::kSize);
  ASSERT_TRUE(size.has_value());
  EXPECT_EQ(U32At(size->payload, 0), 1280U);  // Wi-Fi: scaled down
  EXPECT_EQ(U32At(size->payload, 4), 720U);
  EXPECT_EQ(made_.displays, 1);
  EXPECT_EQ(made_.display_w, 2560);
  EXPECT_EQ(made_.display_h, 1440);
  EXPECT_EQ(made_.captured, kVirtual);

  ASSERT_TRUE(Next(Msg::kConfig).has_value());
  auto frame = Next(Msg::kFrame);
  ASSERT_TRUE(frame.has_value());
  EXPECT_EQ(frame->payload[0], 1);  // a keyframe
  ASSERT_EQ(controller_->Sessions().size(), 1U);
  EXPECT_EQ(controller_->Sessions().front()->Name(), "Tablet");
}

TEST_F(HostTest, ATouchGoesToTheDisplayOfTheDeviceItCameFrom)
{
  controller_->Start();
  Join();
  if (IsSkipped())
  {
    return;
  }
  ASSERT_TRUE(Next(Msg::kSize).has_value());
  Bytes touch{0};
  for (float f : {0.25F, 0.5F})
  {
    uint32_t bits = 0;
    std::memcpy(&bits, &f, sizeof bits);
    PutU32(touch, bits);
  }
  device_->Send(Msg::kTouch, touch);
  ASSERT_TRUE(
      fake::RunMainUntil([this] { return !made_.touches.empty(); }, 10s));
  EXPECT_EQ(made_.touches.front(), (std::pair{kVirtual, 0.25F}));
}

TEST_F(HostTest, TheDeviceChoosesItsMode)
{
  controller_->Start();
  Join();
  if (IsSkipped())
  {
    return;
  }
  ASSERT_TRUE(Next(Msg::kSize).has_value());
  const std::string id = ToHex(DeviceId());
  ASSERT_EQ(settings_.ModeFor(id), Mode::kExtend);
  device_->Send(Msg::kSetMode, Bytes{2});  // there is no such mode
  device_->Send(Msg::kSetMode, Bytes{1});
  EXPECT_TRUE(fake::RunMainUntil(
      [&] { return settings_.ModeFor(id) == Mode::kMirror; }, 10s));
}

TEST_F(HostTest, ADeviceThatTurnsKeepsItsDisplayWhateverItsResolution)
{
  for (Quality q : {Quality::kAuto, Quality::kRetina})
  {
    settings_.SetQualityFor(ToHex(DeviceId()), q);
    if (!device_)
    {
      controller_->Start();
      Join();
      if (IsSkipped())
      {
        return;
      }
      ASSERT_TRUE(Next(Msg::kFrame).has_value());
    }
    const int w = made_.display_w;
    const int h = made_.display_h;
    SayHello(h, w);
    EXPECT_TRUE(fake::RunMainUntil([&] { return made_.display_w == h; }, 10s));
    EXPECT_EQ(made_.display_h, w);
    EXPECT_EQ(made_.displays_ever, 1);
  }
}

TEST_F(HostTest, TheLightestResolutionIsAutomaticWhereThereIsNone)
{
  const std::string id = ToHex(DeviceId());
  settings_.SetQualityFor(id, Quality::kRetina);
  controller_->Start();
  Join();
  if (IsSkipped())
  {
    return;
  }
  ASSERT_TRUE(Next(Msg::kFrame).has_value());
  device_->Send(Msg::kSetDisplayOptions,
                Bytes{std::to_underlying(Quality::kStandard), 0, 0, 0});
  // The device hears what it got.
  auto told = [this] {
    std::scoped_lock l(got_m_);
    return std::ranges::any_of(got_, [](const KeptMessage& m) {
      return m.type == Msg::kDisplayOptions &&
             m.payload[0] == std::to_underlying(Quality::kAuto);
    });
  };
  EXPECT_TRUE(fake::RunMainUntil(told, 10s));
  EXPECT_EQ(settings_.QualityFor(id), Quality::kAuto);
  EXPECT_EQ(settings_.quality(), Quality::kAuto);
}

TEST_F(HostTest, ADeviceThatLeavesTakesItsDisplayWithIt)
{
  controller_->Start();
  Join();
  if (IsSkipped())
  {
    return;
  }
  ASSERT_TRUE(Next(Msg::kSize).has_value());
  device_->Close("left");
  EXPECT_TRUE(fake::RunMainUntil(
      [this] { return controller_->Sessions().empty(); }, 10s));
  EXPECT_EQ(made_.displays, 0);
  EXPECT_EQ(made_.captured, 0U);
}

TEST_F(HostTest, UsesTheSettingsItIsGiven)
{
  settings_.set_restore_cursor(false);
  controller_->Start();
  EXPECT_FALSE(pointer_->restore_cursor);
  opts_.restore_cursor = true;  // the command line comes first
  controller_->ApplySettings(false);
  EXPECT_TRUE(pointer_->restore_cursor);
}

TEST_F(HostTest, HandsOverTheChoiceOfEncoder)
{
  settings_.set_cpu_encoding(true);
  controller_->Start();
  EXPECT_TRUE(made_.on_cpu);  // as chosen before
  controller_->SetCpuEncoding(false);
  EXPECT_FALSE(made_.on_cpu);
  EXPECT_FALSE(settings_.cpu_encoding());
}

TEST_F(HostTest, TheComputerIsSilentOnlyWhileADevicePlaysItsSound)
{
  settings_.set_sound(Sound::kDevice);
  controller_->Start();
  controller_->UpdateSpeakers();
  EXPECT_TRUE(made_.speakers);  // no device streams yet
  Join();
  if (IsSkipped())
  {
    return;
  }
  ASSERT_TRUE(Next(Msg::kFrame).has_value());
  EXPECT_FALSE(made_.speakers);
  device_->Close("left");
  EXPECT_TRUE(fake::RunMainUntil(
      [this] { return controller_->Sessions().empty(); }, 10s));
  EXPECT_TRUE(made_.speakers);
}

TEST(SettingsTest, KeepsWhatIsSetInItsStore)
{
  MemoryStore store;
  Settings settings(store);
  EXPECT_FALSE(settings.onboarded());
  EXPECT_TRUE(settings.viewer_full_screen());
  EXPECT_EQ(settings.viewer_hosts(), "");
  settings.set_onboarded(true);
  settings.set_viewer_full_screen(false);
  settings.set_viewer_hosts("a host");
  Settings again(store);
  EXPECT_TRUE(again.onboarded());
  EXPECT_FALSE(again.viewer_full_screen());
  EXPECT_EQ(again.viewer_hosts(), "a host");
  EXPECT_EQ(again.computer_id(), settings.computer_id());  // made once
}

TEST(SettingsTest, KeepsChoicesAsTheirWords)
{
  MemoryStore store;
  Settings settings(store);
  EXPECT_EQ(settings.position(), platform::Placement::kRight);
  EXPECT_EQ(settings.sound(), Sound::kMac);
  settings.set_position(platform::Placement::kAbove);
  settings.set_sound(Sound::kDevice);
  settings.set_mode(Mode::kMirror);
  settings.SetQualityFor("tablet", Quality::kRetina);
  // As every version has written them.
  EXPECT_EQ(store.String("position"), "above");
  EXPECT_EQ(store.String("sound"), "device");
  EXPECT_EQ(store.String("mode"), "mirror");
  EXPECT_EQ(store.String("quality.tablet"), "retina");
  Settings again(store);
  EXPECT_EQ(again.position(), platform::Placement::kAbove);
  EXPECT_EQ(again.sound(), Sound::kDevice);
  EXPECT_EQ(again.ModeFor("tablet"), Mode::kMirror);  // the one last chosen
  EXPECT_EQ(again.QualityFor("tablet"), Quality::kRetina);
  EXPECT_EQ(again.QualityFor("phone"), Quality::kAuto);
}

TEST(SettingsTest, AWordItDoesntKnowCountsAsNoChoice)
{
  MemoryStore store;
  store.Set("position", std::string("rihgt"));
  store.Set("mode.tablet", std::string("cube"));
  store.Set("mode", std::string("mirror"));
  store.Set("sound", std::string(""));
  store.Set("audio", true);  // an earlier version's setting
  Settings settings(store);
  EXPECT_EQ(settings.position(), platform::Placement::kRight);
  EXPECT_EQ(settings.ModeFor("tablet"), Mode::kMirror);
  EXPECT_EQ(settings.sound(), Sound::kBoth);
}

}  // namespace
}  // namespace spanly
