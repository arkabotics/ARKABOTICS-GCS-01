# Arkabotics GCS-01 · 0.15.1-research.1

**Private research evaluation.** The deliverables are available in dist/desktop. No remote publication, signing or commercial qualification was performed.

## What changed

- Added opt-in desktop startup, four fixed landscape preview sizes, native DPI scaling, keyboard navigation, read-only stick simulation and structured first-swap logging. The original embedded launcher and multimedia ownership remain intact.
- Added platform presets, setup, incremental build and launch scripts, Ubuntu packaging, Windows MSVC device and NTFS adapters, Windows packaging recipes and CI jobs for desktop and ARM64. See [ADR 0017](../adr/0017-desktop-development.md).
- The 24.04-targeted amd64 deb and tar.gz share one payload. The Debian 13 ARM64 kit contains the package, its checksum, the local SSH deployment helper for Arka-UNOQ, and instructions. The source archive includes pending work from the shared checkout. The separate demo ZIP contains a synthetic VP8 video, independent telemetry fixture and sample renders. Keep test media separate from production installs.

## Checks performed

| Check | Result |
| --- | --- |
| Native Debian 13 x86-64 | GCC 14.2, Qt 6.8.2, GStreamer 1.26.2, Ninja 1.12.1 and CMake 3.31.6. Offscreen Qt software rendering. |
| Linux multimedia | Debug 40/40 in 50.88 s and Release 40/40 in 49.28 s with two CTest jobs and exclusive scheduling for paced recording cases. Zero skips. An independent quiet Release run passed 40/40 in 61.42 s. |
| SDK-free Debug | 26/26 passed. Benchmark Python tests passed 11/11. |
| Interaction | Four landscape sizes at 75% scaling, 1920×1080 at 50%, resize, F11, Ctrl+number, simulated arrows, mouse and injected touch. The local video screenshot run passed with navigation, validation and one library publication. |
| Code checks | Clang-Format 19, targeted Linux Clang-Tidy 19, QML lint and Git whitespace checks passed after corrections. Workflow YAML and seven PowerShell files parsed. A PowerShell test with simulated import output exercised recursive selection of DLLs. |
| Linux packages | Extracted deb and archive trees matched. The stripped executable matched the Release build. Both launchers ran without developer environment paths. Local VP8, H.264 and recorded-output checks passed. Desktop entry validated. |
| Ubuntu libraries | On the Debian kernel, the Ubuntu 24.04 loader, GStreamer 1.24.2 and bundled Qt imports rendered the pattern, VP8 and H.264. The matching engineering probe produced a 3,100 ms VP8 recording. FFprobe confirmed 93 frames at 1280×720 and the application reopened it. The sysroot lacked dependencies of some unused plugins. The original PRoot filesystem test failed QML path lookup. Direct loader checks used an explicit Qt prefix. These tests cannot certify a fresh Ubuntu installation. |
| Debian ARM64 | Cross-built against a Debian 13 sysroot. Package checks passed under QEMU, including version, fullscreen startup, missing-video rejection and shutdown. Also passed an 800×480 preview, settings save/restart/reset, editing during a session and local video recording through navigation. No physical installation. |

### Reproduction

```sh
scripts/linux/build.sh debug
scripts/linux/build.sh release
ctest --preset linux-debug -j 2
ctest --preset linux-release -j 2
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
cmake --build --preset linux-release --target check-qml
python3 -B benchmarks/scripts/test_benchmarks.py
python3 packaging/ubuntu.py
sh packaging/debian-arm64.sh "$arm_build" dist/desktop
sh packaging/verify-arm64.sh dist/desktop/*arm64.deb "$arm_runner"
```

Use matching host kits. The local extracted Qt kit required GCS_QT_PLUGINS pointing at its plugin tree. The final two commands take a preconfigured ARM64 build and a sysroot-aware QEMU wrapper. On native ARM64 omit the wrapper. See [developer procedures](../../DESKTOP_DEVELOPMENT_GUIDE.md) and [operating instructions](../../USER_GUIDE.md).

## Recording evidence and limits

The [12-second 720p probe](../../benchmarks/results/m151-linux/README.md) measured 32.75% of one core and 51.15 MiB peak sampled RSS during playback. Playback with recording and verification measured 96.13% and 94.56 MiB. Both runs delivered 360 samples to the application. The second saved 359 frames and notified the library once. These are short host observations, with concurrent static analysis, and cannot establish scanout or camera latency.

Earlier runs exposed a timer assertion, writer overload and interrupted recording during screenshot collection. Tests now wait for a real timer update, defer optional PNG compression until shutdown and isolate recording cases from other CTest jobs. Production limits, deadlines, encoder quality and validation stayed unchanged. Heavy load can still make the writer stop early and mark a file incomplete. Avoid competing builds during timed tests.

## Outstanding checks

There is no Windows binary, installer or portable ZIP in this build. Run the Windows workflow, validate SDK imports and NTFS failure handling, then install on clean Windows 10 and 11 clients. Windows library export and deletion are unavailable. Test Ubuntu installation on a clean 24.04 desktop and qualify newer releases separately. Verify camera access, touchscreen behavior, graphics drivers, sustained capture and thermals on target devices. No hardware decode or physical display latency has been verified. The GitHub Actions jobs have not run in this checkout.
