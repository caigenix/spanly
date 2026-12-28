// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_PLATFORM_HPP_
#define PLATFORM_PLATFORM_HPP_
// What each operating system provides to the shared core: the main thread,
// displays (and a virtual one sized to the device), screen capture, hardware
// video encoding, input injection, settings storage and permissions.
// src/platform/<os>/ implements it.

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "core/protocol/flow.hpp"
#include "core/protocol/protocol.hpp"
#include "platform/tray.hpp"

namespace spanly::platform
{

using DisplayId = uint32_t;

struct Point
{
  double x = 0;
  double y = 0;
};

struct Rect
{
  double x = 0;
  double y = 0;
  double w = 0;
  double h = 0;
  bool Contains(Point p) const
  {
    return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h;
  }
};

/// What this platform can do beyond streaming (the menu leaves out the rest).
/// kAppSound: "Automatic" sound, each app's sound where its window is.
/// kTextSize: a text size (scale) of Spanly's choosing for its displays
/// (VirtualDisplay::SetTextSize).
/// kEncoderChoice: encoding on the CPU instead of the GPU
/// (Desktop::SetCpuEncoding).
/// kNativeTouch: touches played as the system's own (Pointer::Touches), not as
/// mouse gestures (Windows).
/// kPenPressure: pen pressure and tilt reach apps (not on Linux: the desktop
/// portal has no pen).
/// kHighFrameRate: virtual displays refresh faster than 60 Hz (the Mac).
/// kExtend: a virtual display for each device (extend mode); without it every
/// device mirrors the main screen (Linux on X11).
/// kHiDpi: a virtual display is HiDPI or standard, half the pixels each way, as
/// asked for (VirtualDisplay::HiDpi); without it there is one kind, with all
/// the device's pixels (Linux).
/// kPlacement: Spanly puts virtual displays beside the main one
/// (VirtualDisplay::Place); on Linux the desktop's own settings do.
/// kReturnPointer: the cursor goes back where it was after a touch
/// (Pointer::restore_cursor; the Mac).
enum class Feature
{
  kSound,
  kMicrophone,
  kDeviceWindow,
  kTray,
  kAppSound,
  kTextSize,
  kEncoderChoice,
  kNativeTouch,
  kPenPressure,
  kHighFrameRate,
  kExtend,
  kHiDpi,
  kPlacement,
  kReturnPointer
};
bool Supports(Feature f);

// MARK: Main thread

/// Run the event loop; `start` runs on the main thread once it is up. Returns
/// when quit() is called.
int RunApp(const std::function<void()>& start);
void Quit();
void RunOnMain(std::function<void()> fn);
void RunAfter(double seconds, std::function<void()> fn);  // on the main thread

// MARK: Displays

/// The displays there are, and the cursor on them (Desktop, or a test's). Main
/// thread.
class Displays
{
 public:
  virtual ~Displays() = default;
  /// The main one; 0 where the system shares none.
  virtual DisplayId Main() = 0;
  /// The display's current mode in pixels.
  virtual std::optional<std::pair<int, int>> Pixels(DisplayId id) const = 0;
  virtual Rect Bounds(DisplayId id) const = 0;  // in points, global coordinates
  virtual std::optional<DisplayId> Named(const std::string& fragment) const = 0;
  virtual Point Cursor() const = 0;
};

/// Where a device's display goes beside the main one. kKeep: it stays where it
/// is, for the user to arrange.
enum class Placement : uint8_t
{
  kRight,
  kLeft,
  kAbove,
  kBelow,
  kKeep
};

/// What displays refresh at where nothing says otherwise, Hz.
constexpr int kStandardRefresh = 60;

/// A display that exists only while Spanly needs it, sized to the device. A
/// fixed serial number per device lets the OS remember where it was arranged.
class VirtualDisplay
{
 public:
  virtual ~VirtualDisplay() = default;
  virtual DisplayId Id() const = 0;
  virtual int DeviceW() const = 0;
  virtual int DeviceH() const = 0;
  /// Always false without Supports(Feature::kHiDpi).
  virtual bool HiDpi() const = 0;
  virtual int Refresh() const { return kStandardRefresh; }
  /// Reshape in place (the device turned), keeping its windows.
  virtual bool Resize(int device_w, int device_h) = 0;
  /// Pick the mode matching the device (the OS may choose another generated
  /// one).
  virtual void SelectMode() = 0;
  /// Move it next to the main display, beyond `others` (the other devices'
  /// displays), where Supports(Feature::kPlacement).
  virtual void Place(Placement position,
                     const std::vector<DisplayId>& others) = 0;
  /// Its text size in percent (100, 125, ...; 0: the system's own choice),
  /// where Supports(Feature::kTextSize).
  virtual void SetTextSize(int /*percent*/) {}
};

// MARK: Capture and encoding

/// A captured picture: a GPU image owned by the platform (CVPixelBuffer on
/// macOS).
struct Frame
{
  std::shared_ptr<void> image;
  int width = 0;
  int height = 0;
  Clock::time_point captured;
};

class Capture
{
 public:
  virtual ~Capture() = default;

