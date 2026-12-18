# M11 · Multimedia performance on the Linux cloud host

**Decision.** Keep the Engineering table change. The same rows now refresh in place. Steady-state creation events disappeared and bindings fell about 44% in sample-matched traces. The uninstrumented CPU measurements overlap. **Recording publication misses its deadline on a two-minute clip.** Keep verification intact. Investigate that path before accepting longer capture as qualified.

## Scope and repeatability

- The baseline used `6969ba9f5c27224b8e04dc7b024597cc1794617d` with measurement tools added outside the product. The only production change is [DiagnosticTable.qml](../../../src/shell/DiagnosticTable.qml). No recorder, codec, pixel layout, validation, session, library or quality setting changed. The benchmark-only timeout was later extended to observe the longer UI recording.
- [Reproduction commands and metric boundaries](../../README.md), [workload plan](../../workloads/linux.json) and [machine, kit, build and fixture hashes](matrix/environment.json). Debian 13, Linux 6.18.64, x86-64 VM, AMD EPYC 9V74, five allowed logical CPUs with a four-core quota, 32 GiB cgroup limit and local overlayfs. GCC 14.2, CMake 3.31.6, Ninja 1.12.1, Release `-O3 -DNDEBUG`, Qt 6.8.2, GStreamer 1.26.2 and FFmpeg 7.1.5. The Linux media build had QML profiling off. Only the dedicated trace binary enabled it.
- Qt reported **Software** under offscreen QPA. Runtime source formats identify `vp8dec`, `openh264dec` or raw pixels. Recording uses `vp8enc`. No hardware decoder factories or accessible render nodes were found. GPU utilization, physical display timing and hardware acceleration on a target board remain unmeasured. The [camera request](camera.json) failed admission with `source-unavailable` and zero frames. No video devices were exposed. Retest with a raw V4L2 camera. The locally paced live pattern is a separate workload.
- Use 100% for one logical core. Process CPU covers startup through teardown including verification inside the app. External FFprobe checks are separate. The UI tables use the active action interval. RSS is sampled, not an allocation high-water mark. The host is shared and scheduling is uncontrolled. Apply nearest rank separately to each timing series. Small samples make tails noisy. No confidence intervals, physical touch, scanout, camera-to-screen, upstream transport, full-system latency, thermal, energy or device qualification claims.

## Recorded file baseline

[All 18 trials](matrix/media.jsonl) passed the short functional checks. Each cell compares three 10 s preview runs with three concurrent VP8/WebM recordings of the same file. CPU is the median by mode, RSS the largest sampled value, gap the worst interval between application deliveries. The [preflight](initial.jsonl) also exercised the paced pattern at 720p30, using 8.94% preview and 70.21% concurrent process CPU in one pass.

| Input | CPU % preview / concurrent | Peak RSS MiB | Worst gap ms | Textures per run | Largest private queue MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| VP8 720p30 | 15.805 / 66.583 | 50.95 / 90.69 | 55.07 / 37.78 | 300 / 299–300 | 3.52 |
| H.264 1080p30 | 28.89 / 117.19 | 85.36 / 188.67 | 125.74 / 86.37 | 299–300 / 299–300 | 31.64 |
| H.264 720p60 | 24.81 / 109.90 | 57.99 / 101.67 | 93.82 / 105.41 | 585–598 / 593–598 | 17.58 |

Each input delivered 300 or 600 samples to the inbox. One 60 Hz preview sample was replaced. A smaller texture count can also mean render coalescing or EOS before the final update. These counts cannot identify physical drops. Capture began after first delivery. All nine recordings had one publication, zero partial files and matching independent codec, size, geometry and decoded counts of 299 or 599 accepted frames. The 1080p case reached all four private frame slots (33,177,600 bytes within 32 MiB). This leaves little burst headroom. Container and count checks alone cannot demonstrate pixel fidelity.

## Interactive baseline

[All 12 shell trials](matrix/shell.jsonl) passed their functional checks. The real 1280 × 720 window shows a paced 720p30 pattern. Each action run lasted 8 s following warm-up. Each pair of values is in trial order. Injection to the next observed Qt swap includes harness dispatch and checks the commanded state. It cannot establish the first changed pixel on a panel.

| Workload | Active CPU % | Click to swap p50 ms | p95 ms | p99 ms |
| --- | ---: | ---: | ---: | ---: |
| Live View, diagnostics off | 12.27 / 9.34 | 6.33 / 7.18 | 13.10 / 8.97 | 30.75 / 16.39 |
| Live View, 1 s collection | 10.53 / 9.97 | 4.45 / 6.30 | 7.49 / 9.01 | 8.07 / 9.12 |
| Recording, grid taps | 61.99 / 62.20 | 6.97 / 6.18 | 8.73 / 9.57 | 9.09 / 52.83 |
| Recording, Setup ↔ Live View | 65.83 / 67.00 | 11.77 / 10.29 | 40.52 / 33.38 | 40.52 / 33.38 |

