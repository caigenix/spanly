<p align="center"><img src="assets/mac-icon-1024.png" width="160" alt=""></p>

# Spanly

Use an Android tablet or phone, an iPad or iPhone, or another computer as a second display for
your computer, over a USB cable or Wi-Fi, with touch, pen, mouse and keyboard. One C++ app for
**macOS**, **Windows** and **Linux**; the device needs the **Spanly** app (Android, or iPad and
iPhone), and another computer just Spanly itself.

- **Real extended display**: a virtual display sized to the device (Retina on the Mac), or mirror
  the main screen. Turn the device and the display turns with it, keeping its windows.
- **Fast, wired**: hardware video encoding on the computer and hardware decoding on the device,
  over raw USB (Android Open Accessory mode), with the bitrate adapting to the connection.
- **Wi-Fi too**: pair once, then connect wirelessly (encrypted, AES-256-GCM). As with Bluetooth,
  both sides agree the first time (on the cable, or by comparing a 6-digit code over Wi-Fi) and
  then remember each other; each device has its own key, and can be forgotten on its own. With the
  cable in, the device keeps Wi-Fi ready and carries on over it the moment you unplug. No router?
  Join the device's hotspot: Spanly finds it by itself.
- **Touch like a tablet**: swipe to scroll with momentum, tap to click, hold-and-move to drag, hold
  or two-finger tap to right-click, pinch to zoom. On Windows, touches can instead be real Windows
  touches (*Touch Input › Windows Touch*): its own pinch, edge swipes and touch keyboard.
- **Pen**: pressure, tilt, the barrel button and the eraser, as a real pen on the Mac (tablet
  events) and on Windows (Windows Ink); a precise mouse on Linux. A hand resting on the screen
  while drawing clicks nothing (palm rejection).
- **Its own mouse and keyboard**: a keyboard cover, Bluetooth keyboard or mouse, or a Chromebook's
  touchpad work as the computer's own; the device's on-screen keyboard types on the computer too.
- **iPad and iPhone**: on the cable (through Apple's USB service, as Finder or the Apple Devices
  app use it) or over Wi-Fi, with Apple Pencil.
- **Another computer as the screen**: *Show Another Computer's Screen* in the menu shows this
  computer's extended or mirrored desktop in a window there, full screen, controlled with that
  computer's mouse and keyboard (Control+Alt+Shift+F leaves full screen; Control+Option+Shift+F on
  a Mac).
- **From anywhere**: a paired device can connect by address, over a VPN such as Tailscale or a
  port forwarded to the computer, not only on the same Wi-Fi.
- **Frame rate**: Automatic (60, 30 on battery) or 30, 60, 90 or 120 frames a second, per device,
  up to what its screen shows (above 60 on the Mac).
- **In your language**: English, Chinese (Simplified and Traditional), French, German, Italian,
  Japanese, Korean, Portuguese, Russian and Spanish.
- **Two devices at once**: one on USB and one on Wi-Fi (or both on Wi-Fi), each with its own display.
- **Extend or mirror, per device**: choose in the computer's menu or on the device itself (its ⋮
  button); each device remembers its own.
- **Android to Android**: a phone or tablet can share its own screen with another one running
  Spanly ("Share this screen" in the app), over a USB-C cable or Wi-Fi, and be controlled from
  there. That is mirroring only: Android doesn't let an app give other apps a second screen.
- **Several computers**: a device remembers every computer it was plugged into, shows which one it
  is connected to, lets you pick when more than one is around, and asks before another computer on
  the cable takes it over.
- **Sound, microphone, and the other way round**: the computer's sound on the device (or the device
  only, or **Automatic**: each app's sound where its window is), the device's microphone as a
  microphone on the computer, and the device's own screen in a
  window on the computer, controlled with mouse and keyboard.
- **One at a time**: starting Spanly again, or opening a `spanly://show-tablet` /
  `spanly://hide-tablet` link, goes to the copy already running.

