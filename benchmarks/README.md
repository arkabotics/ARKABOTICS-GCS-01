# Multimedia performance lab

See [the 0.15.1 desktop playback and recording comparison](results/m151-linux/README.md) for the short Linux probe, methods and measurement limits.

These are local Linux experiments on the M10 media path. [Recorded results and findings](results/m11-linux/README.md) belong to the hardware and build described in that directory. The [qualification protocol](../docs/PERFORMANCE_BUDGET.md) remains separate.

## Reproduce

Use [media prerequisites](../BUILD_GUIDE.md#live-view), Python 3.11+, FFmpeg with ffprobe, gst-launch-1.0, GStreamer coretracers and qmlprofiler from the same Qt kit. No additional application dependencies. Run from the repository root on a quiet machine, on writable local storage with at least 2 GiB available. Leave a recording reserve. Stop other builds, traces and test suites. Use a clean per-run result folder and a new private temporary directory. Keep the raw profiler traces and generated video out of Git.

```sh
cmake --preset media -DGCS_QML_PROFILING=OFF
cmake --build --preset media --parallel 3
cmake --build build/media --parallel 3 --target gcs_bench_ui gcs_bench_profile gcs_bench_copy
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software PYTHONDONTWRITEBYTECODE=1
unset GST_TRACERS GST_DEBUG GST_DEBUG_FILE QT_SCALE_FACTOR
export TMPDIR="$(mktemp -d)"
export GST_REGISTRY="$TMPDIR/registry.bin" XDG_CONFIG_HOME="$TMPDIR/config" XDG_DATA_HOME="$TMPDIR/data"
out="$(mktemp -d)"
build/media/bin/gcs_media_probe --capabilities
QSG_INFO=1 build/media/bin/gcs --smoke-test
python3 benchmarks/scripts/measure_media.py build/media/bin/gcs_media_probe --seconds 10 --compare-recording
(cd build/media/tests/multimedia && ./live_ui_test controlsAndNavigation restartAndFileActions diagnosticCost)
```

Run each command below separately so failed trials can be inspected. A nonzero exit is evidence to retain. The long run can report overdue validation even when a file is subsequently verified. The extended and matrix scripts remove their private disposable media after verification. Outputs contain observations and fixture generation parameters. Never substitute a real recordings directory for the scripts' disposable storage.

```sh
python3 -B benchmarks/scripts/test_benchmarks.py
python3 benchmarks/scripts/long_run.py build/media/bin/gcs_media_probe "$out/extended.json"
python3 benchmarks/scripts/finalization.py build/media "$out/finalization.json"
python3 benchmarks/scripts/finalization.py build/media "$out/finalization-120.json" --seconds 120
python3 benchmarks/scripts/suite.py build/media "$out/matrix"
build/media/benchmarks/gcs_bench_copy > "$out/copies.json"
python3 benchmarks/scripts/stages.py "$out/stages.json"
python3 benchmarks/scripts/trace_summary.py build/media "$out/profiles.json"
```

On a test machine with an authorized local raw V4L2 camera, specify its numeric device index explicitly. The run requests 15 s of presentation after startup. Use the negotiated geometry and rate in the result. A missing or incompatible device is a blocked workload. Never replace it with a generated feed in the camera column.

```sh
python3 benchmarks/scripts/long_run.py build/media/bin/gcs_media_probe "$out/camera.json" --camera 0
```

## Compare Engineering builds

For the original M11 comparison, keep the current benchmark harness fixed. Build the baseline from a separate disposable copy of this source with only `src/shell/DiagnosticTable.qml` taken from `6969ba9f5c27224b8e04dc7b024597cc1794617d`. Compare the two uninstrumented builds first, then repeat with QML debugging enabled in the dedicated tools. The commands below use the `out` directory and environment from above and require the original Git history. They leave the working checkout untouched.

```sh
base="$(mktemp -d)"
git ls-files -co --exclude-standard -z | tar -cf - --null -T - | tar -xf - -C "$base"
git show 6969ba9f5c27224b8e04dc7b024597cc1794617d:src/shell/DiagnosticTable.qml > "$base/src/shell/DiagnosticTable.qml"
(cd "$base" && cmake --preset media -DGCS_QML_PROFILING=OFF &&
 cmake --build build/media --parallel 3 --target gcs_bench_ui gcs_bench_profile)
tool=build/media/benchmarks
python3 benchmarks/scripts/compare_table.py "$base/$tool/gcs_bench_ui" "$tool/gcs_bench_ui" "$out/table.jsonl"
python3 benchmarks/scripts/compare_table.py --profile "$base/$tool/gcs_bench_profile" "$tool/gcs_bench_profile" "$out/table-traces.jsonl"
```

For a full baseline also build the default media targets in the disposable tree and run the initial checks, `suite.py` and `trace_summary.py` there before measuring the changed version. For the environment record `suite.py` uses Git HEAD when available. For a source archive, record the source revision and any local diff separately. The original baseline executables were saved before rebuilding in place. Each comparison script runs before, after, after, before in private directories. Compare runs with the same `diagnosticPoints`. An absent event type in `counts` means zero events in the retained interval. Omitted durations are unavailable. The trace cut is relative to profiler startup, while point counts cover the full application run.

## Workload and sampling contract

[linux.json](workloads/linux.json) defines the short screen. Use the same script revision, CPU limits, kit, plan, assets and display setup for A/B runs. Verify SHA-256 values and actual selected formats. Keep outputs in separate folders. Alternate baseline and candidate order across repetitions. Retain failures, abnormal exits and outliers. Compare medians for costs, and report tail percentiles and failures per run. Recheck decoded frame count, resolution, file size and publication, the entire regression suite and the relevant picture and recording gates before accepting an improvement.

- **Engine.** The existing `gcs_media_probe` uses the real session, native Qt surface, writer and independent verification, with the Efficiency profile and a 1280 × 720 window. The first 10 s screen adds the live paced pattern. The matrix runs three passes per file with source rotation and alternates preview-first and recording-first. Generate 10 s silent FFmpeg testsrc2, VP8 WebM or constrained baseline H.264 MP4. Playback is paced by the pipeline. Capture starts after the first delivered frame. Compare the decoded output with the accepted timeline, not the input file's total length. The writer validates all accepted timestamps and the container before publication. FFprobe then independently decodes and counts output frames. No visual equivalence test is implied by matching counts.
- **Sustained.** A single 300 s 720p30 paced pattern run requests 120 s of VP8 recording after Active. The source keeps running through validation and after publication. Sample at 1 s. Inspect early capture, finalization and late preview separately. This is a bounded stability screen. The eight-hour device soak, 10-minute repeated clips and external timing measurements are still required.
- **Window.** `gcs_bench_ui` links the unmodified bootstrap, controller, live session and shell. It supplies a fixed settings model with Balanced defaults and 1 s sampling. It omits telemetry, settings persistence and discovery. Wait for 30 textures and storage before measuring. Run equal 8 s windows with grid taps scheduled every 250 ms for off/on/on/off and capture. On leaves the full Live View visible with Engineering collection enabled. Engineering opens the smaller preview and graphs without grid taps. During navigation, record while alternating Setup and Live View every 500 ms. Check source identity, Stop access and final publication. Texture counts include intentional preview suppression while hidden.
- **Library.** Open two six-item pages from a new catalog with twelve independent copies of the three fixture types. Alternate pages eight more times with the existing 12-poster cache. Cold means an empty application cache for that page. Filesystem cache state is uncontrolled. Check all six thumbnail URLs. Report click to model ready and click to the following Qt swap. This does not prove that asynchronous texture uploads completed on a physical display.
- **Timing.** In the shell measure monotonic time just before mouse injection to the next observed Qt swap, including event dispatch and test harness overhead. Verify the commanded state. Record command time to observed Active, and Stop to observed publication plus library notification. State polling adds scheduling uncertainty. Nominal FPS, accepted frames, texture creation, window swaps and photons are distinct. There is no camera clock, sensor exposure, transmission, physical touch or display scanout measurement here. [M10 definitions](../docs/DIAGNOSTICS.md#measurement-boundaries) apply to the application report.
- **Resources.** The external parent uses a monotonic process interval and child user plus system CPU, 100% per logical core. This includes startup, teardown and finalization. FFmpeg generation and independent FFprobe checks are outside it. Shell active CPU uses the child process clock over the action loop only. Linux `/proc` samples are nominally 1 s for the engine and 0.5 s for the shell. RSS can include shared pages and miss peaks. File descriptors, thread counts and main-thread context switches are snapshots. Thread CPU sums sampled task tick deltas, grouped by kernel name and keyed by task identity. Exited tasks can be missed. Process write_bytes includes all kernel-accounted writes and buffered activity. It is not a physical disk speed test.
- **Isolation.** `stages.py` measures three whole-process CPU samples per 120-frame unpaced GStreamer graph. Compare raw BGRx test pattern, added I420 conversion, then added VP8 encoding with production parameters. Compare a separate H.264 decode against the same input with BGRx output conversion. Differences of medians estimate incremental work. No appsrc, pacing, mux, disk or GUI is in those deltas. `gcs_bench_copy` exercises the real private slot constructor 300 times per size on a repeated source buffer with one live allocation. CPU includes release. Wall percentiles cover allocation and copy only. Cache reuse here can understate production costs.
- **Developer tracing.** Only `gcs_bench_profile` enables QML debugging. Use it with a trusted local profiler. The script discards the first two seconds of QML ranges and summarizes creation, binding and signal counts by location. Inclusive durations can overlap. GStreamer stats and rusage run separately during a short test-pattern recording. Pad crossings can share buffers. Never add pad bytes as a memory-copy total. The known incompatible latency tracer is excluded. [Trace precautions](../DEBUGGING_GUIDE.md#engineering-traces) apply.
- **Publication follow-up.** After 30 or 120 s of full-window capture, repeat six unpaced reads of that same disposable WebM in the order demux, decode, decode, demux, demux, decode. Both graphs use filesrc, matroskademux, VP8 caps and fakesink with sync disabled. Only decode adds vp8dec. This includes process startup on warm local storage. It excludes the real verifier's appsink, detailed checks, file sync and library. The UI's Stop interval includes those stages. The harness waits up to 30 s to observe a terminal state. `capturePassed` concerns file creation and playback. `stopWithin3s` checks the UI interval separately. The script exits nonzero if it exceeds 3 s. A single follow-up does not establish a percentile.

The benchmark scripts collect machine and process metadata. Inspect results before sharing. For the original M11 run we removed recording UUIDs and creation times from the initial probe log and summarized raw traces. Stage timings use child CPU and monotonic wall time. Wall time includes process wait granularity. Run all commands from the relevant source root.

## M12 supporting workspaces

Use the same Linux release kit, isolated configuration and offscreen software backend above. Save an M11 `gcs_bench_ui` binary before rebuilding. The comparison flag is optional for new trials. A missing baseline produces current-only measurements. Run on an idle machine after the builds, tests and profilers have stopped.

```sh
cmake --build build/media --target gcs_bench_ui --parallel 3
python3 benchmarks/scripts/workspaces.py build/media "$out/workspaces.jsonl" --baseline "$m11_binary"
```

For each of off, capture and navigation, run M11, M12, M12, M11 for six seconds apiece following the existing warm-up. For those identical scenarios the optional telemetry runner, settings controller, discovery and event store are absent in both builds. Two additional M12-only runs exercise the session runner, simulation playing from 90 s, event journal in temporary storage and live capture. Device discovery is omitted in this controlled harness. Each six-second tour visits Map, Health, Inputs, Logs, Setup and View twice. Use the same one-second diagnostic sampling configuration with Engineering collection off. Each dwell is scheduled for 500 ms. Stop and session identity must survive the tour. Navigation timings start just before the tab click, after opening the Live menu if needed. Verify a single publication and independently decode the output. See [measurements](results/m12-linux/README.md).

## Fullscreen device runs

Follow the [native preparation steps](../docs/EMBEDDED_LINUX.md). Run as the graphical session user. Keep a separate result directory for each board, image and revision. Start with a disposable persistent filesystem on the intended volume, at least 2 GiB free and additional headroom for real recordings. Do not benchmark a RAM-backed temp directory as flash. Check the resolved device with `findmnt`. These examples use the home volume. Change the parent if necessary.

```sh
umask 077
export TMPDIR="$(mktemp -d "$HOME/gcs-scratch.XXXXXX")"
out="$(mktemp -d "$HOME/gcs-results.XXXXXX")"
findmnt -T "$TMPDIR"
export GST_REGISTRY="$TMPDIR/registry.bin" PYTHONDONTWRITEBYTECODE=1
unset QT_QUICK_BACKEND QMLSCENE_DEVICE QSG_RHI_BACKEND QT_SCALE_FACTOR
unset GST_DEBUG GST_TRACERS GST_DEBUG_FILE QSG_INFO
lab=benchmarks/scripts
probe=build/media/bin/gcs_media_probe
python3 "$lab/device.py" "$TMPDIR" > "$out/board.json"
QT_QPA_PLATFORM=offscreen "$probe" --capabilities > "$out/factories.json"
python3 "$lab/device.py" "$TMPDIR" --sync-write > "$out/storage.json"
```

The inventory lists node names without opening cameras or reading input events. The optional storage test writes **32 MiB** in a new temporary file, syncing after each 1 MiB block. It reports all write-plus-fdatasync intervals and total MiB divided by their summed monotonic durations. Data generation, open and cleanup are outside the measurement. It respects a 2 GiB initial free-space floor. Check the slowest interval and repeat on each candidate volume. This is a short filesystem screen. Cache effects, sustained bandwidth, wear, power-loss durability and the 10-minute E09 gate require separate evidence.

Run each line independently and keep failed runs. Start with the original 1280 × 720 offscreen software control. Then exercise fullscreen on the real display. Select one of `wayland`, `xcb` or `eglfs` explicitly. Ensure the version of the board's FFmpeg includes the requested encoders. The profiler is optional for this matrix. The dedicated trace tool still requires it.

```sh
python3 "$lab/suite.py" build/media "$out/control"
python3 "$lab/workspaces.py" build/media "$out/control-tour.jsonl"
python3 "$lab/long_run.py" "$probe" "$out/control-extended.json"
python3 "$lab/finalization.py" build/media "$out/control-stop.json" --seconds 120

panel=wayland
python3 "$lab/suite.py" build/media "$out/panel" --display "$panel"
python3 "$lab/workspaces.py" build/media "$out/panel-tour.jsonl" --display "$panel"
python3 "$lab/long_run.py" "$probe" "$out/panel-extended.json" --display "$panel"
python3 "$lab/finalization.py" build/media "$out/panel-stop.json" --seconds 120 --display "$panel"
```

Only when authorized and the raw V4L2 capture index has been positively identified, replace 0 below with that index. Check the camera on both paths. The separate pattern workload never substitutes for a missing camera.

```sh
python3 "$lab/long_run.py" "$probe" "$out/control-camera.json" --camera 0
python3 "$lab/long_run.py" "$probe" "$out/panel-camera.json" --camera 0 --display "$panel"
```

- Compare the control first against the [M14 host](results/m14-linux/README.md) and [M11 results](results/m11-linux/README.md). Check Git revision plus local changes, file and plan hashes, active decoder, renderer, geometry and capture mode. Report per-workload median CPU differences in percentage points, peak RSS differences in MiB, actual counts and worst gaps. If fixture hashes differ, describe each result separately or transfer identical trusted fixtures for a matched run. The panel run also changes the display stack and may change resolution.
- A device run clears headless Qt Quick overrides and requests fullscreen. The tools retain actual QPA, logical dimensions and scene graph API. `displayMatched` checks QPA, fullscreen state and a recognized renderer. A software-rendered window can satisfy these checks. Verify physical display, acceleration and power separately. The media probe uses Efficiency. The scripted UI retains the earlier Balanced settings for comparison.
- During device runs, the external observer samples readable Linux thermal zones (millidegrees Celsius), cpufreq policies (scaling kHz) and DRM `gpu_busy_percent` (device-wide percent where exposed) at most once a second. Missing interfaces yield no series and unreadable or invalid readings are null. Identify the correct sensor, driver semantics and throttle indicators independently. A frequency change alone does not prove throttling. No sysfs controls are written.
- Review `passed` and `stopWithin3s` separately on UI recordings. A deadline miss returns a failing suite status even when publication succeeds. Current UI trials require the accepted count to match FFprobe exactly, zero partial files, and for workspace tours all 12 steps ending in Live View. An explicitly supplied M11 baseline lacks accepted counts and platform reporting. Treat it as historical comparison only. Counts alone cannot prove sequence identity. Use uniquely marked qualification clips. Extended and camera trials require the duration timer to fire, successful cleanup and real frame delivery. The scripts use disposable test output, never the user's library. Retain the JSON evidence before archiving the trial.
- Use the [sustained workload definitions](../docs/PERFORMANCE_BUDGET.md#workload-definitions) separately. Do not count repeated short application launches as a single process soak.

## M17 loopback video

[Reproduce the network workloads](results/m17-linux/README.md) with disposable H.264 fixtures and the existing native probe. Compare preview, recording, deliberate loss and sustained preview separately. The larger recording trial failed and remains unqualified.

For the map and video coexistence workload, see the [MAP-06 benchmark procedure](../docs/MAP_06.md#benchmark-procedure).
