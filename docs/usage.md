# Using Spanly

## What Spanly does

- **Real extended display**: a virtual display sized to the device (Retina on the Mac), or mirror
  the main screen. Turn the device and the display turns with it, keeping its windows.
- **Fast, wired**: hardware video encoding on the computer and hardware decoding on the device,
  over raw USB (Android Open Accessory mode), with the bitrate adapting to the connection.
- **Wi-Fi too**: pair once, then connect wirelessly (encrypted, AES-256-GCM). As with Bluetooth,
  both sides agree the first time (on the cable, or by comparing a 6-digit code over Wi-Fi) and
  then remember each other; each device has its own key, and can be forgotten on its own. With the
  cable in, the device keeps Wi-Fi ready and carries on over it the moment you unplug. No router?
  Join the device's hotspot: Spanly finds it by itself. How that works:
  [Pairing and security](authentication.md).
- **Touch as on the device itself**: swipe to scroll with momentum, tap to click, hold-and-move to drag, hold
  or two-finger tap to right-click, pinch to zoom. On Windows, touches can instead be real Windows
  touches (*Touch Input › Windows Touch*): its own pinch, edge swipes and touch keyboard.
- **Pen**: pressure, tilt, the barrel button and the eraser, as a real pen on the Mac (graphics tablet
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
  port forwarded to the computer, not only on the same Wi-Fi ([below](#from-anywhere)).
- **Frame rate**: Automatic (60, 30 on battery) or 30, 60, 90 or 120 frames a second, per device,
  up to what its screen shows (above 60 on the Mac).
- **In your language**: English, Chinese (Simplified and Traditional), French, German, Italian,
  Japanese, Korean, Portuguese, Russian and Spanish.
- **Two devices at once**: one on USB and one on Wi-Fi (or both on Wi-Fi), each with its own display.
  Devices mirroring the main screen at the same size and frame rate share one capture and encoder:
  the screen is captured and encoded once however many show it.
- **Extend or mirror, per device**: choose in the computer's menu or on the device itself (its ⋮
  button); each device remembers its own.
- **Android to Android**: an Android device can share its own screen with another one running
  Spanly ("Share this screen" in the app), over a USB-C cable or Wi-Fi, and be controlled from
  there. That is mirroring only: Android doesn't let an app give other apps a second screen.
- **Several computers**: a device remembers every computer it was plugged into, shows which one it
  is connected to, lets you pick when more than one is around, and asks before another computer on
  the cable takes it over.
- **Sound, microphone, and the other way round**: the computer's sound on the device (or the device
  only, or **Automatic**: each app's sound where its window is), the device's microphone as a
  microphone on the computer, and the device's own screen in a
  window on the computer, controlled with mouse and keyboard.
- **One at a time**: starting Spanly again, or opening a `spanly://show-device` /
  `spanly://hide-device` link, goes to the copy already running.

## What works where

| | macOS 14+ | Windows 10/11 (beta) | Linux (beta) |
|---|---|---|---|
| Extend (virtual display) | built in | [Virtual Display Driver](https://github.com/VirtualDrivers/Virtual-Display-Driver) | GNOME 46+ / KDE Plasma 6, on Wayland |
| Mirror (the main screen) | ✓ | ✓ | Wayland: GNOME, KDE Plasma; X11: any desktop |
| USB, Wi-Fi | ✓ | ✓ (USB: WinUSB driver, see [Installing](install.md#windows-beta)) | ✓ |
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
| Processors | Apple silicon and Intel (one app) | x64; ARM64 [experimental](install.md#arm-pcs-experimental) | x86_64; aarch64 [experimental](install.md#arm-pcs-experimental) |

## The menu

The menu says the device's own name where *device* is written below: the one connected (the first,
with two), else the one chosen last.

| Menu | |
|---|---|
| (its first lines) | what is streaming, or which device it waits for; *Resume Sharing* when sharing to a device was stopped from outside Spanly (by the system's own control); *Allow Screen Recording…* and *Allow Accessibility (for touch)…* while a permission is missing. The icon's tooltip says the same |
| Show *device*'s Screen on Computer | the device's own screen in a window (Esc = Back); to control it from here, tap **Agree** when the device asks and turn on **Spanly: remote control** in its Accessibility settings (it asks each time its screen is shown while that's off) |
| Device | which connected Android device to use (only that device is ever touched) |
| Mode | extend or mirror, for each connected device (a device can also choose on its own screen); with none connected, the mode new devices start in |
| Resolution | Automatic, Retina or Standard (on Windows: Full or Half; on Linux: Automatic or Full, which isn't scaled down over Wi-Fi), for each device (a computer showing this one gets its own screen's size) |
| Position (Mac, Windows) | where the display sits beside the main one; on Linux, arrange it in the desktop's display settings |
| Text Size (Windows) | Automatic, or 100% to 200%, for each device that extends the desktop |
| Frame Rate | Automatic (60, 30 on battery), 30, 60, 90 or 120, for each device, up to its screen's rate |
| Touch Input (Windows) | Windows Touch (touches as Windows' own) or Mouse Gestures (scrolling with momentum, as on the Mac) |
| Allow Wi-Fi Connection | on by default |
| Paired Devices | the devices paired with this computer, each with *Forget This Device…*; *Pair a Device over Wi-Fi…* (with no cable: both screens show a code to compare); *Forget All Devices…* |
| Show Another Computer's Screen | this computer as the screen of another one running Spanly: the computers around, *Pair with …*, *Connect by Address…*, *Full Screen*, *Forget* (a paired computer); while one is shown, *Stop Showing …*, *Full Screen*, and the other computer's extend or mirror and Resolution when it offers them |
| Sound | Computer Only, Computer and *device*, *device* Only (mutes the computer while connected), or Automatic: each app's sound plays where its frontmost window is, on the Mac or on the device (by app, not by tab: a browser's sound follows its front window; when mirroring, both play everything) |
| Use *device* as Microphone | the device's mic as **Spanly Microphone** (*Install Spanly Microphone…* adds a small audio driver the first time) |
| Encoder (Windows) | Automatic (the graphics card when it can) or Processor (CPU), which is always H.264 |
| Return Pointer After Touch (Mac) | the pointer goes back where it was after a touch on the device |
| Open at Login | |
| Check for Updates…, Check for Updates Automatically | see [Updates](#updates); *Install Spanly …* (or *Download Spanly …*) when a new version is out |
| Show Log, Version, Quit Spanly | |

## Always running

Spanly opens when you log in (*Open at Login* in its menu, on unless you turn
it off) and is opened again a few seconds after a crash; *Quit* in its menu, or logging out, stops it
until the next login. It runs as your own program, not as a system service: those can't reach
your screen, so Spanly can't run before you log in.

## Updates

Once a day Spanly looks for a new version (*Check for Updates Automatically* in its
menu, on unless you turn it off; *Check for Updates…* looks at once). It asks before installing one,
and holds the question back while a device is connected. Then it downloads the new version, checks
that it is the release's own ([update signing](authentication.md#updates)), installs it over itself
and opens again; connected devices reconnect by themselves. On the Mac the new version keeps the
permissions and the login item, and an administrator password is needed only if you can't change
the folder Spanly is in. Windows asks to let the setup make changes. On Linux the `.deb` and `.rpm`
ask for your password (through polkit), and the `.tar.gz` install (`install-linux.sh`) needs none.
A copy that can't be updated in place (opened from the disk image, the `.zip`, a build) opens the
download page instead.

## From anywhere

A device paired with this computer can connect from another network too: in its ⋮ menu (or on its
waiting screen), *Connect by address…* takes this computer's name or address on a VPN such as
[Tailscale](https://tailscale.com), or the address of a router that forwards TCP port 27184 (and
UDP 27185, for smoother video) to it. Only paired devices get in, and everything is encrypted as on
Wi-Fi. The device remembers the address and tries it whenever the computer isn't on its network.

## Command line

Options override the settings for one run (`spanly --help`), for example `--stats` to log frame
rate, latency, bitrate and what sending each frame took the encoder (over Wi-Fi's UDP, also the
time in the system's `sendto` and the datagrams it refused), `--standard` / `--hidpi`,
`--position left` (these three do nothing on Linux), `--bitrate 20`, `--fps 120` (every device),
`--no-usb`. `spanly --version`
prints the version. `spanly spanly://show-device` (or `hide-device`) passes the link to the
running copy.

| Environment variable | |
|---|---|
| `SPANLY_TEST_PATTERN=1` | Linux: with `--stats`, streams a moving test card instead of the screen, to measure latency and bandwidth with every frame changing |
| `SPANLY_COMPUTER_NAME=...` | this computer introduces itself to devices under another name, e.g. to try a device with two computers |
| `SPANLY_UPDATE_URL=...` | reads another update file (`https://` or `file://`) instead of the latest release's, e.g. to try an update ([Releasing](releasing.md#update-signing)) |
