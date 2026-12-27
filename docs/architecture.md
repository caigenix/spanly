# How Spanly works

Spanly on the computer is the **host**: it shows a screen (a virtual display of its own, or the
main one) to a **viewer**, the Spanly app on an Android or Apple device or Spanly on another
computer. The bytes on every link are the messages in [PROTOCOL.md](PROTOCOL.md); how the two
sides come to trust each other is in [Pairing and security](authentication.md).

## The picture and the input

```mermaid
flowchart TB
    subgraph picture["The picture: computer to device"]
        direction LR
        display["Virtual display<br/>or main screen"] --> capture["Capture"]
        capture --> encoder["Hardware encoder<br/>HEVC or H.264"]
        encoder -- "SIZE, CONFIG, FRAME" --> out(["USB or Wi-Fi"])
        out --> decoder["Hardware decoder<br/>on the device"]
        decoder --> screen["The device's screen"]
    end
    subgraph input["The input: device to computer"]
        direction LR
        hand["Fingers, pen,<br/>mouse, keyboard"] --> gestures["Gesture recognition<br/>on the device"]
        gestures -- "TOUCH, SCROLL, ZOOM,<br/>PEN, MOUSE, KEY" --> back(["USB or Wi-Fi"])
        back --> pointer["Clicks, scrolls, pen<br/>and keys on the computer"]
    end
    picture ~~~ input
```

