# XionGCS Changelog

Xion Control ground control station. Fork of QGroundControl (tracking QGC
v5.0.8), built on top of the ACULA GCS work. Repository:
`github.com/alexmansonlu/qgc_xion`, branch `main`.

Versioning: `MAJOR.MINOR.PATCH` of *our* product, independent of the upstream
QGC version we track. ACULA keeps its own history in `CHANGELOG-ACULA.md`.

## Building (Ubuntu 22.04, Qt 6.8.3)

```bash
cmake -B build-xion -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_PREFIX_PATH=$HOME/Qt/6.8.3/gcc_64 \
      -DQT_DIR=$HOME/Qt/6.8.3/gcc_64/lib/cmake/Qt6 \
      -DQGC_CUSTOM_DIR=custom-xion
cmake --build build-xion
./build-xion/Debug/XionGCS
```

`QGC_CUSTOM_DIR` picks the product: `custom-xion` (default), `custom-acula`,
or empty for stock QGroundControl.

---

## v0.1.0 — in progress

**Stage 1: Xion Control branding, running on Ubuntu.**

### Brand layers (new)

- **One source tree, several products.** The brand is chosen at configure time
  with `-DQGC_CUSTOM_DIR=<dir>`. Each brand directory provides its own
  `CustomOverrides.cmake` (app name, organisation, package IDs, icons), a
  `QGCCorePlugin` subclass, and a `brand.qrc` that exposes the same set of
  images under `qrc:/brand/` (`AppIcon`, `ToolbarLogoDark/Light`, `MapMarker`,
  `LogoDark/Light`, `MarkDark/Light`). Shared QML refers only to `/brand/...`,
  so it never names a specific product. (`CMakeLists.txt`)
- **ACULA moved into `custom-acula/`.** Its palette edits, which had been made
  directly in `src/QmlControls/QGCPalette.cc`, now live in
  `AculaCorePlugin::paletteOverride()`. `QGCPalette.cc` is back to upstream.
  ACULA still builds and looks the same: `-DQGC_CUSTOM_DIR=custom-acula`.

### Xion Control brand (`custom-xion/`)

- **App identity:** XionGCS, organisation "XionControl", package and bundle ID
  `com.xixiong.xiongcs`. *These names are placeholders and still need
  confirming.*
- **Palette** taken from the company logo, applied through
  `XionCorePlugin::paletteOverride()`:
  - near-black toolbar `#040707`; grey windows and panels (`#121615`,
    `#1E2322`, `#2C3230`)
  - brand green `#16A751` for branding accents
  - dark green `#0F7A3B` for buttons and highlights. White text on it has
    about 5.4:1 contrast; on the brighter brand green it would only be about
    3.2:1.
  - orange `#F28C28` for small highlights: map buttons, map indicators and the
    mission trajectory line
  - status colours (red, green, yellow and so on) are left at the QGC
    defaults, so warnings keep their usual meaning.
  - Light and dark themes are both defined.
- **Logos and icons** are generated from the company logo (`logo-06.png`):
  app icon (PNG + Windows `.ico`), full logo, square mark, toolbar lockup,
  and dark-theme variants with white ink.
- **Logo at the top right of the fly-view toolbar.** The full XION CONTROL
  lockup shows when there is room. On narrower windows it falls back to the
  square mark, so the logo is always visible. (`FlyViewToolBar.qml`)

### Shared UI changes (all brands)

- Exit buttons (main window and plan view) use the palette's
  `primaryButton` / `primaryButtonText` colours instead of hard-coded red.
  ACULA keeps its red by setting those colours to `#CC2200`.
- Mission geometry lines (polylines, corridor scan, fixed-wing and VTOL
  landing patterns) use the palette's `mapMissionTrajectory` colour instead of
  hard-coded `#be781c`.
- The GCS map marker (`/brand/MapMarker.png`) keeps its aspect ratio.
- The Linux window icon comes from the brand layer (`:/brand/AppIcon.png`).
- The navigation-menu arrow "▼" uses the theme text colour, so it can be seen
  in the light theme.

### Build

- **Fixed a fresh-checkout build failure.** `libevents` was fetched from its
  moving `main` branch. The commit after `077677a` needs MAVLink helpers that
  are newer than our `c_library_v2` (`mavlink_msg_target_field` and others),
  so `receive.h` failed to compile. It is now pinned to `077677a`.
- `ulog_cpp` and `SDL_GameControllerDB` are pinned to fixed commits too
  (`PX4-GPSDrivers` was already pinned), so builds can be reproduced.

### Inherited from ACULA v0.2.3 (work in progress)

