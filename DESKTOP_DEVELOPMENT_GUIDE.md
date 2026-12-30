# Desktop development · 0.16.0-research.1

Use the same Qt Quick shell, C++ presentation models, settings and media sessions on a workstation and controller. See [platform evidence](PLATFORM_COMPATIBILITY.md) before choosing a kit. The [user guide](USER_GUIDE.md) covers installation and operation without developer tools.

## Ubuntu 24.04 x64

From the repository root on a development machine with sudo and internet access run

```sh
scripts/linux/setup.sh
scripts/linux/build.sh debug test
scripts/linux/run.sh --preview 800x480
```

Setup installs Ubuntu build and multimedia packages and uses aqtinstall 3.2.1 in build/aqt to place Qt 6.8.2 in build/Qt. Ubuntu 24.04's system Qt is older than the required 6.8. To reuse a compatible desktop kit set GCS_QT_PREFIX to its gcc_64 directory before setup and keep it exported. The install-qt action supplies QT_ROOT_DIR in CI. Debian 13 developers with a system Qt kit can use build.sh and run.sh directly after following the [Linux dependencies](docs/EMBEDDED_LINUX.md). Use a fresh build directory when changing kits. Set JOBS for a different build concurrency. It defaults to two.

## Windows 10/11 x64 candidate

For the **telemetry installer**, use the [Windows x64 installer workflow](.github/workflows/windows-installer.yml) with `telemetry` selected. Publication is opt-in and restricted to the matching release sources on main. To reproduce locally, use PowerShell 7 in a VS 2022 x64 developer shell with CMake, Ninja, Qt 6.8.2 MSVC and Inno Setup 6 on PATH.

```powershell
cmake --preset release
cmake --build --preset release --parallel 3
$env:QT_QPA_FONTDIR = "$env:WINDIR\Fonts"
ctest --preset release
./packaging/windows-portable.ps1 -Installer
```

Run each command only after the previous one succeeds. The ZIP, installer and SHA-256 files go to `dist`. The [Windows Server 2022 run](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52667077620) also checked a fresh installation, Start menu shortcut, startup and removal on a disposable runner. Keep `-Installer` off for the original portable ZIP alone.

### Windows multimedia development

**Automated SDK setup is blocked.** The [1.26.2 MSI download](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52667074321) returned HTTP 404. The [1.26.10 MSI](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52667631109) and [1.28.9 unified installer](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52668095630) matched their WinGet hashes but failed the required Authenticode check. The experimental downloads were removed from the setup script. Supply an independently trusted MSVC SDK before running the multimedia commands below.

Use PowerShell 7 x64 and a VS 2022 x64 Developer PowerShell environment with Desktop development with C++, Windows SDK, CMake 3.25+, Ninja, Python 3.11+ and FFmpeg with libvpx and libx264 on PATH. Use Inno Setup 6 for release packaging. Run setup with administrator privileges for the MSI installation. Use an ordinary developer shell for subsequent work.

```powershell
./scripts/windows/setup.ps1
./scripts/windows/build.ps1 debug -Test
./scripts/windows/run.ps1 --preview 1024x600
```

Setup downloads the Qt 6.8.2 win64_msvc2022_64 kit and checks GStreamer plugins. If an MSI signature cannot be verified or downloads are restricted, install both trusted GStreamer 1.26.2 x86-64 MSVC runtime and development kits with complete plugin selections. Set GSTREAMER_1_0_ROOT_MSVC_X86_64 to the installation root and GCS_QT_PREFIX to the matching msvc2022_64 kit. Never mix MinGW and MSVC. The windows-debug preset uses /Od /Zi /Ob0 with RelWithDebInfo to retain the shared release CRT and Qt ABI used by the SDK's file descriptor elements. The original debug preset remains a full debug CRT telemetry build.

## Window and controller checks

Both launchers pass --desktop. A direct launch without flags retains normal maximized startup. Use --fullscreen for an actual fullscreen window. F11 toggles it in desktop mode. Ctrl+1 through Ctrl+6 select View, Map, Health, Inputs, Logs and Setup. On Inputs use mouse or touch and hold arrow keys for a read-only simulated two-axis stick. Losing focus clears held state. No controller commands are sent.