| | macOS 14+ | Windows 10/11 (beta) | Linux (beta) |
|---|---|---|---|
| Extend (virtual display) | built in | [Virtual Display Driver](https://github.com/VirtualDrivers/Virtual-Display-Driver) | GNOME 46+ / KDE Plasma 6, on Wayland |
| Mirror (the main screen) | ✓ | ✓ | Wayland: GNOME, KDE Plasma; X11: any desktop |
| USB, Wi-Fi | ✓ | ✓ (USB: WinUSB driver, see below) | ✓ |
| Menu | menu bar | tray icon | tray icon (KDE, Cinnamon, Xfce, MATE, LXQt; GNOME with the AppIndicator extension) |
| Sound on the device, Device Only | ✓ | ✓ | ✓ (PipeWire or PulseAudio) |
| Automatic sound (each app's sound where its window is) | macOS 14.2+ | not yet | not yet |
| Device as microphone | Spanly Microphone (installed from the menu) | only with [VB-Audio Virtual Cable](https://vb-audio.com/Cable/), installed by you | Spanly Microphone (PipeWire, nothing to install) |
| Device's screen in a window | ✓ | ✓ | ✓ |
| Pen pressure and tilt | ✓ | ✓ (Windows 10 1809+) | as a mouse (neither the portal nor X11's XTEST has a pen) |
| Touches as the system's own | no (macOS has no touch) | *Touch Input › Windows Touch* | not yet |
| Frame rates above 60 | up to 120 | 60 (the virtual monitor's rate) | 60 |
| iPad and iPhone on the cable | built in | with Apple's Apple Devices app (Microsoft Store) or iTunes | the `usbmuxd` package |
| Video to the device | HEVC or H.264, hardware | HEVC (hardware) or H.264 (hardware, or software with *Encoder › Processor*) | HEVC (VA-API, NVENC) or H.264 |
| Show another computer's screen | ✓ (H.264, HEVC) | ✓ (H.264) | ✓ (H.264) |
| `spanly://` links | ✓ | ✓ | ✓ |
| Opens at login, again after a crash | launchd agent | login entry; Spanly starts itself again | systemd user service (autostart entry without systemd: login only) |
| Processors | Apple silicon and Intel (one app) | x64; ARM64 [experimental](#arm-pcs-experimental) | x86_64; aarch64 [experimental](#arm-pcs-experimental) |

**Always running.** Spanly opens when you log in (*Open at Login* in its menu, on unless you turn
it off) and is opened again a few seconds after a crash; *Quit* in its menu, or logging out, stops it
until the next login. It runs as your own program, not as a system service: those can't reach
your screen, so Spanly can't run before you log in.

**Updates.** Once a day Spanly looks for a new version (*Check for Updates Automatically* in its
menu, on unless you turn it off; *Check for Updates…* looks at once). It asks before installing one,
and holds the question back while a device is connected. Then it downloads the new version, checks
that it is the release's own ([update signing](#update-signing)), installs it over itself and opens
again; connected devices reconnect by themselves. On the Mac the new version keeps the permissions
and the login item, and an administrator password is needed only if you can't change the folder
Spanly is in. Windows asks to let the setup make changes. On Linux the `.deb` and `.rpm` ask for
your password (through polkit), and the `.tar.gz` install (`install-linux.sh`) needs none. A copy
that can't be updated in place (opened from the disk image, the `.zip`, a build) opens the
download page instead.

### ARM PCs (experimental)

Windows on ARM (Snapdragon PCs) and 64-bit ARM Linux have their own downloads:
`spanly-windows-arm64-setup.exe` (also `.msi`, `.zip`) and `spanly-linux-aarch64.deb` (also
`.rpm`, `.tar.gz`). They are **experimental**: built by every release, but not yet tried on real
hardware by the developers. Windows on ARM builds aren't tested automatically either: they are
compiled on an x64 machine, which can't run them. Expect problems, and please report what works
and what doesn't in [Issues](../../issues). The x64 Windows setup refuses ARM PCs: its drivers can't
run there. Macs with Apple silicon are fully supported.

## Mac

Download `Spanly-mac.dmg` from [Releases](../../releases), open it and drag **Spanly** onto
Applications, or build and install it yourself ([Build](#build); quit Spanly first if it is running):

```sh
cmake --workflow macos-release && cmake --install out/build/macos-release --prefix ~/Applications
```

To remove it, quit it and move it to the Trash; if you installed the *Spanly Microphone* from its
menu, `sudo rm -rf /Library/Audio/Plug-Ins/HAL/SpanlyMicrophone.driver && sudo killall coreaudiod`
removes that too.

Spanly lives in the menu bar and opens at login. On first launch it
asks for **Screen Recording** (to show your screen on the device) and **Accessibility** (to turn
touches into clicks). Then connect the device: the Mac asks whether to use it as a second screen,
the device whether to open Spanly for the USB accessory (tick **Always**), and Spanly on the device
whether to connect to this Mac. That pairs them: neither asks again. With Sound set to
**Automatic**, macOS also asks once to let Spanly record other apps' sound (*System Audio Recording
Only*); if that is turned off, every app's sound stays on the Mac.

The menu says the device's own name where *device* is written below: the one connected (the first,
with two), else the one chosen last.

| Menu | |
|---|---|
| Show *device*'s Screen on Computer | the device's own screen in a window (Esc = Back); to control it from here, tap **Agree** when the device asks and turn on **Spanly: remote control** in its Accessibility settings (it asks each time its screen is shown while that's off) |
| Device | which connected Android device to use (only that device is ever touched) |
| Mode | extend or mirror, for each connected device (a device can also choose on its own screen); with none connected, the mode new devices start in |
| Resolution, Position | Automatic, Retina or Standard; where the display sits (a computer showing this one gets its own screen's size) |
| Frame Rate | Automatic (60, 30 on battery), 30, 60, 90 or 120, for each device, up to its screen's rate |
| Touch Input (Windows) | Windows Touch (touches as Windows' own) or Mouse Gestures (scrolling with momentum, as on the Mac) |
| Allow Wi-Fi Connection | on by default |
| Paired Devices | the devices paired with this computer, each with *Forget This Device…*; *Pair a Device over Wi-Fi…* (with no cable: both screens show a code to compare); *Forget All Devices…* |
| Show Another Computer's Screen | this computer as the screen of another one running Spanly: the computers around, *Pair with …*, *Connect by Address…*, *Full Screen* |
| Sound | Computer Only, Computer and *device*, *device* Only (mutes the computer while connected), or Automatic: each app's sound plays where its frontmost window is, on the Mac or on the device (by app, not by tab: a browser's sound follows its front window; when mirroring, both play everything) |
| Use *device* as Microphone | the device's mic as **Spanly Microphone** (*Install Spanly Microphone…* adds a small audio driver the first time) |
| Return Pointer After Touch, Open at Login, Show Log, Quit | |

The log is at `~/Library/Logs/Spanly.log`. `open spanly://show-tablet` and
`open spanly://hide-tablet` work from Shortcuts. Tip: in System Settings → Desktop & Dock, set
*Click wallpaper to reveal desktop* to *Only in Stage Manager*, or a tap on an empty part of the
device's screen hides your windows; turn off *Displays have separate Spaces* to let a window span both
screens.

## Windows (beta)

1. **Install** with `spanly-windows-x86_64-setup.exe` from the releases page (or the `.msi` on
   its own, e.g. for `msiexec /i spanly-windows-x86_64.msi /qn`). It installs Spanly for all users
   with a Start menu entry, and the USB driver the cable needs (Microsoft's WinUSB, for the device
   in USB accessory mode). Uninstall from Settings › Apps; that removes the driver too. The `.zip`
   has just the program, to run without installing. On an ARM PC, use the `spanly-windows-arm64`
   downloads instead ([experimental](#arm-pcs-experimental)).
2. **Connecting with the cable**: turn on **USB debugging** on the device (Settings › Developer
   options): Windows only lets Spanly reach a device in its normal mode through that, to switch
   it to accessory mode. The first USB session also pairs the device (or pair it over Wi-Fi from
   *Paired Devices*); Wi-Fi works after that.
   Windows installs only signed drivers, so for unsigned releases the installer signs the driver
   package on the PC itself, as [Zadig](https://zadig.akeo.ie) does: a certificate made there
   ("Spanly USB driver (this PC only)") signs it and is trusted by that PC, and its private key
   is deleted at once, so it can't sign anything else. Uninstalling removes both. (With just the
   `.zip`, use Zadig to install **WinUSB** for the "Spanly" device's interface 0.)
3. **Extend** uses a virtual monitor: the installer adds the signed
   [Virtual Display Driver](https://github.com/VirtualDrivers/Virtual-Display-Driver), and Spanly
   sets it to the device's resolution while the device extends the desktop. **Mirror** needs
   nothing extra.
4. **Video**: HEVC when the device decodes it in hardware and the graphics card that drives the
   display encodes it (NVIDIA, AMD and Intel cards from about 2016 on do), else H.264. With
   *Encoder › Processor (CPU)* it is always H.264 (Windows' software encoder has no HEVC). The
   menu shows which one each device gets.
5. **Device as microphone** isn't offered by Spanly on Windows (it would need an audio driver of
   its own, signed by Microsoft). If you install the
   [VB-Audio Virtual Cable](https://vb-audio.com/Cable/) yourself, the menu shows *Use … as
   Microphone*; then pick **CABLE Output** as the microphone in your apps.
6. The settings are in the tray icon's menu (and `%APPDATA%\Spanly\settings`). Spanly registers
   `spanly://` links for your user the first time it runs.

## Linux (beta)

- **Wayland** (GNOME, KDE Plasma): needs the xdg-desktop-portal **RemoteDesktop** and **ScreenCast**
  portals. The desktop asks once to allow the screen and input; Spanly remembers the answer. Extend
  mode needs virtual monitors (GNOME 46+, KDE Plasma 6); otherwise use Mirror.
- **X11** (Cinnamon, Xfce, MATE, i3 and the like, and GNOME or KDE Plasma on X11): Spanly mirrors the
  main monitor (the primary one, as set in the display settings), capturing it with GStreamer's
  `ximagesrc` and sending input through XTEST. X11 has no virtual monitors, so there is no Extend
  mode, and the menu leaves out Mode and Position. Nothing asks first: on X11 any app may read the
  screen and send input.

**Ubuntu 24.04 or later**: download `spanly-linux-x86_64.deb` from the releases page and install it
with apt, which brings what it needs (GStreamer plugins, PipeWire tools, and x264 for computers
without a hardware encoder), the app menu entry and `spanly://` links, and the udev rule for USB:

```sh
sudo apt install ./spanly-linux-x86_64.deb       # sudo apt remove spanly to remove it
```

**Fedora 40 or later**: download `spanly-linux-x86_64.rpm` and install it with dnf, which brings the
same things by Fedora's names (OpenH264 instead of x264, which Fedora doesn't have):

```sh
sudo dnf install ./spanly-linux-x86_64.rpm       # sudo dnf remove spanly to remove it
```

**Other distributions**: unpack `spanly-linux-x86_64.tar.gz`, install the same things (Ubuntu's names
below), and run its `install-linux.sh` (for this user: `~/.local/bin`, menu entry, `spanly://` links,
udev rule; `install-linux.sh --uninstall` removes it again):

```sh
sudo apt install gstreamer1.0-pipewire gstreamer1.0-plugins-good gstreamer1.0-plugins-bad \
  gstreamer1.0-gtk3 gstreamer1.0-libav pipewire-bin gstreamer1.0-plugins-ugly gstreamer1.0-vaapi
./install-linux.sh
```

The video is HEVC when the device can decode it and the computer can
encode it in hardware (VA-API or NVENC), else H.264 (VA-API, NVENC, x264, OpenH264, in that order):
without a hardware encoder it still streams, using about one CPU core for 1080p at 60 fps.
With VA-API the frames never leave the GPU; with NVENC the GPU also does the colour conversion. The menu is a tray icon (StatusNotifierItem): built into KDE Plasma and the panels of
Cinnamon, Xfce, MATE and LXQt, and on GNOME shown by the AppIndicator extension (on by default in
Ubuntu); trays that only take older XEmbed icons (i3bar, polybar, tint2) don't show it. The computer's sound comes from the
output's monitor, so ***device* Only** can mute the speakers and still stream; **Use *device* as
Microphone** adds a *Spanly Microphone* input while it's on (PipeWire's `pw-loopback`). Settings are
in `~/.config/spanly/settings`, the log in `~/.local/state/spanly/spanly.log`.

## From anywhere

A device paired with this computer can connect from another network too: in its ⋮ menu (or on its
waiting screen), *Connect by address…* takes this computer's name or address on a VPN such as
[Tailscale](https://tailscale.com), or the address of a router that forwards TCP port 27184 (and
UDP 27185, for smoother video) to it. Only paired devices get in, and everything is encrypted as on
Wi-Fi. The device remembers the address and tries it whenever the computer isn't on its network.

## Command line

Options override the settings for one run (`spanly --help`), for example `--stats` to log frame
rate, latency, bitrate and what sending each frame took the encoder (over Wi-Fi's UDP, also the
time in the system's `sendto` and the datagrams it refused), `--standard` / `--hidpi`, `--position left`, `--bitrate 20`,
`--fps 120` (every device), `--no-usb`. `spanly spanly://show-tablet` (or `hide-tablet`) passes the link to the
running copy. On Linux, `SPANLY_TEST_PATTERN=1 spanly --stats` streams a moving test card instead of
the screen, to measure latency and bandwidth with every frame changing. `SPANLY_COMPUTER_NAME=...` makes
this computer introduce itself to devices under another name, e.g. to try a device with two computers.
`SPANLY_UPDATE_URL=...` reads another update file (`https://` or `file://`) instead of the latest
release's, e.g. to try an update ([update signing](#update-signing)).

## How it works

```
virtual display → capture → hardware encoder ─┐          ┌─ MediaCodec → screen
                                             USB accessory / Wi-Fi
mouse, scroll, keys ◀── touch / pen / zoom ───┘          └─ gesture recognition
```

| Folder | |
|---|---|
| `src/core` | the protocol ([PROTOCOL.md](PROTOCOL.md)), Wi-Fi crypto (mbedTLS), flow control, USB accessory (libusb), iPad and iPhone over usbmuxd, and Wi-Fi links, the beacon, keys as USB HID usages; the viewer's side (`tcp_client`, `discovery`); signed update files (`update`) |
| `src/app` | one session per device (display, capture, encoder, adaptive bitrate), the controller matching connections to devices, the menu, settings, Automatic sound's routing, the viewer (showing another computer), updates (`updater`), the translations (from `po/`: see [Translations](#translations)) |
| `src/platform/mac` | CGVirtualDisplay, ScreenCaptureKit, VideoToolbox, CGEvent, AppKit menu bar, CoreAudio (and its process taps for Automatic sound): Apple's APIs from C++ through the Objective-C runtime |
| `src/platform/windows` | DXGI Desktop Duplication, Media Foundation HEVC and H.264 encoding (and H.264 decoding for the device's screen window), synthetic pen and touch, SendInput, WASAPI sound, tray icon |
| `src/platform/linux` | xdg-desktop-portal (screen, virtual monitor, input) over D-Bus, or on X11 ximagesrc and XTEST, GStreamer/PipeWire, PulseAudio/PipeWire sound, the tray (StatusNotifierItem over D-Bus), GTK dialogs and the device's screen window |
| `src/driver` | the Mac's "Spanly Microphone" audio driver (an AudioServerPlugIn loopback device) |

## Build

C++23 with CMake 4.4 or later (presets format 12), and git. The presets for each OS are in
`cmake/presets/`; `cmake --list-presets` shows the ones for your computer.

The third-party libraries (mbedTLS, libusb, GoogleTest and Google Benchmark) come from
[vcpkg](https://vcpkg.io) in manifest mode, as static libraries except libusb (LGPL-2.1): that one is
a shared library that ships beside the app (in its folder on Windows, in `Contents/Frameworks` on
the Mac, in `lib/spanly` on Linux), so it can be replaced on its own. `vcpkg.json` lists them and pins
their versions (`builtin-baseline`, a vcpkg commit), and `vcpkg-configuration.json` adds Spanly's
own triplets and ports from `cmake/vcpkg/` (libusb shared; macOS 14 and later; mbedTLS
3.6.7, newer than vcpkg's; libusb's CMake build, which needs no autotools). Running vcpkg directly
(`vcpkg install` here) reads the same files.

Nothing has to be installed for them. If `VCPKG_ROOT` names a vcpkg that has the baseline commit
(`git pull` it if it is older), the build uses it; otherwise the first configure fetches vcpkg at
that commit into `out/vcpkg`, with its telemetry off. Either way the libraries are built once
and later builds take them from vcpkg's binary cache. To update them, set `builtin-baseline` to a
newer vcpkg commit.

```sh
cmake --workflow linux-release        # configure, build, test (CTest), package (CPack) -> out/package/
cmake --workflow windows-release      # configure, build, test on Windows (Visual Studio); downloads:
                                      # scripts/windows (Windows releases, below)
cmake --workflow windows-arm64-release  # Windows on ARM (experimental), cross-compiled; no tests;
                                      # downloads: the same scripts with -Arch arm64
cmake --workflow macos-release        # configure, build, test on the Mac (Spanly.app, this Mac's architecture)
cmake --workflow macos-universal      # Apple silicon + Intel, and package -> out/package/Spanly-mac.dmg

# or step by step, e.g. a debug build:
cmake --preset linux-debug && cmake --build --preset linux-debug && ctest --preset linux-debug
# more: <os>-asan (AddressSanitizer + UBSan), <os>-tsan (ThreadSanitizer), linux-tidy (clang,
# for clang-tidy), windows-debug

cmake --install out/build/linux-release   # -> out/install/linux-release; --prefix to install elsewhere
cmake --install out/build/windows --config Release

cmake --workflow linux-fuzz           # libFuzzer on the parsers (fuzz/), 30 s each; macos-fuzz
                                      # needs Homebrew llvm
cmake --workflow linux-bench          # the benchmarks (bench/), then measure:
out/build/linux-bench/spanly_benchmarks   # bytes per second for framing, encryption, sending, parsing
                                      # (each commit on main: caigenix.github.io/spanly/benchmarks)
scripts/install-linux.sh              # after linux-release: install for this user and start
python3 scripts/make-icons.py         # regenerate the icon from assets/icon-source.jpeg
```

Everything the build makes is in `out/`: the build folders in `out/build/<preset>`, what
`cmake --install` installs in `out/install/<preset>` (unless `--prefix` says where), the
downloads in `out/package`, and vcpkg in `out/vcpkg`. What gets installed is what the downloads
contain (`cmake/Packaging.cmake`):

- **Mac**: `Spanly.app` (`packaging/macos/Info.plist.in`, with the microphone driver from
  `src/driver` in its Resources). Installing signs it (`cmake/MacSign.cmake`) with
  `$SPANLY_SIGN_IDENTITY` if set, else an "Apple Development" identity from your keychain (Xcode ›
  Settings › Accounts › Manage Certificates; a free Apple ID will do), else a self-signed "Spanly
  Local Signing" one, else ad-hoc. With the first two, Screen Recording and Accessibility stay
  granted from one install to the next. Only the ones with a Team ID (Developer ID, Apple
  Development) keep *Open at Login* working: for the others, macOS ties the login item to that
  exact build, and it no longer opens Spanly once you install another.
- **Linux**: the program, menu entry, icon, udev rule and docs, as the `.deb` lays them out under
  `/usr`. udev only reads rules from `/usr/lib/udev/rules.d` and `/etc/udev/rules.d`, so with
  another prefix USB needs the rule put there (`install-linux.sh` does that for you).
- **Windows**: `spanly.exe`, `README.md` and `LICENSE`, as in the `.zip`.

Linux needs `libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev libglib2.0-dev libgtk-3-dev
libx11-dev libxrandr-dev libxtst-dev`, and
`dpkg-dev rpm` to make the packages (`linux-release`). The tests
(`tests/`) use GoogleTest, and CTest runs each one on its own (`ctest --preset <preset> -R Crypto`
picks some). CI builds and tests on all three systems, runs the tests under AddressSanitizer + UBSan (with LeakSanitizer),
ThreadSanitizer and Valgrind, and fuzzes everything that reads bytes from another device (`fuzz/`)
for a few minutes, keeping the corpus between runs. Compiler warnings are errors.

CI also runs the benchmarks: **<https://caigenix.github.io/spanly/benchmarks/>** charts every
benchmark across the commits on `main`, each point the median of five runs on CI's Linux x86-64
runner. GitHub Pages serves the charts from the `gh-pages` branch (`benchmarks/data.js` holds every
result; a fork turns Pages on once, under Settings › Pages › Deploy from a branch › `gh-pages`). A
pull request's job summary compares it with the latest results from `main`, and a commit that makes
a benchmark twice as slow gets a comment. The runners vary from run to run, so read the charts as
trends.

### Translations

The menu and messages come in English and in each language in `po/`, one gettext `.po` file
each; Spanly uses the first of the computer's preferred languages that it has. Translators edit
the `.po` files with any PO editor (e.g. Poedit), or as text. A text left empty or marked fuzzy
shows in English. The build reads the `.po` files itself (`cmake/Translations.cmake` makes them
into C++ in the build folder), so a changed translation needs nothing more than a build.
Changing texts in the code needs one more step, with the same CMake:

```sh
cmake -P cmake/Translations.cmake update   # after changing texts in src/app
cmake -P cmake/Translations.cmake add nl   # a new language (add it to spanly_languages there first)
```

`update` collects the English from `Tr`, `Trf` and `TrC` calls in `src/app` into `po/spanly.pot`.
Each text carries the files it is in, and the `// TRANSLATORS:` comment just above it, if any.
It then merges the `.pot` into every `.po`: a new text starts empty, and when the English of a
text changes, its old translation stays but is marked fuzzy until a translator checks it.
`TrC` gives one English text separate entries by context (e.g. `resolution` and `text size` for
Automatic, so each can agree with its own noun). Texts with `{}` are marked
`python-brace-format`, which PO editors and `msgfmt -c` check the way `std::format` reads them
(`{1} {0}` may reorder). The `translations_up_to_date` test (CTest) fails when `update` would
change anything, and the `I18nTest` tests check that every translation formats.

### Code style and checks

The C++ follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html)
(one exception: `std::filesystem` is used, see `CPPLINT.cfg`). CI checks it, and everything
below runs the same locally with the pinned versions:

```sh
pip install clang-format==23.1.1 clang-tidy==22.1.8 cpplint==2.0.2
FILES=$(git ls-files 'src/*.[ch]pp' 'tests/*.[ch]pp' 'fuzz/*.[ch]pp' 'bench/*.[ch]pp')
clang-format -i $FILES                 # layout (.clang-format: Google)
cpplint --quiet $FILES                 # the guide's other rules (CPPLINT.cfg)
cmake --preset linux-tidy && cmake --build --preset linux-tidy
clang-tidy -p out/build/linux-tidy $(git ls-files 'src/core/*.cpp' 'src/app/*.cpp' 'tests/*.cpp' 'bench/*.cpp')
cmake --build --preset linux-tidy --target cppcheck   # Cppcheck (2.19, as on Ubuntu 26.04) on the same build
```

- **clang-tidy** (`.clang-tidy`): every check, on the Linux and Mac code, except other projects'
  rule sets and the few that `.clang-tidy` lists with its reasons (style the Google guide decides
  otherwise, what the C APIs need, and measures that aren't bugs). The audio driver (`src/driver`)
  isn't checked. MSVC's `/analyze` covers the Windows code (`windows-analyze` preset), and CodeQL
  scans for security issues.
- **Cppcheck**: a second static analyzer, with every check on (`--enable=all`, inconclusive ones,
  exhaustive depth). Suppressions, each with its reason, are in `tools/cppcheck-suppressions.txt`.
- **Memory errors and leaks**: the `<os>-asan` presets build with AddressSanitizer, UBSan and
  LeakSanitizer, and their tests fail on any leak. `cmake --workflow linux-valgrind` runs the
  tests under Valgrind memcheck (suppressions in `tests/valgrind.supp`). To check the whole
  app for leaks while you use it, run the ASan build:

  ```sh
  cmake --preset linux-asan && cmake --build --preset linux-asan
  ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=tools/lsan.supp out/build/linux-asan/spanly
  ```

  Leaks are reported when it quits. `tools/lsan.supp` only lists one-time allocations inside
  system libraries.

The version comes from the git tag (`v1.2.3` → 1.2.3; between tags, e.g. `1.2.3-4-gabc1234`), and
`spanly --version` prints it. Pushing a tag like `v0.2.0` (or `v0.2.0-beta.1` for a pre-release)
builds everything with that version and publishes a GitHub release with `Spanly-mac.dmg` and the
Windows and Linux downloads. Or run **Actions → Bump version** with major, minor or patch: it tags
the head of the branch with the next version after the latest release tag (v0.0.1, v0.1.0 or v1.0.0
when there is none) and starts the release. With these repository secrets, the Mac app is also signed with a Developer ID and
notarized: `MACOS_CERTIFICATE_P12` (base64 .p12), `MACOS_CERTIFICATE_PASSWORD`,
`MACOS_SIGN_IDENTITY`, `NOTARY_KEY_P8`, `NOTARY_KEY_ID`, `NOTARY_ISSUER_ID`.

### Update signing

Each release also has `spanly-update.txt`: its version and each download's size, SHA-256 and
address, signed with a P-256 key (`scripts/make-update-file.sh`; the format is in
`src/core/update.hpp`). Spanly reads the latest release's
(`releases/latest/download/spanly-update.txt`, so pre-releases are never offered; this needs the
releases to be public) and installs a download only if the file's signature checks out with the
public key built into it, `packaging/update-key.pem`, its version is newer, and the download
matches. A build without that key, or of code between releases, offers no updates. To set it up,
once:

```sh
scripts/make-update-key.sh ~/spanly-update-signing-key.pem   # writes packaging/update-key.pem: commit it
gh secret set UPDATE_SIGNING_KEY < ~/spanly-update-signing-key.pem
```

Keep the private key safe and out of the repository: anyone who has it can make every copy of
Spanly install what they like. Making a new pair cuts off the copies built with the old one: their
users then install the next version by hand once. To try an update, build with
`-DSPANLY_UPDATE_KEY=<a public key>` and run Spanly with `SPANLY_UPDATE_URL` pointing at an update
file signed with its private key; any version then checks it.

### Windows releases

The Windows downloads are made on the Windows CI runner (`.github/actions/windows-downloads`) with
what Windows has built in, plus NSIS: `scripts/windows/make-payload.ps1` collects the build and
catalogs the USB driver package (Inf2Cat, from the Windows Driver Kit); `make-msi.ps1` writes the
MSI from scratch (its tables are in `packaging/windows/msi`, in Windows Installer's own `.idt`
format; makecab and Windows Installer's scripting interface put it together; no WiX); and
`make-setup.ps1` builds the setup program (`packaging/windows/setup.nsi`) and the ZIP. CI makes
them unsigned for every change, kept with the run as `spanly-windows`. To make them on a PC with
the Windows Driver Kit and NSIS, run the three scripts in that order after
`cmake --workflow windows-release` (each one's usage is at its top).

Releases sign `spanly.exe`, the driver catalog, the MSI and the setup program with
[Azure Artifact Signing](https://learn.microsoft.com/azure/artifact-signing/) (about $10 a
month; see Microsoft's page for who can sign up), through Microsoft's
`Azure/artifact-signing-action`. Signed releases also sign the driver catalog, so the installer
doesn't need to make a certificate for it on each PC (`packaging/windows/driver/driver.ps1`).
To turn signing on:

1. Create an Artifact Signing account, its identity validation and a Public Trust certificate
   profile. Create an Entra app registration with a federated credential for this repository's
   `release` environment (GitHub Actions; the release job runs in it), and give it the
   *Artifact Signing Certificate Profile Signer* role on the certificate profile.
2. Repository secrets: `AZURE_CLIENT_ID`, `AZURE_TENANT_ID`, `AZURE_SUBSCRIPTION_ID`.
3. Repository variables: `ARTIFACT_SIGNING_ENDPOINT` (the account's endpoint URL, e.g.
   `https://weu.codesigning.azure.net/`), `ARTIFACT_SIGNING_ACCOUNT`, `ARTIFACT_SIGNING_PROFILE`.

## License

[GPL-3.0-or-later](LICENSE).
