# Pairing and security

Spanly has no accounts, passwords or servers of its own. Devices trust each other the way
Bluetooth devices do: both users agree once (**pairing**), and then both sides remember each
other. The host (the computer, or an Android device sharing its screen) makes a random 32-byte
**secret** for each device it pairs, and the device keeps it under the host's 16-byte ID. Every
later Wi-Fi connection must prove it knows that secret, and is encrypted with keys made from it.
The exact bytes are in [PROTOCOL.md](PROTOCOL.md#pairing).

## The methods

| Method | For | How the users agree | What it gives | Cryptography |
|---|---|---|---|---|
| [USB accessory](#on-the-usb-cable-android) | an Android device on the cable | on the computer, the device is chosen (*Use … as a second screen?* or the Device menu); on the device, *Connect to …?* | pairs the device: the host sends it its secret (PAIR) | none: the cable is trusted, and both users agreed |
| [USB through usbmuxd](#on-the-usb-cable-ipad-and-iphone) | an iPad or iPhone on the cable | iOS's own *Trust This Computer?*, then *Connect to …?* on the device and, the first time, *Use … as a second screen?* on the computer | pairs the device (PAIR) | none: the cable is trusted, and both users agreed |
| [Pairing by code](#pairing-by-code) | any viewer over Wi-Fi with no cable: a device, or another computer | both screens show a 6-digit code; both users check it matches and agree | pairs the device: a new secret, sealed | ECDH P-256, a SHA-256 commitment, HKDF-SHA256, AES-256-GCM |
| [Wi-Fi session](#wi-fi-sessions) (`SPW3`) | every connection after pairing: Wi-Fi, a hotspot, a VPN, a forwarded port | nobody is asked: only paired devices get in | an encrypted session | HKDF-SHA256 keys per direction, AES-256-GCM records with counter nonces |
| [Video over UDP](#wi-fi-sessions) | the picture on a Wi-Fi session | none | datagrams only the session's two ends can read | AES-256-GCM with a key of its own from the same secret |
| Android host | an Android device sharing its screen with another, on the cable | the host asks *Allow …?*; *Don't allow* sends DENIED | pairs the viewer (PAIR), as a computer does | none: the cable is trusted, and both users agreed |
| [Updates](#updates) | new versions of Spanly | the user agrees to install | only the project's own releases install | ECDSA P-256 signature, SHA-256 of each download |

There is no way in for a device that isn't paired: on Wi-Fi it gets no answer to its first
message, and the computer opens to pairing by code only while its *Pair a Device over Wi-Fi…*
message is up, and for one device at a time. There are no user accounts, passwords, cloud relays
or TLS certificates: the pairing secret is the only credential.

## How a device becomes trusted

```mermaid
flowchart TD
    unknown(["A device this computer hasn't paired"]) --> how{"How does it reach<br/>the computer?"}
    how -- "USB cable" --> cable["Both users agree:<br/>on the computer, the device is chosen or allowed,<br/>on the device, Connect to …?"]
    how -- "Wi-Fi, no cable" --> open{"Is Pair a Device over Wi-Fi…<br/>open on the computer?"}
    open -- "no" --> shut["Not let in:<br/>its SPW3 message gets no answer"]
    open -- "yes" --> code["Pairing by code:<br/>both screens show a 6-digit code,<br/>both users check it and agree"]
    cable -- "agreed" --> paired["Paired: the host makes the device's own<br/>32-byte secret and hands it over,<br/>PAIR on the cable or sealed over Wi-Fi"]
    code -- "agreed" --> paired
    cable -- "declined" --> alone["Left alone until it is unplugged"]
    code -- "declined, or no answer in 2 minutes" --> notPaired["Not paired"]
    paired --> wifi["It may now connect over Wi-Fi,<br/>a VPN or the internet with SPW3"]
    wifi --> forget["Forget This Device…:<br/>its secret is deleted and its connections end"]
    forget --> unknown
```

## On the USB cable: Android

The computer only ever touches the Android device the user chose, so choosing it is the
computer's agreement. The device asks its own user before it says anything to a computer it
isn't paired with.

```mermaid
sequenceDiagram
    autonumber
    actor CU as User at the computer
    participant C as Spanly on the computer
    participant D as Spanly on the Android device
    actor DU as User at the device
    C->>CU: Use "…" as a second screen? (or the Device menu)
    CU-->>C: Use as Second Screen
    C->>D: switch to accessory mode: caigenix, Spanly,<br/>the computer's name, its ID as the serial
    D->>DU: Connect to "…"? (only for a computer it isn't paired with)
    DU-->>D: Connect
    D->>C: HELLO with the device's ID
    C->>D: IDENTITY: the computer's ID and name
    Note over C: Pair(ID, USB serial): a new random 32-byte secret,<br/>or the one it was paired with on this cable
    C->>D: PAIR: the secret and the computer's name
    Note over D: keeps the secret under the computer's ID
    C->>D: MODE, SIZE, CONFIG, FRAME …
```

A device paired on the cable gets PAIR again, with the same secret, at each HELLO there. The
computer knows it by its ID and its USB serial number together. One it paired another way (by
code, or as another USB device) gets a new secret on the cable, and its app asks *Pair again
with …?* before it keeps it. The Wi-Fi secret never goes over Wi-Fi this way: only over the cable.

## On the USB cable: iPad and iPhone

The computer reaches the app through Apple's USB service (`usbmuxd`), which works only once the
device trusts the computer. The link is unencrypted, as the USB accessory is. The computer asks
its user about each iPad or iPhone it hasn't paired on the cable, also one it paired by code.

```mermaid
sequenceDiagram
    autonumber
    actor CU as User at the computer
    participant C as Spanly on the computer
    participant D as Spanly on the iPad or iPhone
    actor DU as User at the device
    Note over C,D: iOS has asked once: Trust This Computer?
    C->>D: usbmuxd Connect to TCP 27186 on the device
    C->>D: IDENTITY: the computer's ID and name
    D->>DU: Connect to "…"? (only for a computer it isn't paired with)
    DU-->>D: Connect
    D->>C: HELLO with the device's ID
    alt the computer hasn't paired this device on the cable
        C->>CU: Use "…" as a second screen?
        alt Use as Second Screen
            CU-->>C: yes
        else Don't Allow
            CU-->>C: no
            C->>D: DENIED
            Note over C: leaves the device alone until it is unplugged
        end
    end
    C->>D: PAIR: the device's secret and the computer's name
    C->>D: MODE, SIZE, CONFIG, FRAME …
```

## Pairing by code

With no cable, both users compare a 6-digit code. The keys are agreed with ECDH (P-256), and the
code is made from everything both sides sent, so a device in the middle would show a different
code. The host commits to its key and nonce before it sees the viewer's nonce, so such a device
gets one guess in a million. Another computer pairs the same way (*Show Another Computer's Screen
› Pair with …*).

```mermaid
sequenceDiagram
    autonumber
    actor VU as User at the viewer
    participant V as Viewer
    participant H as Host
    actor HU as User at the host
    HU->>H: Paired Devices › Pair a Device over Wi-Fi…
    H-->>V: SPB3 beacon: open to pairing, with its ID and name
    VU->>V: picks the computer
    V->>H: TCP 27184: "SPP1"
    V->>H: the viewer's public key, ID and name
    H->>V: commitment: SHA-256 of "spanly commit", the host's key and nonce
    V->>H: the viewer's nonce
    H->>V: the host's public key, nonce, ID and name
    Note over V: checks the host kept its commitment
    Note over V,H: both work out the ECDH shared secret,<br/>key = HKDF-SHA256 of it with both nonces and "spanly pair",<br/>code = SHA-256 of everything exchanged, mod 1 000 000
    V->>VU: Code 123 456
    H->>HU: Pair with "…"? Code 123 456
    VU-->>V: the same code: Pair
    V->>H: answer 1: the viewer's user agreed
    HU-->>H: the same code: Pair
    Note over H: a new 32-byte secret for this viewer,<br/>replacing any it had
    H->>V: 1 + AES-256-GCM(key, the secret)
    Note over V: keeps the secret under the host's ID,<br/>then connects with SPW3
```

Either user saying no, or no answer within 2 minutes, ends it with nothing paired. Once a device
asks, the computer's *Pair a Device over Wi-Fi…* message gives way to its code, and the computer
stops being open to pairing after that one device, paired or not.

## Wi-Fi sessions

Every Wi-Fi connection after pairing, also through a VPN or a forwarded port
([From anywhere](usage.md#from-anywhere)), starts the same way. The viewer says which device it
is; the host answers only if it has a secret for that device; and the first encrypted record
shows whether both really have the same secret.

```mermaid
sequenceDiagram
    autonumber
    participant V as Viewer
    participant H as Host
    V->>H: TCP 27184: "SPW3", the viewer's ID, a random 16-byte client nonce
    alt the host has no secret for that ID
        H--xV: no answer, the connection is closed
    else paired
        H->>V: the host's ID and a random 16-byte server nonce
        Note over V: takes the secret it keeps for that host ID,<br/>or closes the connection if it has none
        Note over V,H: keys = HKDF-SHA256 of the secret, salt client nonce + server nonce,<br/>info "spanly c2s" and "spanly s2c": one key per direction
        V->>H: record: length + AES-256-GCM(HELLO), nonce 4 zero bytes + a counter
        Note over H: a record that doesn't open (wrong secret, changed bytes)<br/>drops the connection
        H->>V: records: IDENTITY, MODE, SIZE, CONFIG, FRAME …
        opt the viewer takes video over UDP
            H->>V: UDP_OFFER: a random token and UDP port 27185
            V->>H: UDP: "SPU1" + the token, from its own socket
            H->>V: UDP_READY
            H->>V: datagrams: seq + AES-256-GCM, key HKDF "spanly udp s2c", nonce = seq
        end
    end
```

Over Wi-Fi the viewer's ID is the one it proved here, whatever its HELLO says. A device that is
forgotten on the host has its secret deleted and its connections closed, and must pair again.

## Updates

Each release has `spanly-update.txt`: its version and each download's size, SHA-256 and address,
signed with the project's P-256 key. Spanly checks it against the public key built into it
(`packaging/update-key.pem`) before offering anything. How the key is made and kept:
[Releasing](releasing.md#update-signing).

```mermaid
flowchart TD
    when(["Once a day, or Check for Updates…"]) --> fetch["Read the latest release's<br/>spanly-update.txt"]
    fetch --> signed{"Signed with the key<br/>built into this copy?"}
    signed -- "no" --> nothing["Nothing offered"]
    signed -- "yes" --> newer{"Is its version newer<br/>than this copy's?"}
    newer -- "no" --> nothing
    newer -- "yes" --> idle{"Is a device connected?"}
    idle -- "yes" --> later["Asks once none is"]
    idle -- "no" --> ask{"Install and Restart?"}
    ask -- "Later" --> nothing
    ask -- "yes" --> download["Download this system's file"]
    download --> matches{"Size and SHA-256 as<br/>the signed file says?"}
    matches -- "no" --> nothing
    matches -- "yes" --> install["Install over this copy<br/>and open the new version"]
```

A build without the key, or of code between releases, offers no updates.

## Where the secrets are kept

| Side | Where |
|---|---|
| Mac | Spanly's preferences (`com.caigenix.spanly`) |
| Windows | `%APPDATA%\Spanly\settings` |
| Linux | `~/.config/spanly/settings` |
| Device | the Spanly app's own storage, by host ID (up to 8 hosts, the least recently used forgotten first) |

The settings are readable by your user account only (on Linux Spanly keeps the file at mode 0600,
in a folder at 0700). Anyone who copies a device's secret from them can
connect as that device: if that may have happened, *Forget This Device…* and pair it again.

## What the system asks for

| | Mac | Windows | Linux |
|---|---|---|---|
| To show the screen | Screen Recording | nothing | Wayland: the ScreenCast portal, once; X11: nothing |
| To click, type and draw | Accessibility | nothing | Wayland: the RemoteDesktop portal, once; X11: nothing |
| Automatic sound | System Audio Recording Only | | |
| To install | an administrator password only if you can't change the folder Spanly is in | Windows' "make changes" prompt | apt, dnf or polkit |

The releases themselves are signed too: the Mac app with a Developer ID and notarized, and the
Windows program, driver catalog, MSI and setup with Azure Artifact Signing, once those are set up
([Releasing](releasing.md)).