Each device has one link at a time: the USB accessory (Android), Apple's usbmuxd (iPad and
iPhone), or Wi-Fi, encrypted with AES-256-GCM ([which one](#which-link-a-device-uses)).
The device acknowledges each frame it decodes (ACK). The host keeps at most 3 frames in flight on
USB and 6 on Wi-Fi, skipping captures while the device is behind, and adapts the bitrate to the
latency it sees in the ACKs. Sound (AUDIO) goes the same way as the picture; the device's
microphone (MIC_AUDIO) and its own screen (SHARE_*) come back the other way.

## The code

| Folder | |
|---|---|
| `src/core` | what the host and the viewer share, with no system's API in it: the log, and the buffers the per-frame paths fill again and again (`buffer`) |
| `src/core/protocol` | the messages ([PROTOCOL.md](PROTOCOL.md)), flow control, keys as USB HID usages |
| `src/core/link` | the links: USB accessory (libusb), iPad and iPhone over usbmuxd, Wi-Fi (TCP, and video over UDP with its parity, `fec`), the sockets, the queue each link's writer takes from; the viewer's side (`tcp_client`) |
| `src/core/security` | Wi-Fi crypto (mbedTLS) and its records, pairing by code, the devices this computer trusts (`paired`), signed update files (`update`) |
| `src/core/discovery` | the beacon; the viewer finding computers (`discovery`) and the ones it may show (`viewer_hosts`) |
| `src/core/media` | sound as Opus, and pictures as NV12 |
| `src/app` | `main`, the composition root (`app`: [below](#how-the-parts-are-joined)), the menu, settings, updates (`updater`), the translations (from `po/`: see [Translations](translations.md)) |
| `src/app/host` | one session per device (display, adaptive bitrate), the streams (capture and encoder, shared by devices showing the same display alike), the controller matching connections to devices, Automatic sound's routing |
| `src/app/viewer` | the viewer (this computer showing another) |
| `src/platform/mac` | CGVirtualDisplay, ScreenCaptureKit, VideoToolbox, CGEvent, AppKit menu bar, CoreAudio (and its process taps for Automatic sound): Apple's APIs from C++ through the Objective-C runtime |
| `src/platform/windows` | DXGI Desktop Duplication, Media Foundation HEVC and H.264 encoding (and H.264 decoding for the device's screen window), synthetic pen and touch, SendInput, WASAPI sound, tray icon |
| `src/platform/linux` | xdg-desktop-portal (screen, virtual monitor, input) over D-Bus, or on X11 ximagesrc and XTEST, GStreamer/PipeWire, PulseAudio/PipeWire sound, the tray (StatusNotifierItem over D-Bus), GTK dialogs and the device's screen window |
| `src/driver` | the Mac's "Spanly Microphone" audio driver (an AudioServerPlugIn loopback device) |

`src/app` uses `src/core` and the interface in `src/platform/platform.hpp`; each system has its own
implementation of that interface, and CMake builds the one for the system it builds on. The API
reference for all of it is made by Doxygen ([Building](building.md#api-documentation)).

```mermaid
flowchart TB
    main["main.cpp"] --> app["App<br/>makes and joins the parts"]
    app --> controller["Controller<br/>(src/app/host)"]
    app --> menu["Menu"]
    app --> updater["Updater"]
    app --> viewerApp["Viewer<br/>this computer showing another"]
    app --> paired["PairedDevices<br/>each device's secret"]
    app --> settings["Settings"]
    controller --> sessions["DeviceSession<br/>one per device"]
    controller --> usbLink["UsbLink<br/>the chosen Android device"]
    controller --> usbMux["UsbMux<br/>iPads and iPhones"]
    controller --> listener["TcpListener<br/>TCP 27184"]
    controller --> beacon["Beacon<br/>UDP 27184"]
    usbMux --> plainLink["PlainLink"]
    listener --> tcpLink["TcpLink"]
    controller --> streams["Streams<br/>capture and encoder,<br/>one per display shown alike"]
    sessions --> platform["platform::<br/>VirtualDisplay"]
    sessions -. "its stream" .-> streams
    streams --> encoding["platform::<br/>Capture, Encoder"]
    sessions -. "its current link" .-> usbLink
    sessions -.-> plainLink
    sessions -.-> tcpLink
```

`UsbLink`, `PlainLink` and `TcpLink` are all a `Link`: a reader thread turns bytes into messages,
a writer thread sends queued ones, and callbacks (`on_hello`, `on_disconnect`) reach the
`Controller` on the main thread. The device's ID in HELLO tells the controller which
`DeviceSession` a link belongs to, so a device that moves from USB to Wi-Fi keeps its display.

Each `DeviceSession` gets its pictures from a `Stream` (`src/app/host/stream.hpp`): a capture and
an encoder. Devices that show the same display at the same size, frame rate and codec, such as two
on USB mirroring the main screen, share one, so that display is captured and encoded once. They
keep one pace: a picture is encoded only when every device watching has room for it, at the lowest
bitrate any of them asks for, and a keyframe one asks for goes to all; each keeps its own link,
frame IDs, ACKs and stats. A device whose size changes (USB to Wi-Fi, say) moves to a stream of its
new size, and a restart they all ask for (the display woke, a setting changed) starts the shared
capture again once.

## How the parts are joined

`App` (`src/app/app.hpp`) is the composition root: the one place that makes the long-lived parts and
gives each what it works with, in its constructor. `main.cpp` makes the `App` and runs the event
loop. No part reaches another through a global, and what one makes while it runs (a display, a
capture, an encoder, a window) it makes with the functions it was given, its `Backend`. So the tests
put the host together with parts of their own (`tests/host_test.cpp`). The links belong to the
`Controller` they call, so their threads end before it does. The parts are joined before any
picture flows: the capture, encoding, sending and input paths use plain references.

The rules for new code are in [AGENTS.md](https://github.com/caigenix/spanly/blob/main/AGENTS.md).

## A session

```mermaid
sequenceDiagram
    autonumber
    participant D as Device (viewer)
    participant H as Computer (host)
    D->>H: HELLO: screen size, DPI, decoder limits, refresh rate, ID, name
    H->>D: IDENTITY: the computer's ID and name
    opt on a USB cable
        H->>D: PAIR: this device's Wi-Fi secret and the computer's name
    end
    H->>D: MODE (extend or mirror) and DISPLAY_OPTIONS
    Note over H: makes or reshapes the virtual display,<br/>starts capture and the encoder
    H->>D: SIZE, CONFIG, then a keyframe FRAME
    loop while the screen changes
        H->>D: FRAME
        D->>H: ACK (frame id)
    end
    par heartbeats, every 0.5 s
        H->>D: NOP
    and
        D->>H: NOP
    end
    Note over D,H: the device turns: a new HELLO,<br/>the same display reshaped, SIZE and a keyframe again
```

## Which link a device uses

```mermaid
flowchart TD
    start(["The Spanly app opens"]) --> cable{"On a USB cable<br/>to a computer?"}
    cable -- "Android" --> aoa["USB accessory: the computer switches<br/>the device into Android Open Accessory mode"]
    cable -- "iPad, iPhone" --> mux["usbmuxd: the computer connects<br/>to TCP 27186 on the device"]
    cable -- "no" --> find{"A paired computer found?<br/>SPB2 beacon, Bonjour,<br/>an address entered before"}
    find -- "yes" --> spw3["Wi-Fi: TCP 27184,<br/>SPW3 handshake, encrypted records"]
    find -- "no" --> wait["Keeps looking"]
    wait --> find
    spw3 --> udp{"Video over UDP?<br/>capability bit 1"}
    udp -- "yes" --> datagrams["FRAME and CONFIG on UDP 27185,<br/>everything else on TCP"]
    udp -- "no" --> tcp["Everything on TCP"]
    aoa -. "Wi-Fi kept ready (STANDBY):<br/>unplugging carries on there" .-> spw3
```

The device moves to USB whenever a cable to the computer appears. When several paired computers
are around, it lets the user pick one; a different computer on the cable takes over only after
the user agrees.
