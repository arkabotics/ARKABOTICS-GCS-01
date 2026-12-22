# Embedded optimization guide

**M14 · Applies to every remaining milestone.** Start from the smallest supported workload, measure it, then add one cost at a time. Use [embedded targets and results](PERFORMANCE_BUDGET.md#embedded-gates), [verification](TEST_STRATEGY.md#embedded-regression-checks) and [ADR 0009](docs/adr/0009-resource-profiles.md) together. The [Linux media build](docs/EMBEDDED_LINUX.md) opens Live View and supports opt-in VP8 recording. The separate [local media probe](docs/MEDIA_FOUNDATION.md) exercises the same pipeline. Board qualification remains open.

## Reference and evidence

The supplied development reference is the Arduino UNO Q 4 GB with Qualcomm Dragonwing QRB2210, four Cortex-A53 cores up to 2 GHz, Adreno 702, 4 GB LPDDR4X, 32 GB eMMC, Debian ARM64 and a companion STM32U585. Treat H.264 and H.265 capabilities as candidates. Verify **decode and encode separately** for each profile, level, bit depth, pixel format, resolution, frame rate and concurrency combination. Component specifications alone say nothing about deployed drivers, Linux userspace, thermal capacity or codec rights. Check the actual board revision and [vendor board documentation](https://docs.arduino.cc/hardware/uno-q/) before testing.

Qt and C++ run on the Linux processor. No work is assigned to the MCU. No dependency on a particular SoC, display, SDK, frequency governor, cooling system or battery. The Linux image, Qt 6.8+ kit, RAM available after OS and graphics reservations, eMMC free space, approved external storage, panel, brightness control and sensor access remain unknown. Record the board support package (BSP), kernel, firmware, architecture, compositor, power source and enclosure for each run. Keep compatible ARM64 and x86-64 paths on the same contracts.

## Launch profiles

Use [Performance & graphics](PERFORMANCE_CONFIGURATION.md) to change the active profile. Auto is the default. For a matched benchmark, pass `--profile efficiency`, `--profile balanced` or `--profile high-performance`. Record the effective preset for `auto` and the schema and exact values for `custom`. Isolate the user configuration between benchmark runs. The old `embedded-efficiency` spelling still works.

Efficiency releases inactive artwork and Setup, requests hidden graphics release, removes decorative motion, icons and translucency and uses manual device readings. Balanced keeps one preview and requests graphics retention. High Performance also retains an already visited Setup and requests scene retention. Both sample device information every five seconds only while Setup is active. Power saving overrides discretionary retention and periodic sampling in Custom.

These are Qt persistence **hints**. The render loop, operating system or context loss can override them. Test each hide and restore. No frequency control or guaranteed speedup. Switching tabs leaves the window exposed. Future pages must release their own heavy resources. Profiles never select a media format, scale video, change the telemetry clock, weaken error reporting, relax queue ceilings or change storage policy.

Future optional work may use these initial **upper bounds** once a feature exists. Idle collectors do no periodic work unless an active safety or integrity condition requires it. Keep bounded incident counters and fault reporting available even when the panel is closed.

| Optional work | Efficiency | Balanced | High Performance |
| --- | --- | --- | --- |
| Engineering summary while visible | One sample per 5 s | One per 2 s | One per second |
| Aggregate cache for secondary thumbnails or tiles | 8 MiB | 16 MiB | 32 MiB |
| Inactive heavy workspace resources | Release on exit | Retain only a bounded lightweight view state | At most one measured warm workspace within the same cache cap |

Require independent approval and tests before adding these consumers. Use the smaller of policy and available capacity. A preference cannot create a missing decoder, expand a hard limit or hide a degraded mode. Expose display preferences only where a supported public interface and permissions exist. Keep the previous setting on failure. Never auto-dim a critical view or alter system power or thermal controls.

## Foundation audit

| Current evidence | Embedded risk | Decision |
| --- | --- | --- |
| The GUI schedules a single Qt Concurrent telemetry read at a time. A 50 ms timer runs during Playing, Loading and Seeking. Idle, Paused, Ended and Failed stop it. | Wakeups during long reads and repeated thread-pool dispatch may cost energy. | Preserve deterministic playback and deadline handling. Measure wakeups before changing the scheduler. Avoid a polling loop for future media. |
| `SessionModel` formerly notified the warning binding on every snapshot. | Unchanged state repeatedly enters QML. | Notify on highest-priority notice or fault detail changes. Keep readings, snapshots and elapsed-second updates intact. Skip creating an unused source at idle launch. |
| One 1942 × 809 illustration, 2,473,283 compressed bytes. A four-byte decoded surface is about 5.99 MiB before padding. The preview is released outside View in Efficiency. | Decoded surfaces, texture uploads and caches can coexist. A PNG resize may still decode the original first. | Request at most one cached illustration. Check the reload cost against the memory recovered. Do not carry demonstration media into the production video package. |
| Source import holds a bounded input byte buffer and validated rows together. Map design allows a 64 MiB raster. | Coincident allocations can exceed steady-state estimates. | Check peaks with maximum CSV and future media active. Avoid concurrent raster replacements. Page large datasets and stream video from a verified handle. |
| M05 permits a 16 GiB video ceiling and proposes desktop timings. | A 32 GB nominal eMMC also holds the OS, updates and write overhead. Flash throughput can fall under heat. | Treat 16 GiB as a maximum only. Recalculate per volume, preserve update space and test sustained writes and abrupt removal. |
| Desktop CI uses a shared Qt runtime and a software renderer for tests. | Installed plugins, usable GPU acceleration and deployed footprint differ on ARM. | Inventory the actual runtime closure and verify the render and codec paths on target. |

## Implementation rules

1. **CPU.** Keep validation and computation in C++. Prefer queued events and one latest value per consumer. Justify each worker by blocking I/O, required affinity or measured parallel work. Keep bounded jobs, cancellation and stop priority. Avoid spin loops, per-frame task creation, blocking queued connections and ownership shared across unsynchronized callbacks.
2. **Rendering.** Preserve the day and night tokens, contrast and touch sizing. Keep effects local, avoid full-screen offscreen layers, blur and redundant transparency. Size assets for physical pixels and device scale. Avoid continually rebinding decode size during resize. Use `qt_add_qml_module`, generated QML cache code, `qmllint` and QML Profiler. Never rely on private scene-graph APIs.
3. **Workspace lifetime.** Lazily instantiate future heavy pages on first demand. Reuse small objects. On exit cancel queries, stop subscriptions, detach the display binding and retire textures on the render owner. Keep recording and indispensable fault channels alive. Evict optional resources by measured bytes before admitting replacements. Avoid repeated destruction of shared controls.
4. **Memory and media.** Use RAII, immutable leases and bounded pools. Account for concurrent decoded surfaces, conversion buffers, GPU imports, staging, file cache and resident memory without double counting shared pages. Record unknown ownership or opaque queues. Reject a profile whose limits cannot be enforced. Follow the [media resource rules](docs/MEDIA_ARCHITECTURE.md#embedded-media-path).
5. **Storage.** Ship the Release runtime, required plugins, imports, fonts, translations and license notices. Archive symbols separately by build ID. Exclude build trees, SDKs, profilers, test fixtures, unused engines and sample videos. Confirm dependencies on a clean image with no developer paths. Rotate redacted logs by configured count and bytes within the existing 4 × 2 MiB ceiling. Buffer and write off GUI. Suppress repeated faults with counts and preserve visible errors when writes fail.
6. **Power.** Pause inactive probes, avoid gratuitous redraws and keep diagnostics opt-in. Use documented read-only thermal, frequency and power interfaces or external instruments. Treat permission denial, missing sensors and unsupported units as unavailable. Never infer watts from CPU utilization. Respect platform protection and cease a trial on a critical alarm.

## Measurement procedure

Separate profiling from qualification. Compare the same build configuration before and after a change on the same hardware. Report missing capabilities explicitly.

### Graphics and QML

Run on a real display with the target compositor and an active matching Qt kit. Leave renderer selection to Qt unless deliberately comparing documented options. Use `QSG_INFO=1` for a diagnostic run. Capture the reported backend, renderer or adapter string and software fallback warnings. In tests inspect `QQuickWindow::rendererInterface()->graphicsApi()` after scene graph initialization. An OpenGL or Vulkan label alone cannot rule out CPU rasterization. Require driver and device evidence plus a hardware counter or trace. The offscreen software test establishes bindings only.

```sh
QSG_INFO=1 ./build/release/bin/gcs --profile embedded-efficiency --scenario normal --seed 42
cmake -S . -B build/qml-trace -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-DQT_QML_DEBUG -DBUILD_TESTING=ON
cmake --build build/qml-trace --target shell_ui_test --parallel 2
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software qmlprofiler --include binding,animations,scenegraph -o build/shell.qtd ./build/qml-trace/tests/shell_ui_test playbackAndTheme
```

Use QML debugging only in an isolated development build with a local profiler. Open the trace in Qt Creator. Compare binding counts, component creation, allocations and animation work in equivalent intervals. Run the normal non-debugging build for gates. Compare actual display timing with the [presentation protocol](PERFORMANCE_BUDGET.md#interpreting-evidence).

### Linux and native tools

- For the running PID, sample `/proc/<pid>/stat` user and system ticks, `/proc/<pid>/status` RSS, high water and threads, and `smaps_rollup` proportional size where accessible. Record `getconf CLK_TCK`, the CPU affinity and cgroup quota. Read system available memory and swap separately. Use a supervisor, never synchronous QML reads.
- Where installed and permitted, use `pidstat -u -r -w -p <pid> 1`, `perf stat -p <pid> -- sleep 60` and a short symbolized `perf record -g -p <pid> -- sleep 30`. Inspect context switches, cycles and stacks. Report unsupported counters. On Windows use ETW/WPA and the graphics and working-set counters for the chosen driver.
- For a future GStreamer probe, use `gst-inspect-1.0` to enumerate actual factories, caps and tracers. Verify selected elements, allocator and negotiated memory. On an equipped build use the supported latency tracer with `GST_TRACERS=latency GST_DEBUG=GST_TRACER:7` in a separate short run. Collect queue high water, buffer ownership and QoS drops. Do not ship tracing enabled. Never infer hardware execution from a factory name alone.
- On physical hardware correlate GPU busy counters, frequency and throttling events only where the BSP documents the units. Identify thermal zones by type. Log ambient temperature, panel brightness, charge state and power source. Use an inline power meter at a defined boundary or validated platform telemetry. Repeat at fixed brightness with the same enclosure and no unrelated workloads.

### Evidence for each milestone

Record revision, toolchain, dependency delta, target, profile, source or fixture hash, workload duration, display configuration, backend, power conditions, limits, expected failure behavior and raw counter availability. Compare idle, active, stress and recovery costs for affected components. Report measurements, regressions, reason for any exception and remaining target work. A missed gate requires investigation or a documented review decision. Never silently loosen a limit or substitute a desktop run for device evidence.

## Recording qualification

The [M07 bridge](docs/RECORDING_ARCHITECTURE.md#implemented-path) spends a private frame copy to avoid starving preview. Measure source callback cost, raw queue occupancy, codec pools, output latency, validation time and thermal drift on the chosen device. Compare [the matched software workloads](docs/PERFORMANCE_BUDGET.md#m07-concurrent-recording) with a future encoded remux path. Preserve geometry, cadence and the publication checks. Do not fill eMMC with benchmark media or treat desktop measurements as handheld evidence.