  std::function<void(const Frame&)> on_frame;  // capture thread
  // 48 kHz 16-bit stereo PCM, audio thread; valid during the call.
  std::function<void(ByteView)> on_audio;
  /// Capture ended by itself: `by_user` when the user stopped it (macOS's
  /// screen-sharing menu), otherwise the system did (e.g. the display went
  /// away).
  std::function<void(bool by_user)> on_stop;

  /// Start capturing a display at the given size; `done` gets "" or an error
  /// (any thread).
  virtual void Start(DisplayId id, int width, int height, int fps, bool audio,
                     std::function<void(const std::string&)> done) = 0;
  /// Capture at another size without stopping.
  virtual void Resize(int width, int height) = 0;
  virtual void SetShowsCursor(bool show) = 0;
  /// Stop; `done` runs when stopped (any thread).
  virtual void Stop(std::function<void()> done) = 0;
  /// Deliver the last picture again (the OS only delivers frames when the
  /// screen changes).
  virtual void ResendLast() = 0;
};

/// As SIZE and SHARE_SIZE number them.
enum class Codec : uint32_t
{
  kH264 = 0,
  kHevc = 1
};

class Encoder
{
 public:
  /// A keyframe at least this often; most come on request.
  static constexpr int kKeyframeSeconds = 10;

  virtual ~Encoder() = default;

  /// (Annex-B access unit, keyframe, Annex-B parameter sets on keyframes (else
  /// empty), capture time). Both lie in the encoder's memory, which it uses
  /// again for the next picture: they are valid during the call.
  std::function<void(ByteView, bool, ByteView, Clock::time_point)> on_frame;
  /// Instead, where the encoder hands a picture over slice by slice: each part
  /// as soon as it's encoded (whole NAL units, keyframe, parameter sets with a
  /// keyframe's first part, capture time, part number from 0, last part).
  std::function<void(ByteView, bool, ByteView, Clock::time_point, uint8_t,
                     bool)>
      on_part;
  /// This codec can't go on after all (Windows: the pictures didn't come on a
  /// GPU with an HEVC encoder): make another encoder, in H.264. Once, on the
  /// capture thread.
  std::function<void()> on_failure;

  virtual Codec codec() const = 0;
  virtual int Width() const = 0;
  virtual int Height() const = 0;
  /// Frames of another size (while a resize settles) are scaled to the
  /// encoder's size.
  virtual void Encode(const Frame& frame) = 0;
  virtual void RequestKeyframe() = 0;
  virtual void SetBitrate(int bits_per_second) = 0;
};

// MARK: Input

/// Input from the device: touch gestures as mouse, scroll and keyboard events;
/// a pen as the system's pen where it has one; and the device's own mouse and
/// keyboard as a mouse and keyboard.
class Pointer
{
 public:
  /// TouchActive() for this long after the last touch.
  static constexpr std::chrono::milliseconds kTouchLinger{600};

