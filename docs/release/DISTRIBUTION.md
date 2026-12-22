# Distribution build and verification · 0.15.0-research.1

This page records 0.15.0. Use the [0.15.1 desktop procedures](../../DESKTOP_DEVELOPMENT_GUIDE.md) and [current user guide](../../USER_GUIDE.md) with the current scripts. Debian packages now use 0.15.1~research.1-1.

This packaging revision preserves the application version. The Debian control version is `0.15.0~research.1-1`. The tilde sorts the research build before a final 0.15.0. The original M15 host archive and measurements remain historical evidence. See [release notes](RELEASE_NOTES.md) for the current assets and [user guide](../../USER_GUIDE.md) for installation.

## Debian 13 ARM64

Use the [Debian build kit](../../BUILD_GUIDE.md) and [media dependencies](../EMBEDDED_LINUX.md). Install the standard Debian packaging and validation utilities dpkg-dev, binutils, desktop-file-utils, coreutils and diffutils on the builder. Build on a matching ARM64 host when available. Use a single compilation job on a memory-constrained board. Execute from the source root with a writable build and output directory.

```sh
cmake --preset media
cmake --build --preset media --parallel 1
ctest --preset media --output-on-failure
sh packaging/debian-arm64.sh build/media dist
sh packaging/verify-arm64.sh dist/arkabotics-gcs_0.15.0~research.1-1_arm64.deb
```

Stop on any errors. The packager checks the target ELF, Release configuration, version and GStreamer link before creating a temporary install tree. It uses dpkg-deb with root ownership, without root access. The package installs the application, launcher, scalable icon and documentation only. Debian supplies the shared libraries, QML modules, graphics plugins, fonts and codecs in [control](../../packaging/control). The normal launcher intentionally omits the profile override so a saved preference survives restart. The verifier extracts to a private directory and checks hashes, metadata, launcher, AArch64 identity, version, a fullscreen texture and missing-file rejection. An optional second argument is a trusted wrapper for emulation. This does not modify the host package database.

### Cross-build used for this handoff

The physical board was unavailable from the cloud. The release application was compiled on Debian x86-64 with GCC 14.2 targeting aarch64-linux-gnu, CMake 3.31.6 and Ninja. Target development packages were extracted under a private sysroot from Debian 13 arm64 using signed Debian indexes and verified package hashes. Linux Qt 6.8.2 host generators matched target Qt 6.8.2. pkg-config used only ARM64 GStreamer 1.26.2, GLib and related target metadata. No proprietary board libraries were linked.

To reproduce with your own equivalent SDK set ARM_SYSROOT to the root containing usr/lib/aarch64-linux-gnu and usr/include, and QT_HOST_PATH to the matching x86-64 Debian Qt prefix, such as /usr. Put the cross compiler, binutils, host CMake and Qt tools on PATH. Use an empty build directory.

```sh
export PKG_CONFIG_SYSROOT_DIR="$ARM_SYSROOT"
export PKG_CONFIG_LIBDIR="$ARM_SYSROOT/usr/lib/aarch64-linux-gnu/pkgconfig:$ARM_SYSROOT/usr/share/pkgconfig"
unset PKG_CONFIG_PATH
cmake -S . -B build/arm64 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/packaging/arm64.cmake" \
  -DCMAKE_BUILD_TYPE=Release -DGCS_MEDIA_GSTREAMER=ON -DBUILD_TESTING=ON
cmake --build build/arm64 --parallel 3 --target gcs gcs_media_probe performance_test settings_ui_test live_ui_test
sh packaging/debian-arm64.sh build/arm64 dist
```

The cross toolchain file describes this Debian layout. The SDK, OS, Qt, emulator and sysroot are external prerequisites. A desktop sysroot cannot establish compatibility with the board graphics drivers. Use QEMU user mode with its -L prefix, target Qt plugin and QML paths, offscreen QPA, software Qt Quick and a private GStreamer registry. Disable registry forking in user-mode emulation, limit plugin discovery to the required ARM64 plugins and supply only target library paths to the guest. See [the verification record](RELEASE_NOTES.md) for the executed subset. Run the full native suite and real display checks separately.

## Windows x64

Use Windows 11 x64 with PowerShell 7, MSVC 2022 x64 developer environment including the VC143 redistributable directory, CMake, Ninja and the matching Qt 6.8.2 MSVC kit with Qt Quick, Qt SQL, SQLite, tests and deployment tools. Run from the repository root with the kit bin on PATH and its prefix on CMAKE_PREFIX_PATH.

```powershell
cmake --preset release
if ($LASTEXITCODE) { throw 'Configure failed' }
cmake --build --preset release --parallel 3
if ($LASTEXITCODE) { throw 'Build failed' }
ctest --preset release --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed' }
./packaging/windows-portable.ps1
```

The script creates a fresh stage, deploys the Qt, QML, QPA, SQL and app-local MSVC runtime, creates a ZIP and re-extracts it. Both offscreen and Windows QPA simulation smoke checks must pass with development paths removed before promotion into dist/. The target is `arkabotics-gcs-0.15.0-research.1-windows-x64-telemetry.zip`. A clean Windows computer without Qt or Visual Studio is still required for release qualification. A manual GitHub Actions run saves the tested telemetry archive as a workflow artifact. Nothing publishes a GitHub Release automatically.

No Windows video build is supported by the existing adapters. Local file admission, recorder file operations and library ownership checks rely on Linux file descriptors and exclusive publication semantics. Adding codec DLLs cannot implement those services. A Windows port must first provide equivalent file identity, write, recovery and cancellation semantics, then verify a matching backend and runtime plugins. Preserve the current dependency boundaries. Review [Windows notices](../../packaging/WINDOWS-NOTICES.md) before distributing any Windows build.
