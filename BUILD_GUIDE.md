# Building ARKABOTICS GCS-01

## Network video development

Use the existing media preset. The SDK-free shell does not receive video. See [runtime plugins and loopback checks](docs/M17_NETWORK_VIDEO.md). The Linux media test configuration requires Python 3, FFmpeg with libx264 and FFprobe. There is no new runtime SDK. Do not enable verbose native traces on confidential endpoints.

For 0.15.1 see [desktop build, launch and packaging](DESKTOP_DEVELOPMENT_GUIDE.md) and [qualification scope](PLATFORM_COMPATIBILITY.md). The original base and Linux media presets remain available.

For Debian ARM64 and the Windows telemetry edition follow the [distribution procedures](docs/release/DISTRIBUTION.md). Deployment instructions are in [USER_GUIDE.md](USER_GUIDE.md).

**M15 research package.** Follow the [clean build and CPack procedure](docs/release/VERIFICATION.md) for a versioned Linux multimedia archive. [Runtime prerequisites](docs/release/README.md) apply after extraction.

For native ARM64 Linux use the [board bring-up and deployment procedure](docs/EMBEDDED_LINUX.md). The standard media preset builds the same application on both architectures. Pass `--fullscreen` to request fullscreen instead of maximized startup. The media build adds `--media-smoke-test` to require a video texture and clean settlement. The original `--smoke-test` checks the shell and any requested telemetry only.

