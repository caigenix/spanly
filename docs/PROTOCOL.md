# Spanly protocol

How Spanly on the computer (macOS, Windows or Linux) and the app on the device talk. The same messages
are used on every transport. The side whose screen is shown is the **host** (the main one):
normally the computer, but an Android device can be one too, sharing its own screen with other
Android devices (see *Android to Android*). The app on the other end is the **viewer**: an Android
device, an iPad or iPhone, or another computer (see *A computer as the viewer*). "Device"
below means any viewer.

- **USB accessory** (Android, preferred). The computer switches the device into Android Open
  Accessory mode (manufacturer `caigenix`, model `Spanly`, description: the computer's name as in
  PAIR, serial: its ID in hex, see *Several computers*) and exchanges bulk transfers with the app.
  These let the device tell which computer is on the cable before it connects.
- **USB to an iPad or iPhone** (preferred for them). The computer reaches the Spanly app on the
  device through Apple's USB multiplexer, `usbmuxd` (see *USB to an iPad or iPhone*).
- **Wi-Fi** (optional). The computer listens on port 27184 when "Allow Wi-Fi Connection" is on,
  sends a UDP beacon, and on macOS also advertises `_spanly._tcp` over Bonjour. Traffic is
  encrypted, and only paired devices can connect, each with its own secret (see *Pairing* and
  *Wi-Fi* below). The same connection works across the internet to an address the user enters
  (see *Connecting by address*).
The device tries them in that order (USB, then Wi-Fi) and moves to USB whenever it appears.

## Framing

Every message, in both directions:

| Bytes | Field |
|---|---|
| 1 | marker `0x5A` |
| 1 | type |
| 4 | payload length, big-endian |
| n | payload |

All integers are big-endian; floats are IEEE-754 `float32`, big-endian.

A reader accepts a header only if the marker matches **and** the length is plausible for that type
(see the tables below). Otherwise it drops one byte and tries again. That way it resynchronises
after a reconnect, when stale bytes from an earlier session can still be in the USB pipe. A reader
that had to skip bytes asks for a fresh start (the device re-sends HELLO).

Where a field below lists its choices (an action, a mode, a state), the computer ignores a message
that holds any other number, and leaves a finger with one out of TOUCHES.

Over USB, a transfer whose size is a multiple of the endpoint's packet size gets a trailing NOP
message instead of a zero-length packet.

## Computer → device