- Controller battery level reported over HID (v2 report layout).

### Known issues / not yet done

- Xion currently inherits ACULA behaviour that may not suit it:
  - the extra toolbar indicators
  - the Taiwan no-fly-zone overlay
  - the hidden Joystick setup page
  - MANUAL_CONTROL is suppressed, so a normal gamepad cannot fly the
    vehicle

  These are still to be decided, and the plan is to make them per-brand
  options.
- Android icons and splash screen are still ACULA's (`android/res`).
- Packaging still to do:
  - Ubuntu AppImage (needs `patchelf`)
  - macOS
  - Windows
  - Android
- The units first-run prompt still appears on every fresh settings file.

---

## v0.2.0 — 2026-11-18

**Stage 2: the XionTech MAVLink dialect and the ECM controls.**

### MAVLink dialect

- **XionGCS is built with the XionTech dialect.** `custom-xion/mavlink/xion.xml`
  is the same file the ECM uses (`mav_lib/xion.xml`): `ECM_OBJECT_DETECTIONS`
  (45000) and `ECM_STATUS` (45001). `xion_gcs.xml` wraps it together with
  `all.xml`, so every message stock QGroundControl understands still works,
  and the two ECM messages also show up by name in the MAVLink Inspector.
- The generated headers are committed (`custom-xion/mavlink/generated/`), so a
  build needs no Python. **When `xion.xml` changes, copy the new file in and
  run `custom-xion/mavlink/generate.sh`** (needs `pip install pymavlink lxml`).
  The same script must be run if the pinned MAVLink library
  (`QGC_MAVLINK_GIT_TAG`) is moved.
- A brand layer selects its dialect with `QGC_MAVLINK_DIALECT_DIR` /
  `QGC_MAVLINK_DIALECT` in its `CustomOverrides.cmake`. ACULA and stock builds
  are unchanged. (`src/MAVLink/CMakeLists.txt`)

### ECM status box (fly view, bottom left)

- Shows the link, **Mode** (`system_mode`), **Target ID** (`target_id`, "None"
  for -1) and **Sub-mode** (`engage_mode`: Off / Recover / Follow), from
  `ECM_STATUS`.
- **Link light:** green while messages arrive from the ECM, grey
  "Reconnecting" after 1 s of silence, red "Disconnected" after 10 s. Any
  message from the ECM counts, its heartbeat included.
- **Buttons:** Idle, Detection, Visual Tracking send `MAV_CMD_USER_1` (31010)
  with p1 = mode. The current mode's button is lit and cannot be pressed.
  Start Follow / Start Recover send `MAV_CMD_USER_3` (31012) with p1 = 2 / 1
  and turn into Stop Follow / Stop Recover (p1 = 0) while that sub-mode is
  active. They can only be started when a target is locked (`target_id` is not
  -1) and that target is in the detections being received.
- The box only shows what the ECM reports. A button does not change the
  display by itself; the next `ECM_STATUS` does. A command the ECM refuses
  (`COMMAND_ACK` other than accepted) is shown in the box for 5 s.
- The ECM is whichever system/component sends `ECM_STATUS`; commands go back
  to that address on the same link. It does not need to be the vehicle.
  (`custom-xion/src/XionEcmController.*`, `custom-xion/qml/`)

### Detections on the video

- Boxes from `ECM_OBJECT_DETECTIONS` are drawn on the video, scaled to the
  picture itself (black bars and the crop fit modes are accounted for). The
  locked target is orange, the rest green, with track id, class and
  confidence. Boxes disappear 1 s after the ECM stops sending them.
- **Boxes** button at the top left of the video (both in the small view and
  expanded) hides and shows them. The choice is remembered.
- **Double click a box** to lock that target: `MAV_CMD_USER_2` (31011),
  p1 = track id. **Click empty video** while a target is locked to clear it
  (p1 = -1). Double click on empty video still toggles full screen.
- **Draw Box** button, usable in Visual Tracking mode with the video expanded:
  drag a box on the video and it sends `MAV_CMD_CAMERA_TRACK_RECTANGLE`
  (p1-p4 = top-left x, y and bottom-right x, y, 0-1 of the picture).

### Fly view layout

- The map/video picture-in-picture moved to the **bottom right** for Xion, to
  make room for the ECM box. Its resize, pop-out and hide controls are
  mirrored. Brand layers opt in through three new `QGCFlyViewOptions`:
  `pipOnRight`, `overlayUrl`, `videoOverlayUrl`. ACULA and stock builds keep
  the old layout.

### Test tool