- Collection off/on/on/off produced 240 textures each. The CPU range is too wide to resolve collection cost. The Engineering page used 6.88% and 6.86% with a smaller preview and no taps. That is a different workload. See also the [original UI smoke test](initial-ui.txt).
- Each grid trial contains 32 actions and each navigation trial 16. Active recording remained reachable with the same source. Navigation delivered 241 and 240 frames with 114 and 118 textures as preview was hidden on alternate pages. The four captures each produced one playable clip with 243–244 decoded frames. Record request to Active took 97–121 ms and Stop to observed library notification 688–971 ms.
- The two library trials traversed ten pages of six thumbnails each. The first two page loads per trial took 147–217 ms to model readiness and 150–222 ms through the following swap. The eight revisits per trial had swap p50 of 12.77 and 9.41 ms, p95 of 47.19 and 23.50 ms. Peak process RSS reached 98.27 MiB. This measures empty versus populated application caches on twelve local files. The OS file cache was uncontrolled and the screen can acknowledge a click before thumbnails arrive.

## Approved change and matched results

The previous repeaters bound their models to new lists on every reading. They now repeat integer counts and index the latest snapshot, with empty fallbacks during reset. The [window test](../../../tests/multimedia/LiveUiTest.cpp) checks object identity, data refresh, tab changes and clearing rates on a fresh run. No extra data cache or polling was added.

The [initial trace](profiles.json) had 992 creation events and 4,781 bindings over 7.47 s in Engineering. The [first repeat](profiles-after.json) had zero and 2,356 over 7.29 s with one fewer reading. We repeated in alternating order with both saved binaries. QML Profiler omitted the first two seconds. The following [matched pairs](table-traces.jsonl) use full-run sample counts. Event counts cover the retained portion only. They are QML ranges, not heap allocation counts. Inclusive times can overlap.

| Samples | Observed seconds before / after | Creation events | Binding evaluations | Inclusive binding ms |
| ---: | ---: | ---: | ---: | ---: |
| 8 | 7.27 / 7.17 | 868 / 0 | 4,185 / 2,358 | 70.44 / 21.83 |
| 9 | 7.20 / 7.17 | 992 / 0 | 4,781 / 2,693 | 80.56 / 31.74 |

All four [unprofiled comparisons](table.jsonl) produced 240 textures with zero inbox replacements. Active CPU was 6.45% and 6.68% before, 6.15% and 7.03% after. Sampled peak RSS was 67.13–67.18 MiB before and 66.63–66.65 after. No reliable process CPU improvement follows from this pair of runs. Live View had zero steady creation events with or without diagnostics. Navigation still triggered 3,150 events in both traces.

## Sustained operation and publication

The [five-minute probe](extended.json) ran for 300.17 s. It received 9,001 samples, delivered 8,998, replaced three and created 8,996 textures. The longest delivery gap was 99.99 ms. Process CPU averaged 31.26% across recording and preview. Sampled RSS peaked at 87.95 MiB and settled at 65,608 KiB with eight descriptors and four threads in the last 40 s. This short plateau does not rule out a leak.

The recorder accepted 3,602 frames in 120.066 s. The 90,915,373-byte file averaged 0.76 MB/s of output. FFprobe matched the frames, size and 720p resolution. There was one notification and no partial file. **The probe exited 1.** A sealed recording exceeded the 3 s deadline in [Attempt](../../../src/services/multimedia/recording/Attempt.cpp). The final state was saved with the overdue flag. Do not infer exact publication time from sampled file descriptors.

[Thirty-second follow-up](finalization.json) on the full window recorded 903 frames and a 22,609,795-byte file. Stop to observed library notification took 2.338 s. During recording 120 grid actions reached the next swap in 6.33 / 8.64 / 9.98 ms at p50 / p95 / p99. Median wall time for three independent unpaced reads of this warm file was 0.032 s with demux alone and 2.377 s including VP8 decode. These are separate processes with different sinks. Their times should not be subtracted from the UI interval.

[Two-minute UI follow-up](finalization-120.json) reproduced the delay. **Stop to observed library notification took 9.441 s.** The file contained 3,603 decoded frames and 90,182,410 bytes. There was one publication. The timing check exited 1. The independent reader took a median 0.064 s to demux and 9.044 s with VP8 decode. The application reader task used an estimated 9.21 CPU seconds. These measurements are consistent with sequential decode dominating the deadline miss. Only instrumenting the individual publication stages can establish the exact split.

The 480 grid actions reached a swap in 6.29 / 9.40 / 56.28 ms at p50 / p95 / p99, with a 117.62 ms maximum. The window received 3,581 deliveries with 19 inbox replacements and created 3,571 textures. A static-analysis process overlapped the opening seconds of this follow-up. Treat these tails as diagnostic observations. The analysis had finished long before Stop. The saved UI results distinguish `capturePassed` from `stopWithin3s`, derived from the original success flag and recorded interval. The same distinction applies to the earlier 30 s file.

