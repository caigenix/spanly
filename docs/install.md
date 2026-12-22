# Installing Spanly

Spanly runs on the computer; the device needs the **Spanly** app (Android, or iPad and iPhone),
and another computer just Spanly itself. Downloads are on the
[releases page](https://github.com/caigenix/spanly/releases). What works on which system is in
[Using Spanly](usage.md#what-works-where).

## Mac

Download `Spanly-mac.dmg` from the [releases page](https://github.com/caigenix/spanly/releases),
open it and drag **Spanly** onto Applications, or build and install it yourself
([Building](building.md); quit Spanly first if it is running):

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
whether to connect to this Mac. That pairs them: neither asks again
([Pairing and security](authentication.md)). With Sound set to **Automatic**, macOS also asks once
to let Spanly record other apps' sound (*System Audio Recording Only*); if that is turned off,
every app's sound stays on the Mac.

The log is at `~/Library/Logs/Spanly.log`. `open spanly://show-device` and
`open spanly://hide-device` work from Shortcuts. Tip: in System Settings → Desktop & Dock, set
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
6. The settings are in the tray icon's menu (and `%APPDATA%\Spanly\settings`), the log in
   `%LOCALAPPDATA%\Spanly\spanly.log`. Spanly registers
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
With VA-API the frames never leave the GPU; with NVENC the GPU also does the colour conversion.
The menu is a tray icon (StatusNotifierItem): built into KDE Plasma and the panels of
Cinnamon, Xfce, MATE and LXQt, and on GNOME shown by the AppIndicator extension (on by default in
Ubuntu); trays that only take older XEmbed icons (i3bar, polybar, tint2) don't show it. The
computer's sound comes from the output's monitor, so ***device* Only** can mute the speakers and
still stream; **Use *device* as Microphone** adds a *Spanly Microphone* input while it's on
(PipeWire's `pw-loopback`). Settings are in `~/.config/spanly/settings`, the log in
`~/.local/state/spanly/spanly.log`.

## ARM PCs (experimental)

Windows on ARM (Snapdragon PCs) and 64-bit ARM Linux have their own downloads:
`spanly-windows-arm64-setup.exe` (also `.msi`, `.zip`) and `spanly-linux-aarch64.deb` (also
`.rpm`, `.tar.gz`). They are **experimental**: built by every release, but not yet tried on real
hardware by the developers. Windows on ARM builds aren't tested automatically either: they are
compiled on an x64 machine, which can't run them. Expect problems, and please report what works
and what doesn't in [Issues](https://github.com/caigenix/spanly/issues). The x64 Windows setup
refuses ARM PCs: its drivers can't run there. Macs with Apple silicon are fully supported.
