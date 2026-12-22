# ARKABOTICS-GCS-01

**M17 development tree** · [Network video](docs/M17_NETWORK_VIDEO.md) · [Verification](docs/M17_VERIFICATION.md). The previously packaged M16 baseline is separate.

**[0.16.0-research.1 hardening candidate](docs/release/RESEARCH_0.16.0.md)** · [Validation](docs/MILESTONE_16_VALIDATION_REPORT.md) · [Recovery guide](docs/FAILURE_RECOVERY_GUIDE.md). Local research use only. The long recording deadline remains open.

**[0.15.1 desktop development](DESKTOP_DEVELOPMENT_GUIDE.md)** · [Platform verification and gaps](PLATFORM_COMPATIBILITY.md) · [Install or uninstall](USER_GUIDE.md). The desktop launchers use the same application and sessions as embedded builds. The 0.15.0 results below are historical.

**[ARM64 Debian package](docs/release/RELEASE_NOTES.md)** · [Installation and operation](USER_GUIDE.md) · [Distribution build](docs/release/DISTRIBUTION.md). The ARM64 release was exercised under emulation. Hardware deployment and Windows packaging are pending.

**[0.15.0-research.1 · Linux research prototype](RELEASE.md)** · [Run locally](docs/release/README.md) · [Results and limits](docs/release/VERIFICATION.md) · [Portfolio](docs/release/PORTFOLIO.md)

![Live View with a local procedural video](docs/release/screenshots/live.png)

**Milestone 14 · [Embedded Linux deployment](docs/EMBEDDED_LINUX.md).** Native ARM64 build procedure, fullscreen startup, video smoke checks and [device workload instructions](benchmarks/README.md#fullscreen-device-runs). [Host results](benchmarks/results/m14-linux/README.md) are separate from pending board qualification.

Native C++20 and Qt Quick touchscreen research application. The optional Linux build opens [Live View](docs/DESIGN_SYSTEM.md#live-view). The SDK-free build opens telemetry. Both work offline. Map, Health, Inputs and Logs use local data. There are no aircraft connections or control functions.

**Milestone 12 · [Supporting workspaces](docs/WORKSPACES.md).** Use the ARKABOTICS menu in Live View or the lower navigation bar in the base build. Start simulation or open a telemetry CSV to review positions on a synthetic offline map. Inspect device and service health, local input, event history and Setup → About. See the [regression measurements](benchmarks/results/m12-linux/README.md).

**Milestone 11 · [Multimedia performance measurements](benchmarks/results/m11-linux/README.md).** The [benchmark guide](benchmarks/README.md) covers the offline workloads, QML Profiler and GStreamer traces. Engineering now reuses timing and resource rows across readings. The long recording missed its publication deadline and camera and device tests remain open.

To try [multimedia engineering diagnostics](docs/DIAGNOSTICS.md) with the [Qt and GStreamer prerequisites](BUILD_GUIDE.md#live-view) installed, run the following.

```sh
cmake --preset media
cmake --build --preset media --parallel 3
ctest --preset media
build/media/bin/gcs
```

Select **ARKABOTICS → Engineering** to start observation. Use **Sample** for manual readings, **Stop run** to freeze and **Export JSON** to save a report. Return to Live View to measure the full picture. See [measurement boundaries](docs/DIAGNOSTICS.md#measurement-boundaries), [developer traces](DEBUGGING_GUIDE.md#engineering-traces) and [media library and storage](docs/MEDIA_LIBRARY.md).

The default source is a live test pattern. Try `--video-file /absolute/path/clip.webm` for playback. Tap the picture to hide or restore controls. Select the red button to review the recording format and folder. Open the library below Record to browse, sort, search, play, seek and export videos. Only recordings whose verified publication still matches the file can be deleted. Open the Arkabotics menu for telemetry or the gear for Setup. See [window and recording ownership](docs/adr/0013-live-view-binding.md) and [UI timings](docs/PERFORMANCE_BUDGET.md#m08-live-view).

**Milestone 07 adds [independent local recording](docs/MEDIA_FOUNDATION.md#record-a-local-clip).** The optional Linux harness records video-only VP8/WebM on explicit request. It verifies the staged file before publication and reports the library event in JSON. See [limits](docs/RECORDING_ARCHITECTURE.md#implemented-path) and [concurrent measurements](docs/PERFORMANCE_BUDGET.md#m07-concurrent-recording).

**Milestone 06 adds an optional [local video engineering harness](docs/MEDIA_FOUNDATION.md).** Build with `-DGCS_MEDIA_GSTREAMER=ON` to run `gcs_media_probe` separately. It presents a synthetic live pattern, supported local files and a Linux raw-camera path where available. See [compatibility](docs/MEDIA_COMPATIBILITY.md#m06-prototype) and [initial measurements](docs/PERFORMANCE_BUDGET.md#m06-short-runs).

**Milestone 05.2 adds [hardware-adaptive preferences](PERFORMANCE_CONFIGURATION.md).** Open Setup to see the device readings and recommendation. Auto is the factory profile. Try `--profile efficiency` for a temporary launch override. The [revised product](PRODUCT_REQUIREMENTS.md) prioritizes live video and independent local recording. The [media architecture](docs/MEDIA_ARCHITECTURE.md), [input and backend contracts](docs/MEDIA_INTERFACE_CONTRACT.md), [recording design](docs/RECORDING_ARCHITECTURE.md) and [review decisions](DEVELOPMENT_PLAN.md#review-decisions) describe proposed work. The `--recording` argument still reads telemetry CSV.

Start with the [build guide](BUILD_GUIDE.md) for Qt 6.8 prerequisites and environment setup. From the checkout root with a compatible Qt kit active, run the following.

```sh
cmake --preset debug
cmake --build --preset debug --parallel 3
ctest --preset debug
```

Launch `build/debug/bin/gcs` on Linux or `build/debug/bin/gcs.exe` on Windows. Select **Start simulation** to begin. Use the ellipsis for session details and stop, or the sun and moon for temporary theme changes. To load a specific source, try `--scenario missing --seed 42` or `--recording tests/fixtures/flight.csv`. Tests run offscreen and verify the sample data and state changes.

- [Touchscreen shell and design system](docs/DESIGN_SYSTEM.md)
- [Session data flow, scenarios and CSV format](docs/SESSION_DATA_FLOW.md)
- [Architecture](ARCHITECTURE.md) and [development plan](DEVELOPMENT_PLAN.md)
- [Coding standard](CODING_STANDARD.md) and [debugging guide](DEBUGGING_GUIDE.md)
- [Test strategy](TEST_STRATEGY.md) and [performance budget](PERFORMANCE_BUDGET.md)