| Type | Name | Length | Payload |
|---|---|---|---|
| 0 | NOP | 0 | heartbeat every 0.5 s (USB and Wi-Fi), and padding |
| 1 | SIZE | 8 or 12 | width u32, height u32, codec u32 (0 = H.264, 1 = HEVC); (re)create the decoder |
| 2 | CONFIG | 1–4096 | codec parameter sets (VPS/SPS/PPS) in Annex-B format |
| 3 | FRAME | ≥ 6 | flags u8 (bit 0 = keyframe), frame id u32, one Annex-B access unit |
| 44 | FRAME_PART | ≥ 6 | flags u8 (bit 0 = keyframe, bit 1 = the frame's last part), frame id u32, part u8 (from 0), whole NAL units: a frame sent as the encoder makes each slice (see "Sending slices early"); the last part may be empty |
| 4 | DISPLAY | 1 | 1 = the computer's display awake, 0 = asleep (the device may let its screen sleep) |
| 5 | HELLO_REQUEST | 0 | please send HELLO (sent until HELLO arrives, e.g. after the link reopens) |
| 6 | AUDIO | 1–1275 | one Opus packet: 10 ms of the computer's sound, 48 kHz stereo (when sound is on; see "Sound") |
| 7 | PAIR | 33–288 | this device's own Wi-Fi secret (32 bytes) + the computer's name (UTF-8); **sent only over USB**, once the device is paired (see *Pairing*) |
| 8 | SHARE_START | 0 | please show your screen on the computer (the user must agree on the device) |
| 9 | SHARE_STOP | 0 | stop showing your screen |
| 29 | UDP_OFFER | 18 | Wi-Fi only: token (16 bytes) + UDP port u16; register there to get the video as datagrams |
| 30 | UDP_READY | 0 | from now on FRAME, CONFIG and AUDIO come over UDP (again, after UDP_LOST) |
| 32 | STREAM_STOP | 0 | the user stopped sharing on the computer: drop the picture and show a "stopped" screen until the next SIZE |
| 33 | IDENTITY | 17–216 | the computer's ID (16 bytes) + its name (UTF-8, as in PAIR); sent right after HELLO, before PAIR, only when HELLO has capability bit 2 (older apps would take it for a damaged stream) |
| 37 | DENIED | 0 | the host's user didn't allow this device (USB, Android hosts): the host closes the link and leaves the device alone until it is unplugged |
| 34 | MODE | 3 | mode u8 (0 = extend, 1 = mirror), choices u8 (bit 0 = extend possible, bit 1 = mirror possible), flags u8 (bit 0 = the host is a touch screen: send the first finger as it is, TOUCH; bit 1 = the host takes every finger as it is: send TOUCHES instead of gestures, see *Input*); sent after HELLO and whenever the mode changes, only when HELLO has capability bit 3 |
| 38 | DISPLAY_OPTIONS | 5 | resolution u8 (0 = automatic, 1 = sharpest: all the device's pixels, 2 = lightest: half each way), text size u16 (percent: 100, 125, 150, 175 or 200; 0 = the computer's own choice), frame rate u8 (0 = automatic, else frames per second: 30, 60, 90 or 120; see *Frame rate*), choices u8 (bit 0 = resolution can be chosen, bit 1 = text size can be chosen, bit 2 = frame rate can be chosen); sent after HELLO and whenever they change, only when HELLO has capability bit 4 |
| 26 | MIC_START | 0 | send your microphone (MIC_AUDIO) — the computer plays it into its microphone device ("Spanly Microphone"; on Windows, a virtual audio cable) |
| 27 | MIC_STOP | 0 | stop sending your microphone |
| 20 | REMOTE_POINTER | 9 | action u8 (0 down, 1 move, 2 up, 3 long press), x f32, y f32 |
| 21 | REMOTE_SCROLL | 16 | x, y, dx, dy (f32, fractions of the device's screen) |
| 22 | REMOTE_KEY | 2–258 | kind u8 + data: 0 UTF-8 text, 1 Android key code u16, 2 global action u8 (1 back, 2 home, 3 recents) |

## Device → computer

| Type | Name | Length | Payload |
|---|---|---|---|
| 0 | NOP | 0 | heartbeat every 0.5 s; on USB, silence for 3 s means the app is gone |
| 10 | TOUCH | 9 | action u8 (0 down, 1 move, 2 up, 3 right-click), x f32, y f32 |
| 11 | HELLO | 44–68 | screen width u32, height u32, dpi u32, capabilities u32 (bit 0 = hardware HEVC, bit 1 = can take video over UDP, bit 2 = understands IDENTITY, bit 3 = understands MODE, bit 4 = understands DISPLAY_OPTIONS), max decode width u32, max decode height u32, refresh rate u32 (the screen's highest, in Hz), device ID (16 random bytes, kept by the app), device name (UTF-8, ≤ 24 bytes) |
| 12 | ACK | 4 | id of the frame just decoded (implies all earlier frames) |
| 13 | SCROLL | 19 | kind u8 (0 fingers, 1 momentum), phase u8 (1 began, 2 changed, 4 ended), last u8 (1 = gesture over), x f32, y f32, dx f32, dy f32 |
| 14 | ZOOM | 9 | direction i8 (+1 in, −1 out), x f32, y f32 |
| 15 | PEN | 22 | action u8 (0 hover, 1 down, 2 move, 3 up, 4 out of range), buttons u8 (bit 0 = barrel button, bit 1 = eraser), x f32, y f32, pressure f32 (0–1), tilt x f32, tilt y f32 (degrees, −90 to 90; see *Input*) |
| 16 | SHARE_SIZE | 12 | the device's shared screen: width u32, height u32, codec u32 (0 = H.264) |
| 17 | SHARE_CONFIG | 1–4096 | its SPS/PPS, Annex-B |
| 18 | SHARE_FRAME | ≥ 2 | flags u8 (bit 0 = keyframe) + one Annex-B access unit |
| 19 | VIEWING | 1 | 1 = the app shows the computer's screen, 0 = it's in the background or holding the picture back (the computer stops encoding); sent whenever it changes and again after each HELLO. One that comes before the first HELLO counts from that HELLO on |
| 24 | SHARE_AUDIO | 4–65536 | the device's own sound while shared: 48 kHz 16-bit little-endian interleaved stereo PCM |
| 25 | MIC_AUDIO | 2–65536 | the device's microphone: 48 kHz 16-bit little-endian mono PCM |
| 31 | KEYFRAME_REQUEST | 0 | a video frame sent over UDP was lost (and couldn't be rebuilt): send a keyframe |
| 43 | UDP_LOST | 0 | nothing has come over UDP for 1.5 s: send the video and sound over TCP until the device hears the host's pings again |
| 28 | STANDBY | 16 | device ID: this Wi-Fi connection is kept idle while the device is on USB (see below) |
| 23 | SHARE_STATUS | 2 | state u8 (0 stopped, 1 sharing, 2 declined), control u8 (1 = the device's control service is on) |
| 35 | SET_MODE | 1 | mode u8 (0 = extend, 1 = mirror): the device's own choice; the host answers with MODE |
| 39 | SET_DISPLAY_OPTIONS | 4 | resolution u8 + text size u16 + frame rate u8, as in DISPLAY_OPTIONS: the device's own choice; the host answers with DISPLAY_OPTIONS (a Linux host has no lightest resolution: it answers automatic) |
| 36 | KEY | 2–258 | kind u8 + data: 0 UTF-8 text to type; 1 Android key code u16 and 2 global action u8 (1 back, 2 home, 3 recents), for a host that is a touch screen; 3 a keyboard key: pressed u8 (1 down, 0 up) + USB HID usage u16 (keyboard page 0x07), for computers (see *Input*) |
| 40 | MOUSE | 10 | a mouse or touchpad on the device: action u8 (0 move, 1 button down, 2 button up), button u8 (0 left, 1 right, 2 middle, 3 back, 4 forward), x f32, y f32 |
| 41 | WHEEL | 16 | x f32, y f32, dx f32, dy f32: a mouse wheel or touchpad scroll, in notches (fractions for touchpads); dy > 0 = wheel turned away from the user, dx > 0 = to the right |
| 42 | TOUCHES | 11–101 | every finger as it is, for a host whose MODE has flag bit 1: count u8 (1–10), then per finger: id u8, action u8 (0 down, 1 move, 2 up, 3 cancel), x f32, y f32 |

Positions (`x`, `y`) and scroll deltas are fractions of the device's video view (0–1). Scroll deltas
are positive when the fingers move right/down.

## Session

1. The device connects and sends **HELLO** with its screen size, pixel density, decoder
   capabilities, the largest size its hardware decoder handles at 60 fps and its screen's refresh
   rate.
2. The computer creates a virtual display to match. It encodes at a size that fits the decoder limit,
   in HEVC when the device can decode it in hardware.
3. The computer sends **SIZE**, then **CONFIG** and a keyframe **FRAME**; after that, frames as the
   screen changes.
4. The device **ACK**s every decoded frame. The computer keeps at most 3 frames unacknowledged, skipping
   captures while the device is behind. It stops waiting after 250 ms without an ACK.
5. A repeated **HELLO** (for example after the device resynchronised) makes the computer send SIZE and a
   keyframe again.

## Several devices

The device ID in HELLO tells the computer which device a connection belongs to. Each device gets its
own virtual display; a device that moves from USB to Wi-Fi keeps its display. Devices showing the
same display at the same size, frame rate and codec (mirroring the main screen, say) share one
capture and encoder, and so get the same pictures, at the pace of the slowest.
The computer's sound, the microphone and "Show …'s Screen on Computer" go to the first device
connected; with Sound set to Automatic, each device gets the sound of the apps whose frontmost window
is on its display instead (still AUDIO). A HELLO without an ID (older apps) counts as one shared
device.

## Rotation

The device sends a new **HELLO** when it turns. The computer reshapes the same virtual display
(portrait or landscape), so its windows stay put, and then sends SIZE and a keyframe.

## Extend or mirror

Each device has its own mode, kept by the computer under the device's ID: **extend** (a virtual
display of its own) or **mirror** (the computer's main display). Either side can change it: the
computer's Mode menu, or the device with **SET_MODE**. The host then makes the display again and
sends **MODE**, which also tells the device which modes it offers. A device seen for the first time
starts in the mode last chosen in the computer's menu. An Android host only mirrors (an app can't
give other apps a second display on Android), so its MODE offers mirror alone; so does a Linux
computer on X11, which has no virtual monitors.

## Pairing

As with Bluetooth, a device and a host connect only once both users have agreed, and then
remember each other: neither asks again until one side forgets the other. The host keeps a list
of its paired devices, each with **its own** random 32-byte Wi-Fi secret, so one can be forgotten
without the others and no device can pass for the host to another. The device keeps each host's
secret under the host's ID (up to 8 hosts, the least recently used forgotten first).

- **On the USB cable**, the first time:
  - *the device* asks "Connect to …?" before it says HELLO to a host it isn't paired with (known
    from the accessory's description and serial, see *Several computers*); until then it only
    answers heartbeats, so the host keeps the link open. "Not now" leaves the cable alone until
    it is unplugged.
  - *the computer* only ever touches the USB device the user chose ("Use … as a second screen?"
    or the Device menu): that choice is its agreement.
  - *an Android host* asks "Allow …?" when a device that isn't paired says HELLO. Until the user
    answers, the device gets heartbeats only; "Don't allow" sends **DENIED**.

  Then the host pairs the device (by the ID in its HELLO) and sends **PAIR** with that device's
  secret. A device paired on the cable gets PAIR again (the same secret) at each HELLO there. A
  computer knows it by its ID and its USB serial number together: a device it paired another way
  (by code, or as another USB device) is asked about on the cable as a new one is, and PAIR brings
  it a new secret.
- **Over Wi-Fi**, with no cable: pairing by code (below). Both users compare a 6-digit code and
  agree on their own screen; then the host sends the device a new secret of its own. A computer is
  open to it while its menu's *Paired Devices › Pair a Device over Wi-Fi…* message is up; an
  Android host while its sharing screen is on show.
- **Forgetting** a device on the host (one, or all) removes its secret and ends its connections.
  It must then pair again; on the computer it must also be chosen again for the cable.

## Wi-Fi

1. The device has its own secret from pairing (above).
2. The device finds the computer (its beacon, Bonjour, or an address the user entered) and
   connects over TCP. It sends `"SPW3"`, its 16-byte ID (as in HELLO) and a random 16-byte nonce.
   The computer looks up that device's secret and answers with its own 16-byte ID and its 16-byte
   nonce; a device that isn't paired gets no answer, and its connection is closed. The device
   takes the secret of the host with that ID (it closes the connection if it isn't paired with
   it): that is how a device connecting to an address learns which of its hosts is there. The ID
   isn't trusted until the first record opens with keys made from that host's secret. Over Wi-Fi
   the device's ID is the one it proved here, whatever its HELLO says.
3. Both derive two keys with HKDF-SHA256 (input: that device's secret; salt: client nonce ‖ server
   nonce; info `"spanly c2s"` and `"spanly s2c"`, 32 bytes each).
4. Everything else is records: length u32 + AES-256-GCM(ciphertext ‖ 16-byte tag). The nonce is
   4 zero bytes followed by a big-endian u64 counter per direction. Inside the records are the
   normal messages above.

While on USB, the device keeps a second connection open over Wi-Fi: it sends
**STANDBY** instead of HELLO, and after that only answers the computer's heartbeats (a NOP for each
NOP). When the cable comes out it sends HELLO on that connection and the stream carries on over
Wi-Fi straight away. The computer streams on whichever connection the device last sent HELLO on.

A peer without the secret fails its first record and is dropped. A device has 5 s from connecting
to send that record, of at most 64 KiB; the computer keeps up to 64 connections that haven't sent
one, and closes any more at once.

Finding the computer: a UDP **beacon** it sends every second to port 27184 while Wi-Fi is allowed
(and on macOS also its Bonjour service): `"SPB1"` + its name (the name from PAIR), and
`"SPB2"` + its ID (16 bytes) + its name, each as an IPv4 broadcast on each network and an IPv6 all-nodes multicast (`ff02::1`) on each interface. The beacon
reaches the device where Bonjour may not, e.g. when the computer has joined the device's own hotspot
or on IPv6-only phone hotspots; the device connects to the address it came from. When several paired
computers are around, the device lets the user pick one (it waits 2.5 s after starting to hear every
beacon first). While it shows one computer, a different computer on the USB cable (known by the
accessory's description) takes over only after the user agrees; the same computer on the cable takes
over at once. The computer adapts the video bitrate to the latency it sees in ACKs, and allows 6 frames in flight on Wi-Fi.

### Several computers

Each computer has a random 16-byte **ID**, made once and kept in its settings (forgetting devices
doesn't change it). It goes out in IDENTITY, the `SPB2` beacon and the USB accessory's
serial, so a device tells computers apart even when they share a name: it keeps its pairings by
ID, finds each computer only by its `SPB2` beacon (by name, another computer of that name could
answer), shows the address next to names that repeat, and waits 10 s before trying a computer
again whose Wi-Fi session ended before anything arrived (e.g. a secret it no longer knows).
Pairings with computer apps that send no ID are kept and found by name (`SPB1`, Bonjour), and take
the ID once that computer sends one.

## Android to Android

An Android device can be the host: "Share this screen" in the app. It speaks the host side of
everything above, with these differences:

- **The picture** is its whole screen (MediaProjection, after the user agrees), H.264, encoded once
  for every viewer, at most 1920 pixels on the long side and within each viewer's decoder limits.
  It sends MODE with mirror only and flag bit 0: the viewer then sends the first finger (or the pen)
  as it is, TOUCH down, move, up, and the host plays it as a real swipe through its accessibility
  service; KEY carries Back, Home and Recents. Older viewers' mouse-style gestures (SCROLL, a right
  click as a long press) work too.
- **USB**: the host is the USB host (USB-C to USB-C, or OTG; on the host choose *USB controlled by:
  This device*). It switches the viewer into accessory mode with the same strings a computer sends
  (manufacturer `caigenix`, model `Spanly`, its name and ID), asks its user before a viewer that
  isn't paired sees anything, and then sends PAIR as a computer does (see *Pairing*).
  Its transfers that end on a packet boundary get a trailing NOP, as the computer's do.
- **Wi-Fi**: it listens on TCP 27184 (`SPW3`, as above, each viewer with its own secret) and sends
  the `SPB2` beacon. While its sharing screen is open it also sends `SPB3` + ID (16 bytes) + name:
  open to **pairing by code**, for viewers that were never plugged in.

### Pairing by code

Computers pair this way too (*Pair a Device over Wi-Fi…*, which sends `SPB3` while its message is
up). The viewer connects to TCP 27184 and sends `"SPP1"`; then, with no encryption yet (u16 and u8
lengths, big-endian):

| From | Bytes |
|---|---|
| viewer | u16 length + its P-256 public key (X.509), its ID (16), u8 length + its name |
| host | commitment: SHA-256 of `"spanly commit"`, the host's public key and a 16-byte nonce |
| viewer | its 16-byte nonce |
| host | u16 length + its public key, its nonce (16), its ID (16), u8 length + its name |
| viewer | u8 answer: 1 = the user saw the same code and agreed |
| host | u8 0, or u8 1 + AES-256-GCM(key, nonce 0, the viewer's own new 32-byte secret), 48 bytes |

Each SHA-256 here hashes its parts each preceded by its length as u16. Both sides show a 6-digit
code: the first 4 bytes of SHA-256(`"spanly code"`, viewer key, host key, viewer nonce, host
nonce, viewer ID, viewer name, host ID, host name), as a big-endian u32, modulo 1 000 000. The key
is HKDF-SHA256(ECDH shared secret, viewer nonce ‖ host nonce, `"spanly pair"`). The user checks
the codes match and agrees on both devices. Because the host commits before it sees the viewer's
nonce, a device in the middle gets one guess in a million. The viewer keeps the secret like a
computer's pairing (by the host's ID) and connects with `SPW3`.

## Showing the device on the computer

The computer sends **SHARE_START**. The device asks the user (Android's screen-capture consent, entire
screen) and answers with **SHARE_STATUS**. It then sends **SHARE_SIZE**, **SHARE_CONFIG** and
**SHARE_FRAME**s from its hardware encoder. Mouse and keyboard input in the computer's window goes back
as **REMOTE_*** messages. The device performs them through its accessibility service, which the
user turns on once: while it is off, the device explains what it does and asks right after the
screen-capture consent, and only on Agree opens Accessibility settings (Google Play's disclosure).

## Video over UDP (Wi-Fi)

TCP holds back everything behind a lost packet, which shows as stutter on a busy Wi-Fi. When the
device sets capability bit 1 on a Wi-Fi link, the host sends **UDP_OFFER** with a random token and
its UDP port (27185). The device sends `"SPU1"` + token from its own UDP socket every 250 ms, and
the host answers each one with a **ping**: `seq u64 BE` + the tag of an empty AES-256-GCM message
(the key and nonce below). Once a ping gets through, the device sends `"SPU1"` + token + `01` at
once and every 500 ms after: UDP works both ways, so the host sends **UDP_READY** and from then on
the video and sound go to where those came from. Only FRAME, FRAME_PART, CONFIG and AUDIO move to UDP;
everything else stays on the encrypted TCP connection.

UDP comes first: the host holds the video and sound for up to 0.5 s after UDP_OFFER (on a working
Wi-Fi, UDP is ready in a few round trips) and only then sends them over TCP. When nothing at all,
pings included, has come over UDP for 1.5 s, the device sends **UDP_LOST** over TCP and goes back
to registering every 250 ms; the host sends the video and sound over TCP again, and over UDP once
the device hears its pings (another UDP_READY). After each switch, and after a picture dropped
while waiting, the host sends no picture until a keyframe, which it makes at once.

Each datagram (at most ~1200 bytes) is `seq u64 BE` + AES-256-GCM(`type u8, id u32, length u32,
block u16, index u8, parity u8, shard`), nonce = seq, with the key HKDF-SHA256(secret, client
nonce ‖ server nonce, `"spanly udp s2c"`). The sound's datagrams count their seq from 2⁶³ and the
rest from 1, so no nonce is used twice. Each AUDIO is a message of its own, with `id` counting
them from 1. Each message carries parity, so the device rebuilds lost
datagrams without asking for anything. When a picture still can't be rebuilt it drops the following
ones and sends **KEYFRAME_REQUEST** (at most every 300 ms) until a keyframe arrives.

### Error correction

- The message (`length` bytes) is cut into data shards of 1150 bytes (the last may be shorter),
  N = ⌈length / 1150⌉, at least 1. They go in B = ⌈N / 64⌉ blocks as even as they come: block b
  has ⌊N / B⌋ shards, one more if b < N mod B, starting where the blocks before it end.
- After a block's k data shards (`index` 0 to k − 1) come its `parity` shards (`index` k to
  k + parity − 1), each as long as the block's first data shard. Shorter data shards count as
  padded with zeros.
- Parity j = Σᵢ C(k, j, i) · shard i over GF(2⁸) with the polynomial 0x11D, where
  C(k, j, i) = 1 / (i XOR (k + j)): a Cauchy matrix, so any k of a block's shards give back its
  data (systematic Reed-Solomon).
- The device needs k of each block's datagrams, data or parity; with every data shard in hand it
  doesn't wait for the parity. Only when a block can't be rebuilt is the picture lost, as above.

The host starts at about 15% parity (⌈0.15 k⌉ per block, at least 1) and adds 10 points for each
KEYFRAME_REQUEST, up to 50%, coming back down 2.5 points every 2 s without one. An AUDIO packet is
one shard, so its one parity shard is a copy of it: either datagram brings the sound.

### Sending slices early

Where the computer's encoder can cut a picture into slices as it encodes (Windows hardware H.264
encoders that support slice output: 4 slices of macroblock rows), the host sends each slice as a
**FRAME_PART** as soon as it comes out, so the network carries the top of the picture while the
encoder is still on the bottom. The device joins a frame's parts in order and decodes the frame when
the part with bit 1 arrives; a missing part loses the frame as above. Over UDP each part is a message
of its own (its own `id`). Other encoders send whole FRAMEs.

## Sound

AUDIO is Opus (RFC 6716) in its restricted low-delay mode (CELT only): 48 kHz stereo, one 10 ms
frame per packet, variable rate up to 128 kbit/s. That is about 0.1 Mbit/s against 1.5 Mbit/s for
the same sound as PCM, and adds 2.5 ms of look-ahead. It is the same on USB and over TCP, so there
is one format to decode. Over UDP, a packet lost with its copy is 10 ms the device fills in (Opus's
loss concealment where it has it, otherwise silence). SHARE_AUDIO and MIC_AUDIO stay PCM.

## Input

Touches become the gestures in the tables above (TOUCH, SCROLL, ZOOM), unless the host asks for
fingers as they are: an Android host (MODE flag bit 0) takes the first finger as TOUCH down, move
and up; a Windows computer with *Touch Input* set to *Windows Touch* (MODE flag bit 1) takes every
finger as **TOUCHES**, one message per change, with each finger's id kept from its down to its up,
and plays them as real touches (so Windows' own pinch, edge swipes and touch keyboard work).

**Pen.** A stylus goes as **PEN**, never as fingers. Hover (action 0) moves the pointer; out of
range (4) tells the host the pen has left, so it can end the device-proximity a drawing app expects.
Tilt follows W3C Pointer Events: tilt x is the angle between the pen and the screen's normal in the
plane of the x axis, positive when the top of the pen leans right; tilt y likewise for the y axis,
positive when it leans down (toward the user). Eraser (buttons bit 1) is the pen's eraser end, or
its eraser button. macOS plays PEN as device events with pressure and tilt; Windows as a pen
(pressure, tilt, barrel button, eraser); Linux as a mouse (the desktop portal has no pen).

**Palm rejection.** While a pen is in range, and for 0.5 s after it leaves, the device ignores
fingers: a hand resting on the screen while drawing clicks and scrolls nothing. Touches the system
marks as a palm are never sent.

**Mouse and keyboard on the device.** A mouse or touchpad on the device goes as **MOUSE** and
**WHEEL**, at the pointer's position on the picture. The host's own cursor shows in the picture,
as on a monitor (with its text and resize shapes), and the viewer hides its own pointer over it;
during touch gestures the host leaves the cursor out instead. A keyboard goes as **KEY** kind 3: each key
down and up as its USB HID usage (keyboard page, e.g. 0x04 = A, 0xE0–0xE7 the modifiers), whatever
the keyboard's layout: the computer applies its own layout, as for its own keyboard. The computer
keeps modifiers pressed between a key's down and up. Text from an on-screen keyboard goes as KEY
kind 0 (the computer types it as it is).

### Input over UDP

Once UDP works (the device hears the host's pings), the device sends every input message (TOUCH,
SCROLL, ZOOM, PEN, KEY, MOUSE, WHEEL, TOUCHES) both over TCP, as always, and as a datagram to the
host's UDP port from the socket it registered from: `seq u64 BE` + AES-256-GCM(`first u32, count
u8`, then for each message `type u8, length u16, payload`), nonce = seq (from 1), key
HKDF-SHA256(secret, client nonce ‖ server nonce, `"spanly udp c2s"`). Input messages are numbered
from 0 in the order the device makes them, the same order they go on TCP; `first` is the number of
the datagram's first message. Each datagram carries the newest input and the two before it, so one
lost datagram costs nothing. The host plays each number once, in order, from whichever path brings
it first, and holds one that comes early until the ones before it arrive; TCP brings everything in
the end, so a lost "up" never sticks.

## Frame rate

The host captures and encodes at the frame rate chosen for that device (DISPLAY_OPTIONS),
at most its screen's refresh rate (HELLO). **Automatic** (0) is 60 frames per second, or 30 while
the computer runs on battery; a chosen rate holds on battery too. The virtual display refreshes at
least as often as the chosen rate. The device offers only the rates its screen can show.

## USB to an iPad or iPhone

The Spanly app on an iPad or iPhone listens on TCP port **27186** on the device while it is open.
The computer reaches that port through Apple's USB multiplexer (`usbmuxd`: built into macOS; the
Apple Devices app or iTunes on Windows, which serves it on `127.0.0.1:27015`; the `usbmuxd` package
on Linux, at `/var/run/usbmuxd`), whose protocol is plist messages (`Listen` for devices arriving
and leaving, `Connect` to a device's port). The device must trust the computer (iOS asks once).

The connection carries the messages above unencrypted, as the USB accessory does:

1. The computer connects and sends **IDENTITY** at once (its ID and name), so the device knows
   which computer is on the cable before it says anything.
2. The device asks its user "Connect to …?" before saying HELLO to a computer it isn't paired with
   (as on Android). Until then it answers heartbeats only.
3. The computer asks its own user "Use … as a second screen?" the first time an iPad or iPhone it
   hasn't paired on the cable says HELLO; "Don't allow" sends **DENIED**, and that device is left
   alone until it is unplugged. Then the computer pairs it and sends **PAIR**, as over the USB
   accessory, and the device can use Wi-Fi from then on.

## Connecting by address

A device can connect to an address the user enters (a host name or IP address, with an optional
`:port`, 27184 by default) instead of one found nearby: through a VPN such as Tailscale, or a port
forwarded to the computer. It is the Wi-Fi connection above (`SPW3`), so only a paired device gets
in, and the host's ID in the handshake tells the device which of its hosts answered. Video stays on
TCP unless UDP port 27185 reaches the computer too. The device remembers the address for that host
and tries it again when the host isn't found nearby.

## A computer as the viewer

Spanly on a computer can be the viewer of another computer (its menu's *Show Another Computer's
Screen*): it speaks the device's side of this protocol over Wi-Fi, after pairing by code. Its HELLO
gives the size of the screen its window opens on (in pixels) and its DPI, capabilities bits 2, 3
and 4, and bit 0 where it decodes HEVC in hardware. It shows the picture in a window, full screen by
default, and sends its own mouse and keyboard as **MOUSE**, **WHEEL** and **KEY** kind 3 while the
window has focus. It keeps its pairings, by host ID, as a device does.
