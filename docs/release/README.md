# Arkabotics GCS-01 · 0.15.0-research.1

**Use Alpine for short recording trials.** Treat Motion as a playback fixture. The 1080p recording stress test encountered writer overload on the release host. Preview continued but recording stopped early and left an incomplete file.

**For offline research with disposable local data.** This package contains the x86-64 Linux multimedia prototype. Long recordings can miss the Stop deadline, input truncation may go unnoticed, and recovery after a crash is incomplete. Keep your originals elsewhere. Never use this build for safety decisions or as the only copy of a recording.

## Launch

Use a compatible Debian 13 x86-64 graphical session with a matched Qt 6.8 kit and GStreamer. Extract the Linux archive into a new directory. From the directory containing `bin/`, run the following in Bash.

```sh
./bin/gcs --version
./bin/gcs --fullscreen --profile efficiency
```

This opens a paced 720p30 GStreamer test pattern. Choose the platform appropriate to the local session. Leave `QT_QUICK_BACKEND` unset during normal use. If using the desktop entry, put this build's bin directory on the desktop session PATH. To close, exit fullscreen and use the window manager's Close action. Wait for shutdown before unplugging storage.

For the separate demo kit, set the first path to its extracted directory and choose a **new, private** recording folder on a persistent local filesystem.

```sh
demo="$HOME/Downloads/arkabotics-gcs-0.15.0-research.1-demo"
store="$(mktemp -d "$HOME/gcs-trial.XXXXXXXX")"
./bin/gcs --video-dir "$store" --video-file "$demo/Alpine.webm" --scenario normal --seed 42
```

Select Record and confirm the lossy WebM/VP8 transcode. Navigate using ARKABOTICS, stop from the other workspace and wait for publication. Reopen the library to play the clip. The synthetic telemetry clock is independent of video. Try `Motion.mp4` separately. The demo kit has no camera footage. A local raw V4L2 camera requires permission and a compatible device, explicitly selected with `--video-camera INDEX`. Files and camera are mutually exclusive. No URL input, radio, aircraft control, audio recording or external video transport is supported.

## Runtime contract

The project QML is embedded. The host supplies shared libraries and runtime plugins. No SDK, codec binaries, Qt runtime or test data are bundled. On Debian check the following package groups and the actual loader results before running. These are dependencies, not a request to modify the host.

- A little-endian x86-64 Linux userspace compatible with Debian 13 glibc and libstdc++. Use `ldd bin/gcs` on a trusted build to detect unresolved libraries. Rebuild from the matching source if the runtime ABI differs.
- Qt 6.8 Core, Gui, Qml, Quick, Concurrent and Sql including QSQLITE (`libqt6sql6-sqlite`). Use a matching QPA plugin (`qt6-qpa-plugins`, plus `qt6-wayland` on Wayland), fonts and a functioning display stack. Install matching Qt imports for QtQml, Models, WorkerScript, QtQuick, Window, Controls Basic, Templates, Layouts and Shapes. Debian packages use the `qml6-module-` prefix. See the source BUILD_GUIDE.md for the full list.
- GStreamer core, app and video ≥ 1.22 with base, good and bad plugins. Verify appsink, videoconvert, videotestsrc, fdsrc, matroskademux, vp8dec, qtdemux, h264parse, openh264dec, appsrc, vp8enc, webmmux, fdsink and optionally v4l2src. Distribution packaging differs. A missing OpenH264 decoder blocks MP4 playback in this adapter.
- The default recording path is the Qt Movies location plus Arkabotics. Prefer ext4 and at least 2 GiB free for a short trial. A dedicated canonical folder is required. Quota is 16 GiB, the free-space floor is 512 MiB and a close reserve also applies. Clips seal at 18,000 frames. No automatic restart. Preserve partial files after errors. Per-user settings, event history and library metadata live outside the recording folder.

## Health check and limits

```sh
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ./bin/gcs --media-smoke-test --fullscreen
```

This requires a Qt swap, Live View texture and orderly shutdown. It cannot certify physical display, hardware decode or file completeness. Diagnose plugin issues separately with `QT_DEBUG_PLUGINS=1` and renderer selection with `QSG_INFO=1`. Protect local paths when sharing logs. Unpack into a separate prefix for each upgrade. Close before switching versions and back up settings and catalogs before rollback.

Only the Linux offscreen software path was exercised for this release. No Windows multimedia or ARM64 package is supplied. Physical touch, camera input, GPU use, thermal stability, power, true presentation latency and independent external qualification remain open. The source kit includes release evidence, the audit, build instructions and the engineering portfolio. Read [third-party notices](THIRD_PARTY.md) before redistribution.
