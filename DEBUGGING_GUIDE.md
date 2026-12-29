# Debugging the shell and session

The [desktop guide](DESKTOP_DEVELOPMENT_GUIDE.md) describes developer presets, the first-swap JSON observation, QML profiling and software-renderer fallback. Distinguish plugin inventory from actual decoder use.

Start with the [Debug build](BUILD_GUIDE.md#configure-build-and-test). Use the same compiler, Qt kit and runtime environment that configured the tree. Run from the repository root.

## Supporting workspaces

If Map is empty, check the header source and clock, validity, coverage and the Trail switch. Use Logs → Telemetry to inspect a source row. An idle header is independent of media playback. Check the Device pause control and effective sampling mode for an unchanged host reading. Inputs requires the active window. A session-only event warning means persistence is unavailable. Check the SQLite plugin, writable local data location and free space. Preserve incompatible files for investigation. See [bounds and recovery](docs/WORKSPACES.md).

## Live View

For a staged Linux binary, run `QSG_INFO=1 ./gcs --fullscreen --media-smoke-test --video-file /absolute/test.webm` in the intended display session. A shell smoke pass alone says nothing about video. For dispatch errors inspect `QT_DEBUG_PLUGINS=1` on a separate launch, then compare actual QPA, scene graph and decoder with the [board inventory](docs/EMBEDDED_LINUX.md). Remove tracing before timing.

Check `build/media/bin/gcs --help` for `--video-file`. An idle telemetry screen on launch usually means the SDK-free preset is running. On the media build, start without video arguments to isolate the source using the local pattern. Compare it with the same file in the probe. Only a running camera receives a live camera label. The lower left shows the negotiated source rate. For delivery counts inspect the test output.

Run `ctest --test-dir build/media -V -R '^media[.]live_ui'`. To capture real window states, create an empty directory and set `GCS_LIVE_CAPTURE` to its absolute path for a single `media.live_ui` run. Optionally set `GCS_LIVE_FIXTURE` to a trusted, supported local video several seconds long. Use synthetic fixtures and inspect captures before sharing. They can contain video, path names and storage information.

If recording is disabled, check the storage button, available writer plugins, negotiated format and the current source. Refresh after restoring a volume. During finalization wait for a verified clip or a fault. The [SQLite catalog](docs/MEDIA_LIBRARY.md#storage-locations) survives exit. Check the active video directory, Qt SQL plugin, data permissions, mounted volume and file revision. Refresh to reconcile changes. Use `ctest --test-dir build/media -V -R "^media[.]library$"` to reproduce storage checks in temporary directories. A missing entry never authorizes deleting files.

## Recording faults

Use [the optional probe](docs/MEDIA_FOUNDATION.md#record-a-local-clip) on a trusted development directory. Check `webmRecordingFactories` first. Inspect `recording.phase` and `recording.error` separately from the preview error. `storage-access` covers unsuitable paths, locks have their own `storage-busy` code and `insufficient-space` includes the directory quota. An overload seals recording. Check input resolution, storage latency, CPU contention, `peakQueueBytes` and the stop deadline. Re-run `ctest --test-dir build/media -V -R '^media[.]recording$'` independently from compilation.

For incomplete results keep the original bytes isolated, including any uncertain final filename after a publication failure. Work from a copy on a trusted development volume and inspect frame counts and timestamps with FFprobe. Never manually rename a partial to claim success. Only a verified artifact produces a library event. After a blocked native operation wait for settlement before retrying.

## Isolate the failure

```sh
ctest --preset debug -N
ctest --preset debug -V -R '^bootstrap[.]unit$'
ctest --preset debug -V -R '^shell[.]'
ctest --preset debug -V -R '^app[.]smoke$'
ctest --preset debug -V -R '^(sources|session|recording|simulation)[.]'
```

Read `build/debug/Testing/Temporary/LastTest.log` immediately after a failing run. Each run can replace it. Check that the expected test functions actually ran.

| Symptom | Investigation |
| --- | --- |
| Qt6 or a component is missing | Check `CMAKE_PREFIX_PATH`, compiler architecture and Qt development packages. Inspect `Qt6_DIR` in the cache. Use a fresh build tree after changing kits. |
| No display, platform plugin failure or missing import | For headless runs use both offscreen settings below. Check the loaded platform, QML search paths and plugin dependencies. Never mix plugin versions. |
| Windows offscreen tests report `QFontDatabase: Cannot find font directory` | The Qt kit omits fonts. In PowerShell, run `$env:QT_QPA_FONTDIR = Join-Path $env:WINDIR 'Fonts'` before CTest, as CI does. Fix this warning first because `workspace.integration` treats warnings as failures. |
| QML lint reports `Quick.layout-positioning` | A layout controls its children's geometry. Use implicit sizes or `Layout.preferredWidth` and `Layout.preferredHeight` for a child's requested size. |
| Root creation fails | Break in `gcs::loadMainWindow`. Check the required application name, module URI, generated `build/debug/qml/Arkabotics/Shell/qmldir` and static plugin link. Read the original QML diagnostic before the bootstrap error. |
| Smoke test times out | Check the first swap, initial source result, queued callback and last-window close. A CTest timeout without the 15-second diagnostic may indicate a blocked GUI event loop. |
| Staged executable fails only after installation | Check native library resolution, Qt platform plugins and Qt Quick runtime modules. A staged binary can still depend on the development kit. |

For a Linux import trace, restrict the extra logging to a single launch.

```sh
QT_DEBUG_PLUGINS=1 QML_IMPORT_TRACE=1 QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  ./build/debug/bin/gcs --smoke-test
```

Trace output may contain local paths. Redact before sharing. In graphical sessions use the Debug executable with an installed debugger. Break at `main`, `gcs::loadMainWindow` and the frame callback. Use RelWithDebInfo and matching symbols for optimized failures. Keep symbols from the exact executable under investigation.

## Session and playback

Start with the [data flow](docs/SESSION_DATA_FLOW.md). Break at `Session::poll` and `Session::complete` on the GUI thread. Match the session ID, generation and request ID. An obsolete reply increments the discard counter and releases the worker. Inspect `SessionModel::publish` for the revision and validity seen by bindings. Long debugger stops can trigger the monotonic deadlines. Use `session.unit` to control time explicitly.

In a graphical session, the first command should show an interruption after about five seconds. Verify that navigation still works and **Clear** returns to idle. The second uses the offscreen smoke path and must exit with code 1 for the repeated timestamp on line 4.

```sh
./build/debug/bin/gcs --scenario interrupted
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ./build/debug/bin/gcs --smoke-test --recording tests/fixtures/corrupt.csv
```

When a recording fails before parsing, check the working directory, read permissions, file type, supported volume and size. On Windows, inspect Qt debug output in a debugger for the GUI executable. Do not log row contents or local paths in a bug report.

## Embedded diagnostics

Repeat with the same profile, source, seed, screen, brightness and power state. Follow the [measurement procedure](EMBEDDED_OPTIMIZATION_GUIDE.md#measurement-procedure) for renderer verification, QML Profiler, Linux counters and target-only media and thermal checks. On hide and restore check for lost graphics resources and a usable first interaction. Never interpret missing hardware metrics as zero.

## Inspect the shell

For layout issues, use the [capture procedure](TEST_STRATEGY.md#milestone-04-shell-checks) and record logical window size, platform font, device pixel ratio and rendering backend. A missing image should be diagnosed through the `Arkabotics.Shell` resource path. Missing metric values are expected at idle, after failure and when stale. Check the model's validity and age before changing the view. Missing QML types require the matching runtime modules and both generated module registrations.

## Sanitizers

```sh
cmake --preset sanitize
cmake --build --preset sanitize --parallel 3
ctest --preset sanitize
```

This separate tree enables `GCS_ENABLE_ASAN` and `GCS_ENABLE_UBSAN`. Set either option to `OFF` in a separate configuration to isolate a report. The combined preset requires GCC or a GNU-style Clang driver with both runtimes. MSVC and clang-cl are outside this sanitizer configuration. A failed link probe or runtime startup is a failed environment check.

Capture the first complete stack trace, compiler version and failing test. Keep sanitizers enabled while reproducing. Check that the failing frame belongs to project code before attributing it. These builds instrument the handwritten targets. The installed Qt binaries are separate. Never use sanitized timing for release acceptance.

## Performance preferences

In Setup compare Active, the highlighted draft and the observed renderer. Confirm the [profile precedence and file status](PERFORMANCE_CONFIGURATION.md#persistence-and-recovery) before diagnosing a mismatch. A saved renderer change requires a new process. Check `QSG_INFO=1`, `QT_QUICK_BACKEND` and the deployment kit. Offscreen software tests cannot certify GPU operation.

On Linux, isolate a test by setting `XDG_CONFIG_HOME` to an empty temporary directory before launch. Test `--profile auto` or `--profile efficiency` to bypass a problematic saved backend without changing the file. Retain any damaged file and backup for investigation. After an external modification, restart to reload before applying changes. A read-only newer file requires a compatible build.

## Local video probe

Run `build/media/bin/gcs_media_probe --capabilities` in the same runtime environment as the failing source. Inspect `gst-inspect-1.0` for the factories named in the [compatibility report](docs/MEDIA_COMPATIBILITY.md#m06-prototype). Check `QSG_INFO=1` on an actual window. A software renderer, a registry match and a hardware decoder are three separate observations.

For `source-unavailable` inspect local volume, file identity, file permissions or the explicit V4L2 device. For `unsupported-format` confirm the codec, upright progressive SDR format, dimensions and frame rate using a trusted fixture. For `source-interrupted` compare the last accepted PTS with the source timeline and re-open only after retirement. An overdue release blocks replacement. Capture owner thread stacks without destroying native buffers. Use `GST_DEBUG=2` only during a controlled diagnosis. Native logs may contain paths, so sanitize them before sharing. No per-frame tracing is needed for the [short benchmark](docs/PERFORMANCE_BUDGET.md#m06-short-runs).

## Engineering traces

For repeatable [local experiments](benchmarks/README.md), use the separate profile executable and the GStreamer stats and rusage summaries. Compare uninstrumented costs separately. If a run reports `saved` with `overdue`, preserve both flags. Correlate the writer queue, mux completion, validation read and library notification before attributing a delay to storage. Never bypass validation to clear the flag.

Use [Engineering](docs/DIAGNOSTICS.md) first. Compare the nominal rate with inbox and estimated presentation rates, then inspect source state, preview replacements, frame age and missed hooks. Make two samples in Manual mode. Use the event tab to locate recording transitions. Export only from a controlled run. Protect external profiler output separately because it can identify files, system resources and object addresses.

### GStreamer

Use a test-only working folder with spare space. The standard stats and resource-usage tracers are opt-in at process launch. The standalone probe and the application inspect registered active tracers through `gst_tracing_get_active_tracers()`. Prefer the bounded probe for troubleshooting. Use an absolute output filename for each process.

```sh
gst-inspect-1.0 coretracers
GST_TRACERS='stats;rusage' build/media/bin/gcs_media_probe --capabilities
GST_TRACERS='stats;rusage' GST_DEBUG_NO_COLOR=1 GST_DEBUG=GST_TRACER:7 \
  GST_DEBUG_FILE="$PWD/build/media/engineering-trace.log" \
  timeout 10s build/media/bin/gcs_media_probe --duration-ms 800
```

Inspect buffer, thread and process records with the matching GStreamer tools, or review the text log. High-volume native logs can change frame timing and fill storage. Leave all tracer variables unset in deployment. Debian 13 GStreamer 1.26.2 produced stats and resource records for both a local MP4 and a test pattern here. Its optional `latency` tracer timed out before normal completion, also with standalone `gst-launch-1.0` on a test pattern. Avoid that tracer on this kit. The application timing windows work without it.

### Qt Quick and QML

```sh
QSG_INFO=1 QSG_RENDER_TIMING=1 build/media/bin/gcs --smoke-test
cmake -S . -B build/qml-profile -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DGCS_MEDIA_GSTREAMER=ON -DGCS_QML_PROFILING=ON -DBUILD_TESTING=OFF
cmake --build build/qml-profile --target gcs --parallel 3
qmlprofiler --include scenegraph,creating,binding -o build/qml-profile/startup.qtd \
  "$PWD/build/qml-profile/bin/gcs" --smoke-test
```

The QML connector grants powerful debugging access. Use only on a trusted local machine. Launch through the local profiler and avoid exposing a TCP port. Omit `--smoke-test` for an interactive session and close the window to finish. Open the QTD trace in Qt Creator. Compare binding evaluation, object creation and scene graph activity while navigating. Renderer logging and timing detail vary by backend. The offscreen software run reported the backend only. Neither the connector nor disk tracing is necessary to collect a JSON report.

### Offline map diagnosis

Check `gcs --map-backend-info`, the selected XDG root, Qt SQLite driver and free space. Inspect any `tiles.sqlite.rejected` only after closing the application. Preserve uncertain files. A map outage does not indicate aircraft link loss. See [MAP-05](docs/MAP_05.md).
