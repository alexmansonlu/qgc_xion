# Installing and building XionGCS on Ubuntu 22.04

For whoever sets up a new machine (a person, or Claude working on that
machine). It covers a fresh Ubuntu 22.04 x86_64 PC: tools, Qt, getting the
source, building, running, and a test without hardware.

What was actually done on the development PC and what was not is marked.
The build itself (sections 4-6) is what runs there every day. The install
commands in sections 1-2 were **not** re-run on a clean machine; they are the
upstream QGroundControl scripts plus what that PC has installed.

## What you end up with

- Source in `~/xiontech/qgc_xion` (any path works).
- Qt 6.8.3 in `~/Qt/6.8.3/gcc_64`.
- The app at `build-xion/Debug/XionGCS`.

## Hard requirements

| What | Version | Why |
|---|---|---|
| Ubuntu | 22.04, x86_64 | what the development PC runs |
| Qt | **exactly 6.8.3** | `CMakeLists.txt` refuses any other version |
| CMake | **3.25 or newer** | Ubuntu 22.04's apt has 3.22, which is too old |
| Ninja | any recent | |
| GCC | 11 (Ubuntu default) | |
| GStreamer | 1.20 (Ubuntu default) + dev packages | video (RTSP / UDP) |
| Internet during the first configure | | CMake downloads dependencies (MAVLink, SDL, ...) |

Python is **not** needed to build. It is only needed for the test tools and
for regenerating the MAVLink dialect (section 8).

---

## 1. System packages

The repository carries the upstream script. Clone first (section 3) if you
want to use it, or install the same packages by hand.

```bash
sudo bash tools/setup/install-dependencies-debian.sh
```

It installs the compiler, the X11/xcb development packages Qt needs, the
GStreamer development packages and plugins, and speech packages.

- If apt reports a package that does not exist on 22.04, remove that one name
  from the command and run the rest. None of the optional ones are needed to
  compile.
- The script also installs apt's CMake 3.22. That one is too old; the next
  step puts a newer one in front of it.

Newer CMake and Ninja, for this user only:

```bash
python3 -m pip install --user cmake ninja
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
export PATH="$HOME/.local/bin:$PATH"
cmake --version      # must print 3.25 or newer
```

(The development PC has CMake 4.4.0 and Ninja 1.13 installed this way.)

Serial ports (only needed for a USB telemetry radio; UDP/TCP links work
without it). Log out and in again afterwards:

```bash
sudo usermod -aG dialout "$USER"
sudo apt remove --purge modemmanager -y
```

## 2. Qt 6.8.3

Two ways. Both must end with `~/Qt/6.8.3/gcc_64/bin/qmake` existing.

**A. Qt online installer** (how the development PC was set up). Download it
from qt.io, log in with a Qt account, choose a custom installation, Qt 6.8.3,
and tick: Desktop (gcc 64-bit), Qt 5 Compatibility Module, Qt Shader Tools,
and under Additional Libraries: Charts, Connectivity, Image Formats, Location,
Multimedia, Positioning, Quick 3D, Sensors, Serial Port, Speech. Install to
`~/Qt`.

**B. Command line, no account** (same module list as
`tools/setup/install-qt-debian.sh`; not tried on the development PC):

```bash
python3 -m pip install --user aqtinstall
aqt install-qt linux desktop 6.8.3 linux_gcc_64 -O ~/Qt \
    -m qtcharts qtlocation qtpositioning qtspeech qt5compat qtmultimedia \
       qtserialport qtimageformats qtshadertools qtconnectivity qtquick3d qtsensors
ls ~/Qt/6.8.3/gcc_64/bin/qmake
```

If the last line fails, look at what `aqt` created under `~/Qt/6.8.3/` and use
that directory in place of `gcc_64` in section 4.

## 3. Get the source

The repository is private: `https://github.com/alexmansonlu/qgc_xion.git`,
branch `main`. Git needs credentials for it. Either works:

- `sudo apt install gh && gh auth login` (then git uses it), or
- a personal access token typed as the password when git asks, or
- an SSH key added to the GitHub account, with the `git@github.com:` URL.

```bash
mkdir -p ~/xiontech && cd ~/xiontech
git clone --recurse-submodules https://github.com/alexmansonlu/qgc_xion.git
cd qgc_xion
```

- `--recurse-submodules` is required. It fetches
  `src/FirmwarePlugin/APM/ArduPilot-Parameter-Repository`, which is compiled
  into the app. If it was forgotten: `git submodule update --init --recursive`.
- Do not make a shallow clone (`--depth`). The version shown in the app comes
  from `git describe`, which needs the tags.

## 4. Configure

Run from the repository root:

```bash
cmake -B build-xion -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_PREFIX_PATH=$HOME/Qt/6.8.3/gcc_64 \
      -DQT_DIR=$HOME/Qt/6.8.3/gcc_64/lib/cmake/Qt6 \
      -DQGC_CUSTOM_DIR=custom-xion
```

- `QGC_CUSTOM_DIR=custom-xion` selects the Xion Control product. The same
  source also builds `custom-acula` (ACULA GCS); use a separate build
  directory for it, for example `-B build -DQGC_CUSTOM_DIR=custom-acula`.