The SDK-free build starts with the [telemetry shell](docs/DESIGN_SYSTEM.md), deterministic simulation and CSV playback. The two telemetry fixtures are under `tests/fixtures`. The optional Linux build opens [Live View](#live-view). Run commands at the repository root.

## Toolchain

| Requirement | Reason | Linux cloud kit used for M06–M11 |
| --- | --- | --- |
| C++20 compiler and standard library | Standard C++ without language extensions | GCC 14.2.0 on Debian 13 x86-64 |
| CMake ≥ 3.25 and CTest | Preset schema 6, header file sets, test inventory and JUnit output | 3.31.6 |
| Ninja | Single-configuration builds in separate directories | 1.12.1 |
| Shared desktop Qt 6.8 or later | Qt Quick, Controls Basic, Templates, Layouts, Shapes, QML tools, platform plugins and Qt Concurrent | 6.8.2 |
| Qt Test and Qt Quick Test | Required by the test-enabled presets | 6.8.2 |
| Clang-Format and Clang-Tidy | Optional locally for compilation, required for quality checks | 19.1.7 |

Use the same Qt kit for CMake, runtime libraries, QML imports and platform plugins. The baseline is a build requirement. Only the versions actually exercised are verified. The default targets require no Qt Multimedia, GStreamer or SQLite development packages. An explicit `-DGCS_MEDIA_GSTREAMER=ON` enables Live View and the separate [video probe and fixture tests](docs/MEDIA_FOUNDATION.md#reproduce-the-prototype). Keep a separate build directory for it. The probe requires Qt Quick and GStreamer core, app and video. The base presets leave that option off. On Linux the same option includes `recording_test` and the [recording harness](docs/MEDIA_FOUNDATION.md#record-a-local-clip). Its test directory needs a supported local volume, over 580 MiB free and sparse file support. VP8 encoding and WebM muxing use the existing GStreamer plugins. Run `ctest --test-dir build/media -R '^media[.]recording$' --output-on-failure` for the writer checks. See the [compatibility review](docs/MEDIA_COMPATIBILITY.md#m06-prototype).

## Live View

On Linux, install the base Qt kit below and the [GStreamer packages and FFmpeg fixture tools](docs/MEDIA_FOUNDATION.md#reproduce-the-prototype). In the prepared cloud workspace source `/workspace/.gcs-tools/activate.sh` and then `/workspace/.gcs-tools/gst-1.26.2/activate.sh`. The `media` preset uses Release, tests and `GCS_MEDIA_GSTREAMER=ON`. M09 needs Qt SQL and the matching QSQLITE plugin (Debian `qt6-base-dev` and `libqt6sql6-sqlite`). The base presets require neither. See [library storage and use](docs/MEDIA_LIBRARY.md).

```sh
cmake --preset media
cmake --build --preset media --parallel 3
cmake --build build/media --target check-qml
ctest --preset media --output-on-failure
build/media/bin/gcs
```

Use one input per launch. With no video option the paced GStreamer test pattern starts automatically. Use `build/media/bin/gcs --video-file "$PWD/build/media/tests/multimedia/fixture.webm"` after CTest for short playback. Use trusted local WebM or MP4 files only. To activate an authorized V4L2 camera explicitly, use `build/media/bin/gcs --video-camera 0` with the appropriate numeric index. The camera remains active when navigating away.

Select an existing dedicated output folder with `--video-dir /absolute/path`. Otherwise the app uses Arkabotics under the Qt Movies location. It creates that folder on the first confirmed attempt. Review [volume and format limits](docs/RECORDING_ARCHITECTURE.md#implemented-path) before capturing. `--recording` still selects telemetry CSV. The probe remains separate. See [the Live View controls](docs/DESIGN_SYSTEM.md#live-view).

The [Engineering workspace](docs/DIAGNOSTICS.md) is part of the same media executable. No extra runtime SDK is needed. The tests use a writable temporary directory. `GCS_QML_PROFILING` defaults to OFF. Use a separate local build for [developer traces](DEBUGGING_GUIDE.md#engineering-traces) and never ship a build with QML debugging enabled.

## Workspace requirements

The desktop build detects Qt SQL from the same Qt 6.8 kit. Deploy the SQLite driver under `sqldrivers` for event persistence. On Debian the runtime package is `libqt6sql6-sqlite`. No direct SQLite C dependency or network map provider is introduced. Without Qt SQL or the driver the supporting workspaces run with a session-only event list and a visible warning. The optional media library retains its existing Qt SQL requirement. The Qt-free core build remains independent of SQL and graphics. See [workspace examples](docs/WORKSPACES.md) and run `ctest --test-dir build/debug -R workspace.integration --output-on-failure`.

## Optional performance tools

With the Linux media preset and tests enabled, explicitly build the [benchmark targets](benchmarks/README.md). These targets stay outside the default build and installation. Only the dedicated profiler executable enables QML debugging by default. Keep the normal media build at `GCS_QML_PROFILING=OFF` for measurements.

## Base installation

### Debian 13

On a normal Debian development machine with installation privileges, install the distribution packages, including the QML runtime modules.

```sh
sudo apt-get update
sudo apt-get install build-essential cmake ninja-build qt6-base-dev libqt6sql6-sqlite qt6-declarative-dev \
  qt6-base-dev-tools qt6-declarative-dev-tools qt6-qpa-plugins libxkbcommon-dev \
  qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtqml \
  qml6-module-qtqml-models qml6-module-qtqml-workerscript qml6-module-qttest \
  qml6-module-qtquick-controls qml6-module-qtquick-templates \
  qml6-module-qtquick-layouts qml6-module-qtquick-shapes fonts-noto-core \
  clang-format-19 clang-tidy-19
```

In the prepared Codex Linux workspace use the existing local kit instead. Activate it once per shell. This helper is outside the checkout.

```sh
cd /workspace/ARKABOTICS-GCS-01
. /workspace/.gcs-tools/activate.sh
```

For a separate Qt SDK, put its `bin` on PATH and set `CMAKE_PREFIX_PATH` to the kit root containing `lib/cmake/Qt6`. Keep paths out of tracked presets. Changing compilers or Qt kits requires a fresh build directory.

### Windows x64

Use Visual Studio 2022 C++ Build Tools and Windows SDK, Ninja, CMake and Qt 6.8.2 for MSVC 2022 x64 including Qt Quick, Controls, Shapes, Layouts, Qt Concurrent and the Qt test modules. Start an x64 Developer PowerShell. Adjust the example path for your installation.

```powershell
$env:CMAKE_PREFIX_PATH = "C:\Qt\6.8.2\msvc2022_64"
$env:Path = "$env:CMAKE_PREFIX_PATH\bin;$env:Path"
Get-Command cl, cmake, ninja, qtpaths6
```

Windows is a CI target. Local Linux results do not establish Windows compatibility.

## Configure, build and test

Run these in order from a clean checkout with the selected kit active. Each step must succeed before continuing.

```sh
cmake --list-presets=all
cmake --preset debug
cmake --build --preset debug --parallel 3
ctest --preset debug
```

Use the same preset for all three operations. Presets enable tests, export `compile_commands.json`, display failures and reject a zero-test run. The parallelism example suits the cloud instance. Reduce it on memory-constrained hosts.

| Preset | Build directory | Characteristics |
| --- | --- | --- |
| `debug` | `build/debug` | Debug symbols and development assertions |
| `release` | `build/release` | Optimized, assertions normally disabled |
| `relwithdebinfo` | `build/relwithdebinfo` | Optimized with symbols for profiling and crash analysis |
| `sanitize` | `build/sanitize` | Debug with AddressSanitizer and UndefinedBehaviorSanitizer on supported GCC or Clang drivers |

The compiler toolchain supplies the standard CMake configuration flags, including GCC's `-g` or MSVC's debug information and linker symbols. Project warnings apply to handwritten C++ targets. The sanitizers probe compiler and linker support at configure time. See [debugging](DEBUGGING_GUIDE.md) for individual switches.

To repeat the desktop matrix in a POSIX shell, run the following.

```sh
for preset in debug release relwithdebinfo; do
    cmake --preset "$preset" &&
    cmake --build --preset "$preset" --parallel 3 &&
    ctest --preset "$preset" || exit 1
done
```

To build only the executable without test dependencies, use a separate tree.

```sh
cmake -S . -B build/app-only -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/app-only --target gcs --parallel 3
```

To check that the domain, contracts, application and source services build independently of Qt, use the core configuration. It skips the desktop adapters and the Qt-based test harness.

```sh
cmake -S . -B build/core -G Ninja -DGCS_CORE_ONLY=ON -DBUILD_TESTING=OFF
cmake --build build/core --parallel 3
```

## Launch profiles

Choose at most one [startup profile](EMBEDDED_OPTIMIZATION_GUIDE.md#launch-profiles) per process. Without an override, the application loads [saved preferences](PERFORMANCE_CONFIGURATION.md#persistence-and-recovery) or defaults to `auto`. Choose `auto`, `efficiency`, `balanced`, `high-performance` or `custom`. The old `embedded-efficiency` key remains valid. An unknown value or a repeated option exits with a diagnostic. Use any profile with an existing source or without one. Profile selection requires no network, database or additional daemon.

```sh
./build/release/bin/gcs --profile efficiency --scenario normal --seed 42
./build/release/bin/gcs --profile balanced --recording tests/fixtures/flight.csv
./build/release/bin/gcs --profile high-performance
```

Use the [renderer and profiling checks](EMBEDDED_OPTIMIZATION_GUIDE.md#measurement-procedure) before claiming accelerated rendering. Do not deploy a build configured for QML debugging.

## Launch and stage

Run `./build/debug/bin/gcs` in a graphical Linux session or `.\build\debug\bin\gcs.exe` on Windows. The app opens maximized. Select **Start simulation** or use one of the command-line sources. Close the window to exit. CTest applies software rendering and the offscreen platform to tests only.

To select a source explicitly, run one of these commands. View updates the instrument strip. The landscape is static preview art.

```sh
./build/debug/bin/gcs --scenario normal --seed 42
./build/debug/bin/gcs --recording tests/fixtures/flight.csv
```

Use one [scenario](docs/SESSION_DATA_FLOW.md#deterministic-scenarios) with an optional unsigned 32-bit seed (default 1), or a trusted local CSV file. Invalid arguments fail immediately. Interactive source failures remain visible until cleared. With `--smoke-test`, a source error exits with code 1. The last valid sample remains visible at the end of playback until replay or stop.

For a display-free Linux run or an installation check with the active Qt runtime, use the following commands after building Release.

```sh
cmake --install build/release --prefix build/stage
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ./build/stage/bin/gcs --smoke-test --recording tests/fixtures/flight.csv
```

The smoke option waits for Qt Quick's first frame swap and the first sample when a source is selected. It closes the window through the GUI event loop and waits for shutdown. A missing root, premature exit or 15-second deadline fails the check. This short run does not reach later simulation faults. A CTest timeout also catches a blocked event loop. Software rendering does not qualify physical display performance.

The install rule stages the executable with its embedded application QML. Linux needs compatible Qt libraries, QML imports and platform plugins on the host. The Linux media build also installs a fullscreen desktop entry under `share/applications` and requires the media plugins and QSQLITE. On Windows, after the same install step, run `windeployqt --release --qmldir src/shell --include-plugins qoffscreen build/stage/bin/gcs.exe` from the kit. Validate runtime dependencies and licensing on a clean target before distribution. No standalone installer is produced.

## Pipeline

1. CMake configures C++20, target-local warning and sanitizer options, and checks direct project links. `qt_add_qml_module` registers the C++ presentation model in `Arkabotics.Presentation` and embeds `Arkabotics.Shell` with the local preview art. Qt links both static plugins. The Qt runtime itself is shared.
2. `gcs_bootstrap` links the shell plugin privately and dispatches source requests through Qt Concurrent. `gcs` selects the provider, loads per-user preferences asynchronously, injects the session and settings models and loads `Main` by module name. The shell is embedded. A relative telemetry CSV path resolves from the launch directory. The optional media build supplies a LiveModel and attaches one video surface after loading Main.
3. CTest runs [three foundation checks](TEST_STRATEGY.md#milestone-02-executable-checks), [six session checks](TEST_STRATEGY.md#milestone-03-session-checks), [shell checks](TEST_STRATEGY.md#milestone-04-shell-checks) and [profile checks](TEST_STRATEGY.md#embedded-regression-checks). Run the [quality commands](CODING_STANDARD.md#checks) after a Debug build.
4. [GitHub Actions](.github/workflows/build.yml) runs on pushes, pull requests and manual dispatch. The matrix covers Ubuntu 24.04 and Windows Server 2022 with Qt 6.8.2 across the three standard presets, plus a Linux sanitizer job. It builds the Qt-free core separately on Linux Debug, verifies JUnit test names and execution, runs static checks on Linux Debug and launches the staged Release executable on both systems. A Linux Debug follow-up builds the optional video targets in a separate directory, packages and smoke-tests the Linux archive, runs the media cases and checks the nested source files. The workflow does not publish releases.

Record the exact revision, OS, kit, compiler, preset and test output when reporting build issues. A hosted CI image and its package updates can change independently of the repository.

For the optional native map SDK, use the [MAP-01 version lock, build commands and compatibility matrix](docs/MAP_01.md). Pass `-DGCS_MAP_MAPLIBRE=ON` and the matching `QMapLibre_DIR` to a desktop or media preset for the [Liberty workspace and map regression tests](docs/MAP_02.md). The normal presets leave this option disabled.

### Live position input

Desktop builds use Qt Network from the Qt kit. Launch with `--live-position VEHICLE:PORT` for the [MAP-03 loopback gateway](docs/MAP_03.md). The Qt-free core retains position validation without the socket adapter.

### Offline map support

The optional native map module needs Qt SQL and its QSQLITE runtime driver for read-only cache inspection. Keep the plugin in the deployed Qt SQL driver directory. See [MAP-05](docs/MAP_05.md) for XDG storage selection, cache-only operation and testing.
