# Arkabotics GCS-01 · Linux amd64 compatibility check

The original **0.15.1-research.1** package was tested unchanged. Its filename identifies the Ubuntu 24.04 baseline. It contains the x86-64 executable and Qt 6.8.2 runtime. Both systems supplied their own GStreamer libraries through APT.

- File — `arkabotics-gcs-0.15.1-research.1-ubuntu-24.04-amd64.deb`
- Package version — `0.15.1~research.1-1`
- SHA-256 — `04048e0885296bbd8ca0bc534407d99b441a45f70fefa32d2c62f2a7a0fc8f4c`

## Verified results

| Check | Debian 13 Trixie | Ubuntu 26.04.1 LTS |
| --- | --- | --- |
| Installed with APT and launched without a development kit | Passed | Passed |
| Qt / GStreamer | 6.8.2 / 1.26.2 | 6.8.2 / 1.28.2 |
| Four previews, local VP8 and H.264, missing-file rejection | Passed | Passed |
| Installed UI recording during navigation and replay | 84 decoded frames | 83 decoded frames |
| Independent engineering probe recording | 96 frames in 3.2 s | 96 frames in 3.2 s |
| Settings persistence and clean shutdown | Passed | Passed |
| APT removal and retention of user data | Passed | Passed |

## Reproduction

Use a disposable amd64 system. With the package and its checksum in the current directory, run the following commands.

```sh
pkg=arkabotics-gcs-0.15.1-research.1-ubuntu-24.04-amd64.deb
sha256sum -c "$pkg.sha256"
sudo apt-get update
sudo apt-get install --no-install-recommends --no-remove "./$pkg"
dpkg-query -W arkabotics-gcs libgstreamer1.0-0
dpkg -V arkabotics-gcs
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software arkabotics-gcs --preview 800x480 --media-smoke-test
```

Start the installed app in a graphical session using `arkabotics-gcs --desktop`. The desktop launcher opens the ordinary maximized window. A successful media smoke test exits automatically.

For normal installation, APT can include recommended desktop packages. These checks used the minimal dependency set first. Compiler tools, CMake, Ninja and a Qt development kit were absent. The desktop entry, icon, dynamic library resolution and installed package checksums were checked. An application run used UID 1000.

## Coverage

The two fresh Docker containers shared a Linux kernel. Checks ran against the installed launcher and its private Qt runtime. Each rendered the test pattern at 800×480, 1024×600, 1280×720 and 1920×1080 with Qt offscreen. Each accepted local 720p VP8/WebM and 1080p H.264/MP4, handled a telemetry CSV alongside playback, and returned status 1 for the intentional missing-file test.

A separate copy of the matching engineering probe and Qt test binaries ran outside the package directory. They used the same Qt libraries, with Qt Test available only to the tests. Each probe delivered 360 samples from the 12-second Alpine fixture, transcoded a short section to VP8/WebM and reported a single library publication. FFprobe independently decoded and counted the recorded frames. The installed application reopened the output. Both systems passed the settings save/restart/reset test and the Live View navigation and recording test.

## Installed UI and removal

After the minimal checks, Xvfb and X11 test utilities were added to each disposable container. The installed executable opened a fixed 800×480 client area on a virtual 1024×640 X11 display with the XCB platform plugin. The default scene graph reported OpenGL. Recording interactions used Qt Quick software rendering.

Using mouse and keyboard events, we selected Record, confirmed VP8 transcoding, changed to Inputs during capture, returned to Live View and stopped. FFprobe decoded the saved 1280×720 VP8 clips and the installed application reopened each one. The input was the built-in 30 fps test pattern. The two short GUI samples had slightly different durations. Their frame counts are not a dropped-frame metric.

We applied Efficiency in Setup, closed the window, started a new process and confirmed the active profile was still Efficiency. The restarted application exited normally. APT removal deleted the launcher, executable, desktop entry and icon while retaining the user video and preferences. The disposable test containers were then removed.

## Limits

This verifies the listed amd64 package on two tested userspaces under a shared Linux kernel. Physical graphics drivers, native Wayland or XWayland sessions, camera hardware, touchscreen accuracy, power and thermal behavior, extended capture and other distributions remain unqualified. No acceleration or latency claim follows from these checks. Earlier heavy-load writer overloads remain relevant. The ARM64 UNO Q requires a different package.
