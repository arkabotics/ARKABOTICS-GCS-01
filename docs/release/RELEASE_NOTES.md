# Arkabotics GCS-01 · 0.15.0-research.1 · Debian packaging revision 1

**Draft prerelease for private evaluation.** A Debian ARM64 build is available for board trials. No physical UNO Q deployment or Windows application package has been verified. Public redistribution requires a rights and license review.

## Downloads

- **arkabotics-gcs-0.15.0-research.1-uno-q.tar.gz** includes the ARM64 installer, its SHA-256 sidecar, the local SSH deployment helper, the user guide, these notes and verification evidence.
- **arkabotics-gcs_0.15.0~research.1-1_arm64.deb** is the individual package for Debian 13 ARM64. APT supplies dependencies. The application runs without a compiler, CMake or Qt SDK.
- **arkabotics-gcs-0.15.0-research.1-distribution-source.zip** contains the working source snapshot and platform build scripts, including the Windows telemetry packaging procedure. This is a source archive.
- **SHA256SUMS** covers the release assets. Check hashes against a trusted copy. No release signature or Git tag has been issued.

Extract the UNO Q kit and run `sh deploy-uno.sh` from a computer with an existing trusted SSH connection to arduino@Arka-UNOQ. Review APT's changes before confirming. See USER_GUIDE.md for direct installation, first run, settings, error handling and removal. For actual screen checks open the launcher inside the board's graphical desktop. No setup script changes the display server or requests a remote graphical session.

## Changes

The desktop entry uses fullscreen with the original Arkabotics symbol and respects the saved performance profile. The Debian builder rejects the wrong CPU architecture and excludes test clients, profilers, demonstration media and SDKs. The application, media-session interfaces and recording policy are unchanged. The build process now includes independent extracted-package checks.

## Verification

| Scope | Result |
| --- | --- |
| Debian ARM64 payload | Cross-built Release on x86-64 against Debian 13 arm64. AArch64 ELF, package control, installed paths, hashes, desktop entry and icon verified. Declared dependencies and recommendations exist in the Debian 13 arm64 index. No APT install performed. |
| Extracted application under QEMU 10.0.13 | Qt 6.8.2 offscreen software renderer and GStreamer 1.26.2. Version, fullscreen pattern, 720p VP8, 1080p H.264, a small VP8 fixture and the recorded clip passed startup, texture and shutdown checks. A missing file returned status 1 as expected. These are startup checks, not end-to-end playback benchmarks. |
| ARM64 Qt tests under QEMU | Settings save/reopen/reset, editing without losing the session and local playback with recording, navigation, Stop and library access passed. These use the matching test clients. |
| ARM64 probe under QEMU | A 5-second 320 × 180 VP8 input at 12 fps delivered 60 frames. Recording started after presentation began. The writer published 57 accepted frames in 4.75 seconds of media, one library notification, 318,742 bytes. FFprobe independently decoded 57 frames. |
| Host regression | Debian x86-64 media Release build, QML lint, 33/33 CTest cases and CPack smoke passed. Packaging the host executable as ARM64 was rejected. |
| Windows | PowerShell syntax and non-Windows rejection checked. No Windows host, MSVC or Windows Qt kit was available. The official Qt download endpoint returned HTTP 403. No EXE or portable runtime ZIP was generated. |
| Physical board | The initial SSH attempt used an incorrect hostname. The corrected target requires local verification. The board is reachable only from the owner's machine. No physical install, device test, settings change or removal was performed. |

## Remaining limits

The optional Windows build covers telemetry only. File admission, recording and library operations use Linux-specific OS facilities. A Windows media adapter and runtime verification are required before a multimedia release. The Linux application uses software decoding for the tested formats. Physical touch, GPU use, camera, storage throughput, power, thermals, true display latency and long-term performance remain open. Emulation timing cannot qualify a board.

Use short disposable recordings. The prior x86-64 test series included a 1080p writer overload. Truncated input can yield shorter clips, recovery after a crash is incomplete and whole-file verification can exceed the Stop deadline. Keep original files and wait for settlement before shutdown. This is an offline research prototype with no wireless reception, flight operations or external delivery path.
