<p align="center"><img src="assets/mac-icon-1024.png" width="160" alt=""></p>

# Spanly

Use an Android tablet or phone, an iPad or iPhone, or another computer as a second display for
your computer, over a USB cable or Wi-Fi, with touch, pen, mouse and keyboard. One C++ app for
**macOS**, **Windows** (beta) and **Linux** (beta).

- **Extend or mirror**: a virtual display sized to the device, or the main screen.
- **USB or Wi-Fi**: hardware video encoding and decoding; Wi-Fi is encrypted and only for paired
  devices.
- **Touch, pen, mouse and keyboard**: gestures, pen pressure and tilt, the device's own keyboard.
- **Sound and microphone**: the computer's sound on the device, the device's microphone on the
  computer.

Everything it does, and on which system: [Using Spanly](docs/usage.md).

## Download

| Computer | Download |
|---|---|
| Mac (Apple silicon and Intel), macOS 14+ | `Spanly-mac.dmg` |
| Windows 10/11, x64 (beta) | `spanly-windows-x86_64-setup.exe` |
| Linux, x86_64 (beta) | `spanly-linux-x86_64.deb`, `.rpm` or `.tar.gz` |

Get them from the [releases page](https://github.com/caigenix/spanly/releases); ARM PCs have
[experimental downloads](docs/install.md#arm-pcs-experimental). The device needs the **Spanly**
app. Setting up each system: [Installing](docs/install.md).

## Build

```sh
cmake --workflow macos-release        # or linux-release, windows-release
```

Presets, libraries, tests and packaging: [Building](docs/building.md).

## Documentation

Online, with the API reference: <https://caigenix.github.io/spanly/docs/>.

| | |
|---|---|
| [Installing](docs/install.md) | the Mac, Windows and Linux: install, first run, remove |
| [Using Spanly](docs/usage.md) | features, what works where, the menu, updates, from anywhere, the command line |
| [Pairing and security](docs/authentication.md) | how devices and computers trust each other, and every method supported, with diagrams |
| [How Spanly works](docs/architecture.md) | the parts of the app and the flow of a session, with diagrams |
| [Protocol](docs/PROTOCOL.md) | the messages between Spanly and the apps |
| [Building](docs/building.md) | build, test, package, and the API documentation (Doxygen) |
| [Code style and checks](docs/checks.md) | formatting, static analysis, sanitizers |
| [Translations](docs/translations.md) | the `.po` files and how to update them |
| [Releasing](docs/releasing.md) | versions, the release workflow, what each program says about itself, signing |

## License

[GPL-3.0-or-later](LICENSE).