- `custom-xion/tools/fake_ecm.py` pretends to be the ECM over UDP: it sends
  status and moving detections and answers the four commands. Run it next to
  XionGCS to try everything without hardware.
- **Trying it on one PC**, one terminal each:

  ```bash
  # 1. simulated vehicle (optional; needed for full screen video)
  cd ~/xiontech/sitl_ws/src/ardupilot && ./Tools/autotest/sim_vehicle.py -v ArduCopter --console --map
  # 2. fake RTSP camera at rtsp://127.0.0.1:8554/live
  cd ~/mediamtx && ./mediamtx & sleep 1
  ffmpeg -loglevel error -re -f lavfi -i "testsrc2=size=1280x720:rate=30" \
    -c:v libx264 -preset ultrafast -tune zerolatency -b:v 2M -g 30 \
    -f rtsp rtsp://127.0.0.1:8554/live
  # 3. fake ECM
  python3 custom-xion/tools/fake_ecm.py
  # 4. XionGCS (Application Settings > Video: RTSP Video Stream, the URL above)
  ./build-xion/Debug/XionGCS
  ```

### Tested / not tested

- Tested against the fake ECM on a virtual display with a mouse: link light
  states, mode buttons, boxes and their scaling, locking and clearing a
  target, Start/Stop Follow, Draw Box (the rectangle sent matched the drag),
  the Boxes toggle. The ACULA build still compiles and does not pick up the
  Xion dialect.
- Not tested yet: the real ECM, messages forwarded through a flight
  controller, the ECM box in true full screen, touch input, the fake ECM
  together with the simulated vehicle, RTSP video inside XionGCS.

### Known issues / open questions

- Commands are sent once, with no automatic retry. If one is lost on a bad
  link the display simply does not change, and the button has to be pressed
  again.
- While the ECM link is up and boxes are shown, clicks on the expanded video
  go to the ECM functions, so QGroundControl's own click-to-point-gimbal is
  not available there.
- The flight controller may not forward messages 45000 / 45001 (see
  `mav_lib/MAVGEN.md`). If they never arrive through the vehicle's link, the
  ECM needs a direct UDP link to the GCS; XionGCS accepts either.

---

## v0.2.1 — 2026-11-18

**The Avix gimbal: its own UDP/TCP link and on-screen controls.**

### Gimbal link

- XionGCS talks to the Avix gimbal directly, with the gimbal's own protocol
  (*Gimbal Interface Control Document* V1.15, section 1), over a socket of its
  own. Nothing goes through MAVLink. (`custom-xion/src/AvixGimbalController.*`)
- **Frame:** `AB CD`, version `01`, from (`A0` = PC), to (`01` = gimbal),
  sequence, data length, message id, data, checksum (sum of all bytes before
  it, mod 256). Multi-byte values are little-endian.

  | Id | Message | Data |
  |---|---|---|
  | `0x31` | Follow aircraft nose | 1 byte: 1 = follow, 0 = free |
  | `0x32` | Velocity | yaw float, pitch float (deg/s), flags (bit 0 = follow nose) |
  | `0x3A` | Camera | mode 0 (zoom), zoom 0 stop / 1 in / 2 out, focus 0, record 0 |
  | `0xF0` | Gimbal status = heartbeat (received, 10 Hz) | angles, zoom, target, flags |

- **Connects by itself** at start-up and tries again every 5 s until it is
  disabled.
  - TCP: "connected" means the socket is connected.
  - UDP has no connection, so "connected" means the gimbal's heartbeat
    (`0xF0`) is arriving (one within the last 3 s). XionGCS sends nothing to
    ask for it. The UDP socket uses the gimbal's port number on our side too
    (1049 by default), so a far end that sends its heartbeat to that port on
    the GCS reaches us before any button has been pressed. The socket is
    reopened every 5 s while there is no heartbeat.
- **Settings: Application Settings > Avix Gimbal.** Enable/disable, UDP or TCP
  (default UDP), IP address (default `192.168.144.122`), port (default
  `1049`), arrow button speed (default 20 deg/s), restore defaults. A change
  is saved and applied at once. The page also shows the **heartbeat**: whether
  it is arriving and at what rate, and everything in `0xF0` (roll, pitch, yaw,
  both zoom levels, target distance / altitude / latitude / longitude, data
  reception frequency, IMU and axis flags, mode, ranging). Brand layers show the page with the new
  `QGCOptions::showAvixGimbalSettings`; ACULA and stock builds do not.

### ECM status box

- New **AVIX GIMBAL** line with its own light: green "Connected", grey
  "Reconnecting", red "Disconnected" after 10 s without a link, grey
  "Disabled" when switched off in the settings.