  virtual ~Pointer() = default;
  DisplayId display = 0;  // positions are fractions (0-1) of this display
  // Put the cursor back where it was after a touch, where
  // Supports(Feature::kReturnPointer).
  bool restore_cursor = true;

  virtual void Touch(TouchAction action, float x, float y) = 0;
  virtual void Scroll(ScrollKind kind, ScrollPhase phase, bool last, float x,
                      float y, float dx, float dy) = 0;
  virtual void Zoom(ZoomStep step, float x, float y) = 0;
  /// Pressure and tilt where Supports(Feature::kPenPressure); elsewhere a
  /// precise mouse (the barrel button: the right button).
  virtual void Pen(const PenEvent& e) = 0;
  /// A real mouse: the cursor stays where it is put.
  virtual void Mouse(const MouseEvent& e) = 0;
  /// A wheel at (x, y): notches, dy > 0 turned away from the user, dx > 0
  /// right.
  virtual void Wheel(float x, float y, float dx, float dy) = 0;
  /// A key down or up by its USB HID usage; modifiers apply to every key,
  /// click and wheel until released.
  virtual void Key(uint16_t usage, bool pressed) = 0;
  /// Type `utf8` as it is, whatever the keyboard layout.
  virtual void Text(const std::string& utf8) = 0;
  /// Every finger as it is, where Supports(Feature::kNativeTouch).
  virtual void Touches(std::span<const Finger> /*fingers*/) {}
  /// Let go of every key, button and finger still held (the device left).
  virtual void ReleaseAll() = 0;
  /// A touch gesture is using the cursor (so the stream leaves it out of the
  /// picture). A mouse on the device doesn't: the picture shows the cursor, as
  /// on a monitor, and the device hides its own pointer.
  virtual bool TouchActive() const = 0;
};

// MARK: The desktop

class Store;

/// This computer's desktop: makes what captures, encodes and controls it, and
/// has what those share while they run (on Linux the screens the user agreed to
/// share, on Windows the choice of encoder). App has the one there is, which
/// outlives what it makes. Main thread.
class Desktop : public Displays
{
 public:
  /// `store` keeps the user's agreement to share the screen, where the system
  /// asks for one (Linux); it outlives the desktop.
  static std::unique_ptr<Desktop> Create(Store& store);

