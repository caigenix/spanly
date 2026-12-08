# Spanly protocol

How Spanly on the computer (macOS, Windows or Linux) and the tablet app talk. The same messages
are used on every transport. The side whose screen is shown is the **host** (the main device):
normally the computer, but an Android device can be one too, sharing its own screen with other
Android devices (see *Android to Android*). The tablet app on the other end is the **viewer**.

- **USB accessory** (preferred). The computer switches the tablet into Android Open Accessory mode
  (manufacturer `caigenix`, model `Spanly`, description: the computer's name as in PAIR, serial:
  its ID in hex, see *Several computers*) and exchanges bulk transfers with the app. These let the
  tablet tell which computer is on the cable before it connects; older computer apps sent
  `Spanly second display` and `spanly` there.
- **Wi-Fi** (optional). The computer listens on port 27184 when "Allow Wi-Fi Connection" is on,
  sends a UDP beacon, and on macOS also advertises `_spanly._tcp` over Bonjour. Traffic is
  encrypted, and only paired tablets can connect, each with its own secret (see *Pairing* and
  *Wi-Fi* below).
The tablet tries them in that order (USB, then Wi-Fi) and moves to USB whenever it appears.
(Computer apps before December 2026 also listened on `127.0.0.1:27183` for a plain TCP link through
`adb reverse`; current ones don't.)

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
that had to skip bytes asks for a fresh start (the tablet re-sends HELLO).

Over USB, a transfer whose size is a multiple of the endpoint's packet size gets a trailing NOP
message instead of a zero-length packet.

## Computer → tablet

| Type | Name | Length | Payload |
|---|---|---|---|
| 0 | NOP | 0 | heartbeat every 0.5 s (USB and Wi-Fi), and padding |
| 1 | SIZE | 8 or 12 | width u32, height u32, codec u32 (0 = H.264, 1 = HEVC); (re)create the decoder |
| 2 | CONFIG | 1–4096 | codec parameter sets (VPS/SPS/PPS) in Annex-B format |
| 3 | FRAME | ≥ 6 | flags u8 (bit 0 = keyframe), frame id u32, one Annex-B access unit |
| 4 | DISPLAY | 1 | 1 = the computer's display awake, 0 = asleep (the tablet may let its screen sleep) |
| 5 | HELLO_REQUEST | 0 | please send HELLO (sent until HELLO arrives, e.g. after the link reopens) |
| 6 | AUDIO | 4–65536 | 48 kHz 16-bit little-endian interleaved stereo PCM (when sound is on) |
| 7 | PAIR | 33–288 | this tablet's own Wi-Fi secret (32 bytes) + the computer's name (UTF-8); **sent only over USB**, once the tablet is paired (see *Pairing*) |
| 8 | SHARE_START | 0 | please show your screen on the computer (the user must agree on the tablet) |
| 9 | SHARE_STOP | 0 | stop showing your screen |
| 29 | UDP_OFFER | 18 | Wi-Fi only: token (16 bytes) + UDP port u16; register there to get the video as datagrams |
| 30 | UDP_READY | 0 | from now on FRAME and CONFIG come over UDP |
| 32 | STREAM_STOP | 0 | the user stopped sharing on the computer: drop the picture and show a "stopped" screen until the next SIZE |
| 33 | IDENTITY | 17–216 | the computer's ID (16 bytes) + its name (UTF-8, as in PAIR); sent right after HELLO, before PAIR, only when HELLO has capability bit 2 (older apps would take it for a damaged stream) |
| 37 | DENIED | 0 | the host's user didn't allow this tablet (USB, Android hosts): the host closes the link and leaves the device alone until it is unplugged |
| 34 | MODE | 3 | mode u8 (0 = extend, 1 = mirror), choices u8 (bit 0 = extend possible, bit 1 = mirror possible), flags u8 (bit 0 = the host is a touch screen: send touches as they are); sent after HELLO and whenever the mode changes, only when HELLO has capability bit 3 |
| 38 | DISPLAY_OPTIONS | 4 | resolution u8 (0 = automatic, 1 = sharpest: all the tablet's pixels, 2 = lightest: half each way), text size u16 (percent: 100, 125, 150, 175 or 200; 0 = the computer's own choice), choices u8 (bit 0 = resolution can be chosen, bit 1 = text size can be chosen); sent after HELLO and whenever they change, only when HELLO has capability bit 4 |
| 26 | MIC_START | 0 | send your microphone (MIC_AUDIO) — the computer plays it into its microphone device ("Spanly Microphone"; on Windows, a virtual audio cable) |
| 27 | MIC_STOP | 0 | stop sending your microphone |
| 20 | REMOTE_POINTER | 9 | action u8 (0 down, 1 move, 2 up, 3 long press), x f32, y f32 |
| 21 | REMOTE_SCROLL | 16 | x, y, dx, dy (f32, fractions of the tablet's screen) |
| 22 | REMOTE_KEY | 2–258 | kind u8 + data: 0 UTF-8 text, 1 Android key code u16, 2 global action u8 (1 back, 2 home, 3 recents) |

## Tablet → computer

| Type | Name | Length | Payload |
|---|---|---|---|
| 0 | NOP | 0 | heartbeat every 0.5 s; on USB, silence for 3 s means the app is gone |
| 10 | TOUCH | 9 | action u8 (0 down, 1 move, 2 up, 3 right-click), x f32, y f32 |
| 11 | HELLO | 12–64 | screen width u32, height u32, dpi u32, capabilities u32 (bit 0 = hardware HEVC, bit 1 = can take video over UDP, bit 2 = understands IDENTITY, bit 3 = understands MODE, bit 4 = understands DISPLAY_OPTIONS), max decode width u32, max decode height u32, tablet ID (16 random bytes, kept by the app), tablet name (UTF-8, ≤ 24 bytes) |
| 12 | ACK | 4 | id of the frame just decoded (implies all earlier frames) |
| 13 | SCROLL | 19 | kind u8 (0 fingers, 1 momentum), phase u8 (1 began, 2 changed, 4 ended), last u8 (1 = gesture over), x f32, y f32, dx f32, dy f32 |
| 14 | ZOOM | 9 | direction i8 (+1 in, −1 out), x f32, y f32 |
| 15 | PEN | 14 | action u8 (0 hover, 1 down, 2 move, 3 up), buttons u8 (bit 0 = barrel button), x f32, y f32, pressure f32 |
| 16 | SHARE_SIZE | 12 | the tablet's shared screen: width u32, height u32, codec u32 (0 = H.264) |
| 17 | SHARE_CONFIG | 1–4096 | its SPS/PPS, Annex-B |
| 18 | SHARE_FRAME | ≥ 2 | flags u8 (bit 0 = keyframe) + one Annex-B access unit |
| 19 | VIEWING | 1 | 1 = the app shows the computer's screen, 0 = it's in the background (the computer stops encoding) |
| 24 | SHARE_AUDIO | 4–65536 | the tablet's own sound while shared: 48 kHz 16-bit little-endian interleaved stereo PCM |
| 25 | MIC_AUDIO | 2–65536 | the tablet's microphone: 48 kHz 16-bit little-endian mono PCM |
| 31 | KEYFRAME_REQUEST | 0 | a video frame sent over UDP was lost: send a keyframe |
| 28 | STANDBY | 16 | tablet ID: this Wi-Fi connection is kept idle while the tablet is on USB (see below) |
| 23 | SHARE_STATUS | 2 | state u8 (0 stopped, 1 sharing, 2 declined), control u8 (1 = the tablet's control service is on) |
| 35 | SET_MODE | 1 | mode u8 (0 = extend, 1 = mirror): the tablet's own choice; the host answers with MODE |
| 39 | SET_DISPLAY_OPTIONS | 3 | resolution u8 + text size u16, as in DISPLAY_OPTIONS: the tablet's own choice; the host answers with DISPLAY_OPTIONS |
| 36 | KEY | 2–258 | as REMOTE_KEY, to a host that is a touch screen (Back, Home, Recents); computers ignore it |

Positions (`x`, `y`) and scroll deltas are fractions of the tablet's video view (0–1). Scroll deltas
are positive when the fingers move right/down.

## Session

1. The tablet connects and sends **HELLO** with its screen size, pixel density, decoder
   capabilities and the largest size its hardware decoder handles at 60 fps.
2. The computer creates a virtual display to match. It encodes at a size that fits the decoder limit,
   in HEVC when the tablet can decode it in hardware.
3. The computer sends **SIZE**, then **CONFIG** and a keyframe **FRAME**; after that, frames as the
   screen changes.
4. The tablet **ACK**s every decoded frame. The computer keeps at most 3 frames unacknowledged, skipping
   captures while the tablet is behind. It stops waiting after 250 ms without an ACK.
5. A repeated **HELLO** (for example after the tablet resynchronised) makes the computer send SIZE and a
   keyframe again.

## Several tablets

The tablet ID in HELLO tells the computer which tablet a connection belongs to. Each tablet gets its
own virtual display, capture and encoder; a tablet that moves from USB to Wi-Fi keeps its display.
The computer's sound, the microphone and "Show …'s Screen on Computer" go to the first tablet
connected; with Sound set to Automatic, each tablet gets the sound of the apps whose frontmost window
is on its display instead (still AUDIO). A HELLO without an ID (older apps) counts as one shared
tablet.

## Rotation

The tablet sends a new **HELLO** when it turns. The computer reshapes the same virtual display
(portrait or landscape), so its windows stay put, and then sends SIZE and a keyframe.

## Extend or mirror

Each tablet has its own mode, kept by the computer under the tablet's ID: **extend** (a virtual
display of its own) or **mirror** (the computer's main display). Either side can change it: the
computer's Mode menu, or the tablet with **SET_MODE**. The host then makes the display again and
sends **MODE**, which also tells the tablet which modes it offers. A tablet seen for the first time
starts in the mode last chosen in the computer's menu. An Android host only mirrors (an app can't
give other apps a second display on Android), so its MODE offers mirror alone.

## Pairing

As with Bluetooth, a tablet and a host connect only once both users have agreed, and then
remember each other: neither asks again until one side forgets the other. The host keeps a list
of its paired tablets, each with **its own** random 32-byte Wi-Fi secret, so one can be forgotten
without the others and no tablet can pass for the host to another. The tablet keeps each host's
secret under the host's ID (up to 8 hosts, the least recently used forgotten first).

- **On the USB cable**, the first time:
  - *the tablet* asks "Connect to …?" before it says HELLO to a host it isn't paired with (known
    from the accessory's description and serial, see *Several computers*); until then it only
    answers heartbeats, so the host keeps the link open. "Not now" leaves the cable alone until
    it is unplugged.
  - *the computer* only ever touches the USB device the user chose ("Use … as a second screen?"
    or the Device menu): that choice is its agreement.
  - *an Android host* asks "Allow …?" when a tablet that isn't paired says HELLO. Until the user
    answers, the tablet gets heartbeats only; "Don't allow" sends **DENIED**.

  Then the host pairs the tablet (by the ID in its HELLO) and sends **PAIR** with that tablet's
  secret. A paired tablet gets PAIR again (the same secret) at each HELLO on the cable.
- **Over Wi-Fi**, with no cable: pairing by code (below). Both users compare a 6-digit code and
  agree on their own screen; then the host sends the tablet a new secret of its own. A computer is
  open to it while its menu's *Paired Devices › Pair a Device over Wi-Fi…* message is up; an
  Android host while its sharing screen is on show.
- **Forgetting** a tablet on the host (one, or all) removes its secret and ends its connections.
  It must then pair again; on the computer it must also be chosen again for the cable.

## Wi-Fi

1. The tablet has its own secret from pairing (above).
2. The tablet finds the computer (its beacon, or Bonjour) and connects over TCP. It sends `"SPW2"`,
   its 16-byte ID (as in HELLO) and a random 16-byte nonce. The computer looks up that tablet's
   secret and answers with its own 16-byte nonce; a tablet that isn't paired gets no answer, and
   its connection is closed. Over Wi-Fi the tablet's ID is the one it proved here, whatever its
   HELLO says.
3. Both derive two keys with HKDF-SHA256 (input: that tablet's secret; salt: client nonce ‖ server
   nonce; info `"spanly c2s"` and `"spanly s2c"`, 32 bytes each).
4. Everything else is records: length u32 + AES-256-GCM(ciphertext ‖ 16-byte tag). The nonce is
   4 zero bytes followed by a big-endian u64 counter per direction. Inside the records are the
   normal messages above.

While on USB, the tablet keeps a second connection open over Wi-Fi: it sends
**STANDBY** instead of HELLO, and after that only answers the computer's heartbeats (a NOP for each
NOP). When the cable comes out it sends HELLO on that connection and the stream carries on over
Wi-Fi straight away. The computer streams on whichever connection the tablet last sent HELLO on.

A peer without the secret fails its first record and is dropped.

Finding the computer: a UDP **beacon** it sends every second to port 27184 while Wi-Fi is allowed
(and on macOS also its Bonjour service): `"SPB1"` + its name (the name from PAIR), and
`"SPB2"` + its ID (16 bytes) + its name, each as an IPv4 broadcast on each network and an IPv6 all-nodes multicast (`ff02::1`) on each interface. The beacon
reaches the tablet where Bonjour may not, e.g. when the computer has joined the tablet's own hotspot
or on IPv6-only phone hotspots; the tablet connects to the address it came from. When several paired
computers are around, the tablet lets the user pick one (it waits 2.5 s after starting to hear every
beacon first). While it shows one computer, a different computer on the USB cable (known by the
accessory's description) takes over only after the user agrees; the same computer on the cable takes
over at once. The computer adapts the video bitrate to the latency it sees in ACKs, and allows 6 frames in flight on Wi-Fi.

### Several computers

Each computer has a random 16-byte **ID**, made once and kept in its settings (forgetting devices
doesn't change it). It goes out in IDENTITY, the `SPB2` beacon and the USB accessory's
serial, so a tablet tells computers apart even when they share a name: it keeps its pairings by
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
- **Wi-Fi**: it listens on TCP 27184 (`SPW2`, as above, each viewer with its own secret) and sends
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
computer's pairing (by the host's ID) and connects with `SPW2`.

## Showing the tablet on the computer

The computer sends **SHARE_START**. The tablet asks the user (Android's screen-capture consent, entire
screen) and answers with **SHARE_STATUS**. It then sends **SHARE_SIZE**, **SHARE_CONFIG** and
**SHARE_FRAME**s from its hardware encoder. Mouse and keyboard input in the computer's window goes back
as **REMOTE_*** messages. The tablet performs them through its accessibility service, which the
user turns on once.

## Video over UDP (Wi-Fi)

TCP holds back everything behind a lost packet, which shows as stutter on a busy Wi-Fi. When the
tablet sets capability bit 1 on a Wi-Fi link, the host sends **UDP_OFFER** with a random token and
its UDP port (27185). The tablet sends `"SPU1"` + token from its own UDP socket, every 250 ms until
**UDP_READY** and every 2 s after that; the host sends the video to where those came from. Only
FRAME and CONFIG move to UDP; everything else stays on the encrypted TCP connection.

Each datagram (at most ~1200 bytes) is `seq u64 BE` + AES-256-GCM(`type u8, id u32, index u16,
count u16, chunk`), nonce = seq, with the key HKDF-SHA256(secret, client nonce ‖ server nonce,
`"spanly udp s2c"`). The tablet reassembles each message from its chunks. When a picture is lost
it drops the following ones and sends **KEYFRAME_REQUEST** (at most every 300 ms) until a keyframe
arrives.
