# Embedded Linux multimedia deployment

**Debian packaging update.** See the [cross-build and extraction checks](release/DISTRIBUTION.md) and [observations under QEMU](release/RELEASE_NOTES.md). Follow the [user guide](../USER_GUIDE.md) to install the package. The hardware checks below remain open.

**M14 status · Prepared for board trials.** No ARM64 board was available. [Host evidence](../benchmarks/results/m14-linux/README.md) is limited to Debian x86-64. Do not authorize field recording from a successful build, a startup check or a factory inventory. The [reliability audit](M13_RELIABILITY_AUDIT.md) still blocks qualification.

## What to provision

Start with a little-endian ARM64 Linux board and its supported kernel, firmware and graphics stack. The [UNO Q 4 GB](../EMBEDDED_OPTIMIZATION_GUIDE.md#reference-and-evidence) is a candidate. Its A53 cores, Adreno GPU, onboard flash and advertised codec blocks establish no measured throughput. The MCU has no role here. Keep the same C++20 targets and GStreamer adapter on x86-64 and ARM64.

| Boundary | Requirements and failure checks |
| --- | --- |
| Image | Record board revision, image ID, BSP, kernel, available RAM, swap, CPU affinity, cgroup limits, power supply and cooling. Require 64-bit userspace, procfs and normal per-user writable XDG locations. |
| Qt | One matching shared Qt ≥ 6.8 kit including Quick, Concurrent, SQL with QSQLITE, QML runtime imports and fonts. Install QPA for the actual session. A Debian image with an older Qt needs a supported newer kit or image. Keep distro and vendor plugins separate. |
| Display | Start with landscape 1280 × 720 at 60 Hz and native scaling. Verify the actual mode and effective logical dimensions. Prefer the existing Wayland session. Use XCB with X11 or EGLFS only on a compatible dedicated seat with DRM/KMS, EGL/GLES, GBM or vendor integration and direct input support. Never take DRM ownership away from an active compositor. |
| Media | GStreamer ≥ 1.22, core/app/video, base/good/bad plugins. Check the exact factories below. Distribution builds may omit OpenH264. Missing one factory blocks that path even if another decoder can play the file. |
| Camera | Explicit local V4L2 character node, major 81, with progressive raw output convertible to BGRx. Some video nodes are codec endpoints. ISP-only, libcamera-only or compressed-only nodes need a separately reviewed adapter. |
| Storage | Dedicated same-filesystem staging and publication, regular files, locking, `fdatasync`/sync, directory sync and Linux no-replace rename. Prefer ext4 on persistent, endurance-rated storage. FAT/exFAT and network mounts are outside the current allowlist. See [recording constraints](RECORDING_ARCHITECTURE.md#limits-and-failure-handling). |
| Touch | Use the compositor's input path under Wayland or X11. Direct EGLFS requires a compatible Qt input backend and seat permissions. Verify panel orientation, scaling and calibration in the OS. Do not run the application as root. |

## Native build on the device

Run from a clean checkout on the board under a regular development account. Use the same revision on the control host. Use external build storage when internal eMMC space or endurance is constrained. These Debian 13 commands describe a candidate image. Check package availability on the actual image.

```sh
uname -m
dpkg --print-architecture
getconf LONG_BIT
cat /etc/os-release
git rev-parse HEAD
git status --short
df -h .
free -h
apt-cache policy qt6-base-dev qt6-declarative-dev libgstreamer1.0-dev
```

Expect `aarch64`, `arm64` and 64 respectively. Stop if this is a 32-bit userland. Install the [Debian Qt and build packages](../BUILD_GUIDE.md#toolchain) including the listed QML modules. Clang tooling can stay on the development host. Add the following for the media build and lab. Install `qt6-wayland` only for Wayland. Use the board vendor's supported graphics drivers.

```sh
sudo apt-get install pkg-config libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev \
  gstreamer1.0-tools gstreamer1.0-plugins-base gstreamer1.0-plugins-good \
  gstreamer1.0-plugins-bad libqt6sql6-sqlite ffmpeg python3 v4l-utils
c++ --version
cmake --version
ninja --version
qmake6 -query QT_VERSION
pkg-config --modversion gstreamer-1.0 gstreamer-app-1.0 gstreamer-video-1.0
ffmpeg -hide_banner -encoders | grep -E 'libvpx |libx264 '
```

Use CMake ≥ 3.25, Ninja and Python ≥ 3.11 for the lab. Start with one build job on 4 GB. Monitor memory and space. Avoid timing workloads while compiling. The offscreen tests need a compatible temporary volume with sparse files and the FFmpeg encoders above.

```sh
cmake --preset media -DGCS_QML_PROFILING=OFF
cmake --build --preset media --parallel 1
cmake --build build/media --parallel 1 --target check-qml gcs_bench_ui gcs_bench_copy
ctest --preset media --output-on-failure
python3 -B benchmarks/scripts/test_benchmarks.py
stage="$(mktemp -d "$PWD/build/arm-stage.XXXXXX")"
cmake --install build/media --prefix "$stage" --strip
file "$stage/bin/gcs"
readelf -h "$stage/bin/gcs" | grep -E 'Class|Data|Machine'
ldd "$stage/bin/gcs"
du -ak "$stage"
```

Require ELF64 little endian AArch64 and no missing libraries. Keep the matching unstripped binary and build manifest on the development system. Archive symbols from a separately labeled RelWithDebInfo build if needed. Never pair symbols from a different executable with a crash. For a runtime-only build use a separate tree with `cmake --preset media -B build/runtime -DBUILD_TESTING=OFF -DGCS_QML_PROFILING=OFF` then build `--target gcs` and install from that tree. Repeat smoke checks on the exact installed files.

**Why native first.** The image supplies Qt host generators and the matching ARM libraries, plugins and drivers. Cross-build only if native compile memory or turnaround prevents iteration. Use a versioned target sysroot and toolchain, matching host Qt tools via `QT_HOST_PATH`, target-only pkg-config search paths and the target Qt toolchain file. Audit CMake discovery and ELF dependencies for host leakage. Run tests and driver checks on the board. No cross kit or emulator has been qualified.

## Runtime and fullscreen session

Use a fresh, versioned user prefix for the trial. Copy the staged tree to the same location on a clean matching runtime image if the build machine is separate. Keep the prior prefix intact. The desktop entry resolves `gcs` through the session PATH. Prefer the absolute command below when multiple builds exist. Run the following block in Bash on the native build machine.

```sh
mkdir -p "$HOME/.local/opt"
prefix="$(mktemp -d "$HOME/.local/opt/gcs-$(git rev-parse --short HEAD).XXXXXX")"
cp -a "$stage/." "$prefix/"
export PATH="$prefix/bin:$PATH"
export XDG_DATA_DIRS="$prefix/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
app="$prefix/bin/gcs"
probe="$PWD/build/media/bin/gcs_media_probe"
ldd "$app"
```

Use a new prefix for each distinct build. Verify the installer manifest and hashes after transfer. The media Release stage includes the quick start and license notices under `share/doc/arkabotics-gcs`, the executable with embedded project QML and `share/applications/arkabotics-gcs.desktop`. The entry requests fullscreen and a test pattern, preserving the saved profile. The system must supply shared libraries, imports, QPA, SQL driver, GStreamer plugins and fonts. Check plugin discovery on the clean image. Keep compilers, probe, tests, profilers, debug connector, FFmpeg tools, fixtures and traces out of the product image. Record incremental package sizes and software licenses. Roll back by closing cleanly, restoring the prior prefix and verifying settings and catalog compatibility from backed-up data. Never overwrite recordings or discard uncertain partials.

Run inside the intended user's graphical session. Use a private recording folder with no subdirectories. The example uses a persistent home volume. For removable storage first verify the expected mounted device identity and filesystem with `findmnt`. Do not create a directory on the underlying flash when a mount is absent. Use the canonical path and recheck before each launch.

```sh
umask 077
mkdir -p "$HOME/Videos/Arkabotics"
video="$(realpath "$HOME/Videos/Arkabotics")"
findmnt -T "$video"
df -h "$video"
unset QT_QUICK_BACKEND QMLSCENE_DEVICE QSG_RHI_BACKEND
export QT_QPA_PLATFORM=wayland
QSG_INFO=1 "$app" --fullscreen --profile efficiency --media-smoke-test --video-dir "$video"
"$app" --fullscreen --profile efficiency --video-dir "$video"
```

Choose `xcb` or `eglfs` only when provisioned. The CLI flag is a startup request. It leaves Live View's fullscreen toggle, overlay controls, settings and navigation intact. The temporary profile override does not save settings or force a GPU. Verify the profile and backend in Setup. The default desktop launch without the flag remains maximized. For a touch-only appliance provide a tested compositor close action. Verify coordinated shutdown before choosing a kiosk supervisor. EGLFS without a window manager has no proven touch-only exit path. Do not use process termination as a graceful close.

Shell smoke covers a Qt swap and optional telemetry. Media smoke additionally checks the existing window-owned video texture counter and media faults before closing, then checks for failed or overdue cleanup. It does not validate the full file, physical scanout, database writes or writer availability. Confirm the first visible frame separately. Absence of a screen, permission failure and missing plugins are failed prerequisites. Do not accept an offscreen fallback.

## Device acceptance sequence

1. **Inventory.** Run the [benchmark setup](../benchmarks/README.md#fullscreen-device-runs). Use `QSG_INFO=1` for one launch. Record the QPA, Qt scene graph API, driver, compositor, screen mode and GPU identity. An OpenGL label may represent software such as llvmpipe. Use driver counters or a supported profiler before claiming GPU use. Use `QT_DEBUG_PLUGINS=1` only to diagnose discovery. Check QSQLITE by reopening Logs and the library across a restart.
2. **Touch.** Verify the touchscreen in the compositor settings or `libinput list-devices`. Touch corners and center in Inputs. Check release, drag, rotation, two contacts and cancellation when navigating away. Confirm actual taps on Record, confirmation, Stop, overlay reveal, fullscreen toggle and navigation at both panel sizes. Stop must stay reachable while browsing. Avoid collecting unrelated input. Qt Test event injection cannot certify the digitizer.
3. **Source and rendering.** On the same image, inspect the probe and run the generated files through both executables. The probe is a lab binary. Keep the test files outside the user's library. Confirm real-time pacing, aspect, crop, colors, error states and first picture on the panel.

```sh
"$probe" --capabilities
for factory in appsink videoconvert videotestsrc fdsrc matroskademux vp8dec \
  qtdemux h264parse openh264dec v4l2src appsrc vp8enc webmmux fdsink
do
  gst-inspect-1.0 "$factory" >/dev/null || echo "Missing $factory"
done
for file in "$PWD"/build/media/tests/multimedia/fixture.webm "$PWD"/build/media/tests/multimedia/fixture.mp4
do
  "$app" --fullscreen --media-smoke-test --video-dir "$video" --video-file "$file"
  "$probe" --fullscreen --file "$file"
done
```

4. **Camera.** With permission, identify the actual capture index via `v4l2-ctl --list-devices` and `v4l2-ctl -d /dev/video0 --list-formats-ext` (replace 0). Run `"$app" --fullscreen --video-camera 0 --video-dir "$video"`. Check negotiated format, disconnect, retry, and no silent substitution. Test pattern and camera results are separate.
5. **Concurrent recording.** Use a disposable local volume. Record from the pattern, a long file and a supported camera separately. Confirm the lossy transcode explicitly. Navigate, stop, replay and seek. Repeat while closing normally during recording. Verify one publication, reopened library metadata and no leftovers. Independently run `ffprobe -v error -count_frames -select_streams v:0 -show_streams "$clip"` on the newly identified file and compare accepted markers and timestamps. Record failures and overdue states even if a file eventually appears. Never force power off during a healthy trial.
6. **Sustained operation.** Repeat the desktop control and fullscreen matrix separately, then follow [E01–E11](../PERFORMANCE_BUDGET.md#embedded-gates) and [P08–P12](PERFORMANCE_BUDGET.md#media-gates). Record panel brightness, power, ambient, enclosure, GPU counters, vendor throttle flags and clocks. Separate actual idle from the default live pattern. Take external readings through the 60-minute thermal trial and eight-hour soak. A five-minute run cannot close these gates. Compare the same fixture hash, configuration, renderer, phase and sampling window, reporting CPU in core percentages, RSS in MiB and per-run latency percentiles. Preserve failed runs.

## Selection risks and next platform

The adapter explicitly uses software `vp8dec` and `openh264dec`, raw V4L2, BGRx presentation and a separate copy, conversion and `vp8enc` for WebM recording. H.265, hardware decode/encode routing, encoded passthrough and direct GPU buffer import are absent. A hardware-tagged factory count is inventory only. A future hardware path needs a reviewed backend change, negotiated format and active decoder evidence plus driver traces and matched quality checks.

Start evaluation at 4 GB RAM with a maintained 64-bit BSP. Favor more memory and faster cores if sustained concurrent tests miss headroom. Require working Qt graphics and input, documented driver telemetry, stable V4L2 and independently verified codec concurrency at the intended resolution. The current writer can fill four 1080p slots in the 32 MiB budget. Demand predictable synchronized writes, cooling and enough battery under steady load. A nominal 32 GB system disk cannot be assumed to hold the OS plus an eight-hour capture. At 8 Mbit/s the payload alone is about 28.8 GB. Prefer a separately provisioned persistent recording volume with tested removal behavior.

Recording seals at 18,000 frames (10 minutes at 30 fps), has a 16 GiB directory quota and requires full readback before publication. Test multiple clips with supervised archival of verified lab output. One continuous 60-minute clip is currently unsupported. The earlier audit's truncation, overload, uncertain publication and finalization risks remain open. Keep qualification on hold until board evidence and reviewed fixes are available.