```sh
scripts/linux/run.sh --scenario delayed --seed 42
scripts/linux/run.sh --recording "$PWD/tests/fixtures/flight.csv"
scripts/linux/run.sh --video-camera 0
mkdir -p "$HOME/gcs-test"
scripts/linux/run.sh --video-file "$HOME/Videos/Alpine.webm" --video-dir "$HOME/gcs-test"
QT_SCALE_FACTOR=0.5 scripts/linux/run.sh --preview 1920x1080
GCS_BUILD=release scripts/linux/run.sh --fullscreen --profile efficiency
```

The same flags work on Windows. For a temporary scale use `$env:QT_SCALE_FACTOR='0.75'` and then `Remove-Item Env:QT_SCALE_FACTOR`. Use GCS_BUILD=release for the Release launcher. Preview accepts exactly one of 800x480, 1024x600, 1280x720 or 1920x1080. The client area stays fixed in Qt logical pixels. Choose a scale that fits the available desktop including its native DPI factor. The window title identifies preview mode. Fullscreen and portrait previews are rejected. This checks content fit and interaction. It does not emulate pixel density, device drivers, latency, throttling or touch accuracy.

The standard desktop session starts the normal simulation and, in media builds, a local video test pattern. CSV and video clocks are independent. Use either one file or a camera. A camera that cannot negotiate compatible raw video can fail even when a capture plugin is present. Check source, rate and free space, confirm recording, change workspace and stop there. Wait for validation and verify the saved clip in the library. Use disposable local data. The Qt settings and profile store is shared with ordinary launches. Set XDG_CONFIG_HOME and XDG_DATA_HOME to private test directories on Linux to isolate experiments.

## Edit, inspect and package

CMake presets linux-debug, linux-release, windows-debug and windows-release use independent Ninja build trees. After a QML edit, stop the app, run `cmake --build --preset linux-debug --target gcs` and relaunch. Substitute windows-debug from a shell initialized with `. ./scripts/windows/kit.ps1`. Static QML modules and compiled resources require this incremental rebuild. There is no live code injection. Use the check-qml target for linting. Use `GCS_QML_PROFILING=ON scripts/linux/build.sh debug` or `./scripts/windows/build.ps1 debug -ProfileQml` with Qt Creator's QML Profiler. See [debugging](DEBUGGING_GUIDE.md) for qmlprofiler and GStreamer traces. Never distribute a profiling build.

Use QSG_INFO=1 for renderer diagnostics. Capture the desktop.firstSwap JSON line from Qt logging or the Windows debugger. Its graphicsApi value is the runtime QSGRendererInterface enum. Inspect the bounded application Logs and export an Engineering report. `build/linux-release/bin/gcs_media_probe --capabilities` reports installed video elements. Use QT_QUICK_BACKEND=software for a diagnostic fallback if the GPU driver fails. Unset it before measuring acceleration. Unsupported codecs produce an error. No implicit quality reduction is allowed.

```sh
scripts/linux/build.sh release test
python3 packaging/ubuntu.py
```

The Ubuntu packager requires Python 3.12+, a matching Qt kit with qtpaths and the x64 Linux Release build. It bundles Qt, matching ICU, QML, QSQLITE and XCB/XWayland. GStreamer and platform libraries are OS dependencies declared in packaging/ubuntu.control. The tar.gz uses the same payload. Run its launcher so paths resolve after extraction. Do not install both architectures on one root filesystem.

```powershell
./scripts/windows/build.ps1 release -Test
./packaging/windows-portable.ps1 -Media
```

Windows packaging uses windeployqt, the VS redistributable CRT, dumpbin and Inno Setup. It checks a fresh ZIP extraction with a restricted PATH before compiling the per-user installer. Multimedia outputs and SHA-256 sidecars go to dist/desktop. Review third-party notices and redistribution rights before sharing. No code signing or release publication is automatic.

## CI and board verification

The desktop-distribution workflow exercises desktop multimedia builds and tests beside the original SDK-free matrix. It stages Ubuntu packages and tests installation in a clean 24.04 container. Manual runs add a separate 26.04 compatibility check. Windows CI also exercises installation and removal. Debian trixie uses an ARM64 hosted runner when available. A trusted main-branch dispatch can select the dedicated uno-q runner and protected environment to test the extracted package offscreen. Restrict that runner to trusted workflows. This does not install on the board or exercise the physical touchscreen. For a board connected only to your PC use packaging/deploy-uno.sh beside the ARM64 package and checksum, then follow [hardware checks](docs/EMBEDDED_LINUX.md).