### Gimbal buttons

- Third button on the video, **Gimbal**, shows and hides a column of gimbal
  buttons at the right edge, above the picture-in-picture. The choice is
  remembered.
  1. **Follow Nose** (`0x31`): toggles; lit while on. The lit state follows
     the gimbal's status when it sends one.
  2. **Zoom +** and 3. **Zoom −** (`0x3A`): zoom while held, stop on release.
  4. **Four arrows** (`0x32`): turn the gimbal while held at the set speed
     (resent at 10 Hz), zero velocity on release.
- Stop commands are sent twice, because over UDP a lost stop would leave the
  gimbal turning or zooming. Hiding the column or losing the link also stops.

### Test tool

- `custom-xion/tools/fake_gimbal.py` pretends to be the gimbal on UDP and TCP
  port 1049: prints every frame it receives and sends the heartbeat at 10 Hz.
  On the same PC as XionGCS it listens on `127.0.0.2`, so set the IP address
  to `127.0.0.2` in the settings to use it.

### Documentation

- `INSTALL.md`: setting up a new Ubuntu 22.04 machine from nothing (packages,
  Qt 6.8.3, clone, configure, build, run, test without hardware).

### Tested / not tested

- Tested against the fake gimbal on a virtual display: UDP and TCP, the
  frames each button sends, reconnect after the gimbal restarts, the disable
  switch, the lights, the heartbeat shown on the settings page (the lower
  rows of that section were off-screen and not looked at). ACULA still
  builds.
- The package and Qt install commands in `INSTALL.md` were not re-run on a
  clean machine.
- Not tested: the real gimbal or the ECM's port 1049.

### Open questions

- **Arrow directions.** The document does not say which sign is up or right.
  Up is sent as positive pitch and right as positive yaw; if one is reversed
  on the real gimbal, flip `kPitchUpSign` / `kYawRightSign` in
  `AvixGimbalController.h`.
- **UDP status depends on the heartbeat reaching the GCS.** It arrives if the
  far end sends it to the GCS on port 1049, or replies to the address our
  button frames come from. If it does neither, the light stays grey/red
  although the buttons still send.
- While follow-nose is on, the arrows send velocity with the follow-nose flag
  set, so turning does not switch it off. The reference code
  (`gimbal_protocol/avix_sd01.py`) always sends 0 there.


---

## v0.2.2 — 2026-11-30 (first version)

**Gimbal through the ECM's relay, Front button, arrow keys, ECM Setup page.**

### Gimbal link

- **Default port is now `1048`**, the ECM's relay to the gimbal. `1049` is the
  ECM's own protocol. A port already saved in the settings is not changed.
- **Keepalive (UDP only).** The relay sends the gimbal's status only to the
  address it last received a datagram from, and only while that is newer than
  30 s. XionGCS therefore sends a keepalive every second while the link is
  enabled, and one at once when the socket opens. The keepalive is the ICD's
  *Get Gimbal Version* (`0xF2`, section 1.3.14): no data, and the gimbal only
  answers with its version (`0xF1`), which is ignored.
- `KTG_Gimbal_ICD_V1.15_EN.pdf` (the gimbal's interface document) is in the
  repository root.

### Gimbal buttons

- **Front** (`0x33`, go to angle): yaw 0, pitch 0. Sent twice. Follow-nose
  stays as it is. It also stops an arrow that is held.
- **Keyboard arrow keys** turn the gimbal like the on-screen arrows while the
  gimbal buttons are showing: hold to turn, release to stop, two keys for a
  diagonal. Not while a text field or a popup has the keyboard, not with
  Ctrl / Alt / Shift / Meta, and not while Application Settings or another
  tool covers the fly view. Losing window focus stops the gimbal.

### ECM Setup (new page)

- **Application Settings > ECM Setup**: link status, and the times XionGCS
  uses to judge the ECM, in seconds (0.2 to 600): Reconnecting (default 1),
  Disconnected (10), remove the detection boxes (1), show a refused command
  (5). Also the show-detection-boxes switch and restore defaults. Disconnected
  is never shorter than Reconnecting. These are GCS settings only; nothing is
  sent to the ECM. Shown per brand through `QGCOptions::showEcmSetupSettings`.

### Test tool

- `fake_gimbal.py` now behaves like the relay: default port 1048, UDP status
  only to an address heard from within `--addr-timeout` (30 s). It prints
  `0x33` and the keepalives, and answers `0xF2` with `0xF1`. `--gcs` gives the
  old always-send behaviour.