- The first configure downloads dependencies into
  `build-xion/cpm_modules/`, so it needs internet and takes a while.
- For a faster app without debug checks use `-DCMAKE_BUILD_TYPE=Release`
  and a different build directory. The binary is then in `<dir>/Release/`.
  Day to day only Debug is built on the development PC.

Expect this near the top of the output:

```
QGC: Xion Control GCS custom build
```

## 5. Build

```bash
cmake --build build-xion
```

The first build compiles everything and takes a long time; later builds only
recompile what changed. It ends with:

```
Linking CXX executable Debug/XionGCS
```

## 6. Run

```bash
./build-xion/Debug/XionGCS
```

A correct build shows the XION CONTROL logo at the top right of the fly view
and, at the bottom left, a box with "ECM STATUS" and "AVIX GIMBAL".

Settings are stored in `~/.config/XionControl/`. Deleting that folder resets
the app.

## 7. Try it without hardware

Tools for this, once:

```bash
python3 -m pip install --user pymavlink lxml
```

Each in its own terminal, from the repository root:

```bash
# fake ECM: status, detection boxes, answers the commands
python3 custom-xion/tools/fake_ecm.py

# fake Avix gimbal: prints every frame received, sends the heartbeat (0xF0)
python3 custom-xion/tools/fake_gimbal.py --quiet-velocity

# the app
./build-xion/Debug/XionGCS
```

In the app:

1. The ECM line turns green "Connected" by itself (the fake ECM sends to UDP
   14550, which XionGCS listens on).
2. Application Settings > **Avix Gimbal**: set IP address to `127.0.0.2`.
   The AVIX GIMBAL line turns green. (It must be `127.0.0.2`, not `.1`: both
   sides use UDP port 1049, so on one PC they need different addresses. The
   real default is `192.168.144.122`; "Restore defaults" brings it back.)
3. Press the ECM buttons and the gimbal buttons; each fake prints what it
   received.

The video buttons (Boxes, Draw Box, Gimbal) and the gimbal button column only
appear when a video stream is showing. A fake RTSP camera needs `ffmpeg` and
[mediamtx](https://github.com/bluenviron/mediamtx/releases) (download the
linux_amd64 archive and unpack it to `~/mediamtx`):

```bash
cd ~/mediamtx && ./mediamtx & sleep 1
ffmpeg -loglevel error -re -f lavfi -i "testsrc2=size=1280x720:rate=30" \
  -c:v libx264 -preset ultrafast -tune zerolatency -b:v 2M -g 30 \
  -f rtsp rtsp://127.0.0.1:8554/live
```

Then Application Settings > Video: Source "RTSP Video Stream", URL
`rtsp://127.0.0.1:8554/live`.

## 8. Things that are easy to get wrong

- **"Could not find a configuration file for package Qt6 ... 6.8.3"**: Qt is
  missing, a different version, or the two `-D...Qt...` paths are wrong.
- **"CMake 3.25 or higher is required"**: apt's CMake is being used. Check
  `which cmake` prints `~/.local/bin/cmake`.
- **Missing `apm.pdef.xml` files during the build**: the submodule was not
  fetched (section 3).
- **Switching products in one build directory** (`custom-xion` to
  `custom-acula` or back): do not. Keep one build directory per product.
- **Dependency versions are pinned on purpose** (`libevents`, `ulog_cpp`,
  `SDL_GameControllerDB`, MAVLink). Do not move them to newer commits unless
  that is the task: a newer `libevents` does not compile against the pinned
  MAVLink.
- **The MAVLink dialect headers are committed**
  (`custom-xion/mavlink/generated/`). A normal build does not regenerate them.
  Only when `custom-xion/mavlink/xion.xml` changes: run
  `custom-xion/mavlink/generate.sh` (needs `pymavlink` and `lxml`) and commit
  the result.
- **`git status` shows `m src/FirmwarePlugin/APM/ArduPilot-Parameter-Repository`**
  on some machines: file permission bits inside the submodule. Harmless, do
  not commit it.
- **No video, but the stream plays in VLC**: a GStreamer plugin package is
  missing; re-check section 1 (`gstreamer1.0-libav`, `-plugins-bad`,
  `-plugins-good`, `-rtsp`).

## 9. Where things are

| Path | What |
|---|---|
| `CHANGELOG-XION.md` | what each version added, what was tested, open questions |
| `custom-xion/` | everything specific to Xion Control |
| `custom-xion/src/XionEcmController.*` | ECM over MAVLink (status, detections, commands) |
| `custom-xion/src/AvixGimbalController.*` | Avix gimbal over its own UDP/TCP link |
| `custom-xion/qml/` | ECM box, video overlay, gimbal buttons, gimbal settings page |
| `custom-xion/mavlink/` | the Xion MAVLink dialect and its generated headers |
| `custom-xion/tools/` | `fake_ecm.py`, `fake_gimbal.py` |
| `custom-acula/` | the ACULA GCS product built from the same source |

Not done yet: an installable package (AppImage / .deb). For now XionGCS is run
from the build directory.