  /// `refresh`: in Hz, where Supports(Feature::kHighFrameRate) (else 60).
  virtual std::unique_ptr<VirtualDisplay> MakeDisplay(int device_w,
                                                      int device_h, int dpi,
                                                      bool hi_dpi,
                                                      uint32_t serial,
                                                      int refresh) = 0;
  virtual std::unique_ptr<Capture> MakeCapture() = 0;
  /// Hardware encoder tuned for latency, for the pictures of `display`; null
  /// if this codec/size isn't available there.
  virtual std::unique_ptr<Encoder> MakeEncoder(int width, int height, int fps,
                                               int bitrate, Codec codec,
                                               DisplayId display) = 0;
  virtual std::unique_ptr<Pointer> MakePointer() = 0;
  /// Encode on the CPU (software encoder) even where the GPU could: from the
  /// next capture started. Where Supports(Feature::kEncoderChoice).
  virtual void SetCpuEncoding(bool /*on*/) {}
};

// MARK: Sound

/// "Device Only" sound: mute the computer's own output (the captured sound
/// still reaches the device), remembering in `store` that we did; restore
/// undoes it (also after a crash, on next launch).
void MuteSpeakers(Store& store);
void RestoreSpeakers(Store& store);

/// Plays 48 kHz 16-bit PCM from the device (its own sound, or its microphone
/// into the virtual microphone device). Keeps at most ~150 ms queued so it
/// never drifts behind.
class PcmPlayer
{
 public:
  /// `device_uid`: play into that device instead of the default output. Null if
  /// unavailable.
  static std::unique_ptr<PcmPlayer> Create(int channels,
                                           const std::string& device_uid = {});
  virtual ~PcmPlayer() = default;
  virtual void Play(ByteView pcm) = 0;
};

/// An app with its frontmost window on a display.
struct App
{
  int pid = 0;
  std::string name;
};
/// "Automatic" sound: the apps whose frontmost window is on `display`.
std::vector<App> AppsOnDisplay(DisplayId display);

/// The sound of some apps, taken off the computer's speakers to be played on a
/// device instead (macOS 14.2+: a Core Audio tap that mutes them while it
/// reads). Null where unsupported (Supports(Feature::kAppSound)).
class AppSound
{
 public:
  static std::unique_ptr<AppSound> Create();
  virtual ~AppSound() = default;
  // 48 kHz 16-bit stereo PCM, on a thread of its own; valid during the call.
  std::function<void(ByteView)> on_audio;
  /// Take the sound of these apps (by process ID, with their helper processes,
  /// e.g. a browser's audio service); none: everything plays on the computer
  /// again.
  virtual void SetApps(const std::vector<int>& pids) = 0;
};

/// The "Spanly Microphone" virtual device (an audio driver installed once, with
/// admin rights).
constexpr const char* kMicrophoneUid = "com.caigenix.spanly.microphone";
bool MicrophoneInstalled();
void InstallMicrophone();  // asks for the administrator password

// MARK: The device's own screen

/// A window showing the device's screen (H.264 from the device), turning mouse
/// and keyboard input into taps, swipes and typing there. Main thread, except
/// config/frame (any thread).
class VideoWindow
{
 public:
  struct Input
  {
    std::function<void(TouchAction action, float x, float y)> pointer;
    std::function<void(float x, float y, float dx, float dy)> scroll;
    // A REMOTE_KEY payload (remote_key.hpp).
    std::function<void(ByteView key)> key;
    std::function<void()> closed;
  };
  static std::unique_ptr<VideoWindow> Create(const std::string& title,
                                             Input input);
  virtual ~VideoWindow() = default;
  virtual void Show() = 0;
  virtual void Close() = 0;
  virtual void SetVideoSize(int width, int height) = 0;
  /// Shown with the title while the device can't be controlled from here (its
  /// accessibility service is off); empty once it can.
  virtual void SetControlHint(const std::string& hint) = 0;
  // Each copies what it still needs once it returns.
  virtual void Config(ByteView annex_b) = 0;     // SPS + PPS
  virtual void ShowFrame(ByteView annex_b) = 0;  // one access unit
};

/// spanly:// links (e.g. from Shortcuts, or `spanly spanly://show-device`):
/// called with the whole URL.
void OnOpenUrl(std::function<void(const std::string&)> handler);
/// When Spanly is already running for this user, hand it `url` (a spanly://
/// link, or empty) and return true: this process then exits. Otherwise false:
/// this process is the one running.
bool HandOffToRunningApp(const std::string& url);

// MARK: Questions (the menu bar or tray icon is in tray.hpp)

/// A modal question; true for the first button.
bool Ask(const std::string& title, const std::string& message,
         const std::string& ok, const std::string& cancel);
/// A question before trusting a device (pairing): like Ask, but never yes
/// where there is no screen to ask on. Main thread. While it is open, `*close`
/// (if given) takes it back as if cancelled, from the main thread; it is empty
/// again once the question is gone. An empty `cancel` leaves one button.
bool Confirm(const std::string& title, const std::string& message,
             const std::string& ok, const std::string& cancel,
             const std::shared_ptr<std::function<void()>>& close = nullptr);
void OpenFile(const std::string& path);

// MARK: System events

struct SystemEvents
{
  std::function<void(bool awake)> display_power;  // the screens slept or woke
  // Displays added, removed or rearranged.
  std::function<void()> screens_changed;
  std::function<void()> will_quit;
};
void WatchSystem(SystemEvents events);
bool OnBattery();

/// Opening at login, for this user, and started again if it crashes (Windows:
/// the Run key, and KeepRunning; macOS: a launchd agent with KeepAlive;
/// Linux: a systemd user service with Restart=on-failure, or XDG autostart
/// without systemd). Quitting from the menu stays quit.
bool LoginItemEnabled();
void SetLoginItem(bool enabled);
/// Where nothing else restarts Spanly (Windows), every Spanly starts this way:
/// it runs Spanly as a child, again after each crash, and returns the exit
/// code once it ends otherwise. Nothing in that child, or where the system
/// restarts Spanly: Spanly then runs as usual.
std::optional<int> KeepRunning();

#ifndef _WIN32
/// Run a program and return what it printed (stdout and stderr); empty if it
/// can't start. `status`, if given, gets its exit status (-1: it couldn't
/// start, or didn't exit by itself). macOS and Linux (src/platform/posix).
std::string RunProcess(const std::string& path,
                       const std::vector<std::string>& args,
                       int* status = nullptr);
/// Start a program in a session of its own and don't wait for it: it goes on
/// after Spanly ends, whatever ends Spanly's process group (launchd, a
/// terminal). False if it couldn't start.
bool SpawnDetached(const std::string& path,
                   const std::vector<std::string>& args);
std::string HomeDirectory();
#endif

// MARK: Updates (app/updater.hpp)

constexpr int kHttpOk = 200;
/// What an https:// (or file://) URL holds, following redirects; none if it
/// couldn't be fetched, wasn't there, or is over `max_bytes`. Blocks: not on
/// the main thread.
std::optional<std::string> Fetch(const std::string& url, size_t max_bytes);
/// Open a web page in the user's browser.
void OpenLink(const std::string& url);
/// Where downloaded updates wait to be installed (made if needed).
std::string UpdateDirectory();
/// The release download that installs a new version over this copy of Spanly
/// (e.g. Spanly-mac.dmg); empty where this copy can't be updated in place (run
/// from a disk image, a .zip, a build folder): its download page is offered
/// instead.
std::string UpdateDownload();
/// Install a downloaded, checked update (UpdateDownload()'s file) and open the
/// new version: Spanly quits for it. Main thread; it may ask for the
/// administrator password. If it can't, `failed` runs on the main thread
/// (`cancelled`: the user didn't give the password) and Spanly goes on; the log
/// says why.
void InstallUpdate(const std::string& path,
                   std::function<void(bool cancelled)> failed);

// MARK: System

bool ScreenRecordingAllowed();
void RequestScreenRecording();
bool AccessibilityAllowed();
void RequestAccessibility();

/// The computer's name as the user sees it (also the Wi-Fi service name).
std::string ComputerName();
/// The user's languages for apps, most preferred first (BCP 47 tags, or the
/// locale names Linux uses).
std::vector<std::string> PreferredLanguages();
std::string LogFilePath();
/// Where settings live on Windows and Linux (macOS keeps them in the app's
/// preferences).
std::string ConfigDirectory();

/// Persistent settings (key -> value), shared with earlier versions of the app
/// where possible.
class Store
{
 public:
  /// The one there is (main makes it).
  static std::unique_ptr<Store> Create();
  virtual ~Store() = default;
  virtual std::optional<std::string> String(const std::string& key) = 0;
  virtual std::optional<Bytes> Data(const std::string& key) = 0;
  virtual std::optional<bool> Boolean(const std::string& key) = 0;
  virtual void Set(const std::string& key, const std::string& value) = 0;
  virtual void Set(const std::string& key, const Bytes& value) = 0;
  virtual void Set(const std::string& key, bool value) = 0;
  virtual void Remove(const std::string& key) = 0;
};

}  // namespace spanly::platform

#endif  // PLATFORM_PLATFORM_HPP_
