# M12 · Supporting workspace verification

## Reproduction

Run the [Linux protocol](../../README.md#m12-supporting-workspaces) with an M11 comparison binary saved before rebuilding. Use the [workspaces guide](../../../docs/WORKSPACES.md) for controls and memory, scheduling and storage limits. [Raw runs](workspaces.jsonl) contain binary hashes, process samples, UI responses and independent file counts. [CTest results](regression.json) list test names, durations and status.

Debian 13 x86-64 VM, AMD EPYC 9V74, five visible CPUs and a four-core quota, 32 GiB cgroup limit, overlay filesystem, GCC 14.2, CMake 3.31.6, Ninja, Qt 6.8.2, GStreamer 1.26.2. Linux media Release build, QML profiling off, 1280 × 720 offscreen Qt software rendering. Local synthetic 720p30 pattern and opt-in VP8/WebM capture. The M11 baseline was the built executable in the workspace before M12. The shared host is subject to scheduling noise.

Each phase runs six seconds after 30 textures of warm-up. CPU uses the application process clock over that phase, with 100% representing one logical core. Peak RSS uses process samples every 0.5 s across startup, the action phase and shutdown. Grid inputs run every 250 ms. Navigation inputs run every 500 ms. Timings start just before Qt input injection and end on the next observed window swap. The harness checks the commanded state. This is an application response proxy. It does not measure physical touch, first changed pixel, camera latency or end-to-end display latency.

A preliminary harness trial reached the popup before its layout settled and failed a combined navigation assertion. The harness now waits for the popup swap before hitting a menu tab and checks page selection, recording and Stop separately. A subsequent pilot completed all 12 steps. Pilot runs overlapped builds or tests and are excluded from the timed series. All timed attempts are retained.

## Observations

All 14 timed attempts passed. Each pair lists the two runs in execution order within a build and workload. Percentiles use nearest rank within one run, with 24 grid actions or 12 navigation actions. With only 12 actions, p95 and p99 both select the slowest action. The raw runs retain individual timings.

| Action during presentation | Build | CPU % | Peak RSS MiB | Delivered frames | Input to swap p50 ms | p95 ms | p99 ms | Stop to library ms |
|---|---|---|---|---|---|---|---|---|
| Grid | M11 | 11.41 / 10.88 | 63.44 / 63.41 | 180 / 180 | 7.28 / 7.25 | 10.99 / 8.55 | 13.97 / 8.62 | — |
| Grid | M12 | 12.32 / 11.40 | 67.40 / 63.82 | 180 / 180 | 6.35 / 7.03 | 10.01 / 19.71 | 36.73 / 24.59 | — |
| Grid, recording | M11 | 63.92 / 56.68 | 104.01 / 104.11 | 181 / 180 | 7.07 / 6.67 | 9.35 / 9.24 | 9.66 / 16.55 | 589 / 590 |
| Grid, recording | M12 | 60.44 / 67.19 | 107.86 / 111.41 | 180 / 181 | 7.21 / 6.42 | 12.66 / 11.03 | 18.90 / 12.29 | 607 / 576 |
| Setup and View, recording | M11 | 56.98 / 61.62 | 106.35 / 109.87 | 180 / 181 | 8.61 / 9.55 | 29.97 / 33.39 | 29.97 / 33.39 | 638 / 579 |
| Setup and View, recording | M12 | 56.10 / 57.62 | 110.45 / 110.46 | 180 / 180 | 10.15 / 11.31 | 17.92 / 31.62 | 17.92 / 31.62 | 570 / 555 |
| Full tour, recording | M12 | 55.08 / 57.12 | 114.72 / 114.79 | 180 / 180 | 11.37 / 9.42 | 29.04 / 45.73 | 29.04 / 45.73 | 579 / 514 |

**Video and recording.** The preview inbox counted zero replacements in every run. Both full tours completed two cycles of Map, Health, Inputs, Logs, Setup and View. The surface was hidden for about five sixths of each tour, so it produced 31 and 33 textures while delivery continued. These counts cannot establish physical display cadence. All ten captures produced one publication each. Independent FFprobe checks counted 183–184 decoded frames per file. Capture spans the action phase and the start and stop transitions.

**Costs to follow up.** The highest sampled RSS for recording with grid actions rose 7.29 MiB from M11. Both M12 p95 values in that workload exceeded the M11 pair. The presentation-only trial also showed a 36.73 ms outlier. CPU ranges overlapped and the paired Setup navigation maxima were similar. The full tour adds page construction, history projection and input observation to the workload and has no equivalent M11 route. Repeat with longer matched runs and allocation traces before attributing changes to individual components. The [embedded response gate](../../../PERFORMANCE_BUDGET.md#embedded-gates) still needs 200 matched actions and visible feedback evidence.

## Build and regression checks

```sh
cmake --preset debug
cmake --build --preset debug --parallel 2
cmake --build --preset debug --target check-qml
ctest --preset debug --output-on-failure
cmake --preset media
cmake --build build/media --parallel 3 --target gcs_bench_ui gcs_bench_profile gcs_bench_copy check-qml
cmake --build --preset media --parallel 3
ctest --preset media --output-on-failure
python3 -B benchmarks/scripts/test_benchmarks.py
python3 benchmarks/scripts/workspaces.py build/media "$out/workspaces.jsonl" --baseline "$m11_binary"
```

The debug build passed 17/17 CTest cases and the media build passed 28/28, with no skipped tests. Five benchmark script checks passed. QML lint, Clang-Format 19, changed C++ file analysis with Clang-Tidy 19 and Git whitespace checks passed after fixes. The media UI regression includes active recording through all four new pages, Stop access, return to the same video session, a single library publication and playback of the file at normal and 150% scale.

## Dependencies and limits

No media backend or encoding change. Qt SQL and the SQLite driver, already used by the media build, are optional for event persistence in the desktop shell. The base build can use session history without them. No additional map library, proprietary asset, background polling service or network access. The dedicated SQL history is capped at 256 entries and a 1 MiB database. One application batch at a time leaves the GUI thread. The optional map trail reads at most 2,000 indexed rows per refresh. Input has one motion coalescer. Supporting pages unload on departure. Setup uses its existing retention rule.

Results are a local regression screen. The two trials per configuration cannot establish equivalence or worst-case behavior. The timing benchmark omits device discovery and the full settings controller. Host monitoring and settings behavior are covered in separate integration tests. Physical input, cameras, accelerated rendering, ARM64, Windows, thermal behavior, real removable storage and hosted CI were not tested here. The [previously observed long recording publication delay](../m11-linux/README.md#sustained-operation-and-publication) remains unresolved. Do not extrapolate the short captures to long recordings.
