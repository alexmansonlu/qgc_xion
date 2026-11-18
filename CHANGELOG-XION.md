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