## Ranked findings and follow-up

1. **Publication delay is the observed deadline failure.** [Validation](../../../src/services/multimedia/backends/gstreamer/ValidateWebm.cpp) reopens the sealed file and decodes the entire accepted timeline. The five-minute probe attributed about 10.94 CPU seconds to the reader task. GStreamer stats and rusage in the two short traces each show 75 VP8 encoder outputs and 75 decoded validation frames. Instrument drain, EOS, sync, decode, index checks, rename and notification separately. Evaluate bounded concurrent verification or faster verified decode under review. Retain staged-file checks, full timeline coverage, independent replay and no false publication. Require the [P10 protocol](../../../docs/PERFORMANCE_BUDGET.md) before accepting any change.
2. **Transcoding dominates incremental CPU.** Recording added about 51–88 percentage points of one core in the file comparison. The 1080p recording task named frames:src accounted for approximately 8.37–9.27 CPU seconds per clip. [Unpaced graphs](stages.json) estimate 15.08 ms/frame at 720p and 23.17 at 1080p for adding VP8 encoding, versus 2.10 and 5.67 for adding BGRx → I420 conversion. The 1080p H.264 conversion to BGRx added about 0.97 ms/frame. These differences of whole-graph CPU medians cannot be read as per-frame wall latency. Evaluate an encoded passthrough branch only for compatible sources with proven timestamps, indexability and independent playback. For raw sources compare a supported accelerated path on real hardware. Preserve source quality and explicit format consent.
3. **Queue headroom and delivery tails deserve device testing.** The private recording copy protects the decoder pool. The mapped preview wraps contiguous BGRx pixels with a lifetime lease. The surface still creates textures. Each 720p or 1080p copy carries 3.52 or 7.91 MiB, about 105 or 237 MiB/s at 30 fps before read/write amplification. The [300-copy test](copies.json) found p50 / p95 of 0.085 / 0.273 ms and 0.304 / 1.088 ms respectively. This repeated-buffer cost is smaller than conversion or encoding. Keep the isolation. Measure actual allocations, pool lifetimes, fence waits and pressure on the board before considering reuse. Do not sum GStreamer pad traffic as copies.
4. **UI cost is concentrated in navigation and first page loads.** The Settings loader currently releases inactive contents. Compare bounded retention against teardown cost under the selected profile before changing it. Trace poster generation and decode separately from model delivery. For Engineering, the two trend bindings still accounted for 1,680 events in the eight-sample repeat. Any further optimization needs its own evidence and approval.
5. **Blocking and contention remain incompletely attributed.** Recording copies occur outside the queue lock. The bounded writer demand wait and storage work are off the GUI thread. The capture runs saw 1,882 and 3,155 cumulative main-thread involuntary context switches at the last sample. These include scheduling noise and test activity. Neither these counters nor a next-swap outlier prove lock contention. Profile scheduler waits and mutex hold time on a controlled host. Physical storage throughput, flush latency and stall recovery on removable media remain open.

No change was made to validation, encoding, resource limits, diagnostic cadence or the hidden-view policy. Repeat with representative real scenes, a local camera, the production renderer, target storage and sustained thermal load. The eight-hour soak and physical quality checks are outstanding.

## Verification and handoff

The [benchmark guide](../../README.md) lists the workload commands. These local checks ran after the table change.

```sh
cmake --preset media -DGCS_QML_PROFILING=OFF
cmake --build --preset media --parallel 4
cmake --build build/media --parallel 3 --target gcs_bench_ui gcs_bench_profile gcs_bench_copy check-qml
build/media/tests/multimedia/live_ui_test engineeringWorkspace
ctest --preset media --output-on-failure
cmake --preset debug
cmake --build --preset debug --parallel 3
cmake --build --preset debug --target check-qml
ctest --preset debug --output-on-failure
python3 -B benchmarks/scripts/test_benchmarks.py
find src tests benchmarks -type f \( -name '*.h' -o -name '*.cpp' \) -print0 | xargs -0 clang-format-19 --dry-run --Werror
clang-tidy-19 -p build/media benchmarks/ShellBench.cpp benchmarks/CopyBench.cpp tests/multimedia/LiveUiTest.cpp
git diff --check
```

Both builds and QML checks passed. CTest reported 27/27 in the media build and 16/16 in the base build with zero skipped. The five Python checks, formatting, static analysis and diff checks passed. The extended harness was rebuilt and its static analysis repeated after increasing the maximum capture duration. The [workflow](../../../.github/workflows/build.yml) now compiles benchmark targets and checks the scripts on Linux. Hosted CI was not run here. The camera admission failure and the two overdue timing results remain separate from regression test status.

The next proposed work is a recording finalization investigation with stage timings, a review of candidate validation strategies, and replay and corruption regressions on every candidate. Seek approval before changing the recording design.
