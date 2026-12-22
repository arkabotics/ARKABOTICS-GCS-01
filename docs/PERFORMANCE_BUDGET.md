# Live video and recording performance budget

**M16 instrumentation.** P10 is unchanged. The probe and ShellBench expose monotonic milliseconds. startMs measures attempt construction to first private admission. maxQueueAgeMs covers arrival through worker dequeue and maxPushMs covers writer submission including demand. drainMs runs from seal of intake through writer EOS and release. sealMs covers file sync and reopen, verifyMs covers index and decoded timeline, publishMs covers rename and durability checks. stopToPublicationMs ends at successful return from publish. stopToTerminalMs includes retirement. Negative values mean unavailable. UI startToActiveMs and stopToLibraryMs retain the original click-to-observer boundaries. See [measurements](MILESTONE_16_VALIDATION_REPORT.md).

**M05 hypotheses, no qualification results.** This extends the [base measurement protocol and P01–P07](../PERFORMANCE_BUDGET.md#gates). Apply the same desktop assumptions, optimized build with symbols, warm-up, monotonic clock, evidence and nearest-rank percentile rules. Qualify each platform, backend and mode separately. Any missing observation leaves that gate unverified.

For ARM64 qualification repeat the matching workloads under the [embedded protocol](../PERFORMANCE_BUDGET.md#embedded-gates). Use E05–E07 for device UI, interaction and startup. Preserve the P08–P12 picture, recording and recovery criteria and verify E08–E11 under the intended display, power, storage and thermal conditions. A lower resource profile does not authorize reduced source quality.

## M11 performance investigation

The [Linux results](../benchmarks/results/m11-linux/README.md) include the short playback and recording matrix, operator actions, a five-minute pattern run and an Engineering comparison. The 120 s recording exceeded P10's 3 s ceiling. The file passed verification and was announced once. Keep the deadline, verification and safe shutdown policy intact. Resolve the delay and repeat the full P10 protocol before claiming qualification. The [reproduction guide](../benchmarks/README.md) distinguishes process timings from physical P03, P08 and P09 evidence.

## Workload definitions

Use rights-cleared, locally paced **test fixtures**. The reference profile is a workload, never a restriction on the external producer's transport. Record generator version, hashes, expected order, color reference, clock mapping, injected faults and random-access positions.

| Run | Procedure |
| --- | --- |
| Live | One silent 1920 × 1080 progressive 30 fps source, 600 s, 18,000 uniquely marked frames with sequence and timing. After separate 60 s warm-up, run five times with View visible throughout. Test supported raw and compressed profiles separately. |
| Capture | Repeat Live with continuous recording. Arm before the measured sequence, start on its first independent frame and stop just after the last. Pre-roll and drain outside the interval. Compare output and frame IDs with a matching preview-only run. |
| Interaction | Repeat both modes with continuous overlay motion, 200 timestamped contacts in 600 s, theme, resizing and 20 View detach/reattach cycles. Collect ≥ 10,000 active UI intervals. Separate hidden periods from visible continuity measurements. Verify recording across the entire sequence. |
| Transitions | 30 independent opens, 50 explicit recording start/stop cycles at varying offsets, 100 close/reopen cycles including armed, active and draining phases. For the proposed encoded fixture use random-access spacing ≤ 1 s. |
| Soak and faults | Eight hours per platform with simultaneous preview and repeated 10-minute recordings. Use a separate disposable volume. Only the test harness may archive and remove verified test outputs between runs to maintain quota. Exercise one fault at a time separately, including full quota, volume removal, 5 s blocked writes, corrupted samples, lost surface and process termination at each publication boundary. |

Example sizing at **8 Mbit/s average** encoded payload uses 600,000,000 bytes (about 572 MiB) per 600 s, or 28.8 GB in eight hours before overhead. This exceeds the proposed 16 GiB quota. Run a separate no-cleanup capacity test to verify a safe stop. Admission uses peak plus burst bounds, never this average. For copies, a single 1080p RGBA frame is about 7.91 MiB and one full copy at 30 fps moves about 237 MiB/s of payload before accounting for reads and writes. These are calculations, not observed bandwidth.

## Media gates

| Gate | Proposed criterion | Method and reason |
| --- | --- | --- |
| P08 · Freshness and continuity | First confirmed picture p95 ≤ 1.5 s from accepted open. In every Live and Capture run, ingress-to-display p95 ≤ 150 ms, p99 ≤ 250 ms, ≤ 90 missing unique frames of 18,000 and no visible gap > 150 ms. | Correlate local ingress and physical presentation by frame ID. Include the first and last markers and report missing IDs separately. Repeated refreshes do not count. The tail limit exposes queued stale imagery. Exclude upstream transport and sensor latency. |
| P09 · Picture fidelity | Correct orientation, pixel aspect, range and visible edges on every profile. Test pattern edge positions within 1 physical pixel of expected fit. On a tagged SDR fixture, absolute channel error ≤ 4 of 255 on all 24 uniform patch centers. Zero obsolete frames after reattach or reset. | Compare output against independently decoded and color-converted references at 1:1 and fitted scales. Sample 5 × 5 center means outside overlays in a calibrated digital capture. Check black/white steps, crop, rotation, chroma and letterboxing. Inspect real-panel glare and overlay contrast separately. |
| P10 · Concurrent recording | Start-to-Active p95 ≤ 1.5 s for the stated fixture, stop-to-verified-publication p95 ≤ 2 s and maximum ≤ 3 s. All 50 healthy cycles produce exactly one playable artifact each. No missing, duplicated or corrupt accepted frames, timing error ≤ one output time-base tick per marker. | Time from accepted commands, including reservation and finalization. Compare decoded IDs and presentation intervals with the admitted sequence including the last frame. Validate container index, independent first frame and EOS, bytes and duration using a separate reader. Repeat P08, P02 and P03 with the recorder active. |
| P11 · Isolation and resource bounds | All [queue limits](MEDIA_INTERFACE_CONTRACT.md#bounded-delivery), [storage limits](RECORDING_ARCHITECTURE.md#storage-admission) and P04 hold. During a 5 s writer stall, preview meets P08, interaction meets P03, and a recording fault becomes visible within 1 s of a limit breach. No silent truncation. | Trace outstanding leases, native queues, reserved write credits, free space, RSS and pool high water. Measure time to fault from the independent injection clock. Stall one consumer at a time and verify the blocked branch cannot consume display credits. Test at the byte limit and one beyond. |
| P12 · Stability and recovery | P07 holds during Soak and Transitions, including healthy close-to-exit ≤ 3 s. No growing resource count after release. For three forced exits at each persistence boundary, zero false saves, overwrites or duplicate IDs. | Observe external heartbeat, handles, live threads, retained allocations and file checks. Compare warmed idle states before and after 100 cycles. Restart twice after each interruption. Verify previous files by hash, integrity-check the catalog and reconcile once per ID. |

A forced termination is a recovery test, never a successful graceful close. An induced unreleased native call must report an overdue owner, block unsafe reuse and fail any applicable shutdown deadline. Never meet a time limit by skipping verification or abandoning output. Include all failures, cancellations, recording starts missed for lack of a keyframe and invalid trials in the report.

## Measurement discipline

- Mark ingress before any application queue. Trace accepted, decode-ready, submitted, actually displayed, recorder-enqueued, written, sealed and published instants. Carry identity through reorder. For external capture synchronize clocks with a visible reference and report uncertainty. With only sink or swap timestamps, report proxy latency and leave P08 open.
- Compare the matched Live and Capture distributions and high-water marks. Log CPU by stage, GPU and decoder memory separately from RSS, memory transfers, storage write latency and rate, dropped diagnostics and temperature. Document unobservable metrics. Select board-specific utilization and power budgets after measuring a named device.
- P02 applies to declared continuous UI motion at 60 Hz. A stationary UI showing 30 fps video is evaluated by P08. P03 covers immediate visual acknowledgment independently of P10 file completion. Require every applicable run to pass. Never average percentiles across runs or conceal a failure behind a fast host.
- Report adapter versions and plugin manifest, decoder, actual render API, synchronization or copy path, volume type, free bytes and sustained throughput. Capture long traces externally and count lost samples. Compare diagnostics enabled and disabled. Reference workloads include no external connection.

## M06 short runs

**Development observations only.** Debian 13 x86-64, GCC 14.2, Release, Qt 6.8.2 offscreen software backend, GStreamer 1.26.2, Efficiency profile, 1280 × 720 window, shared four-core CPU quota. One ten-second run per source. No audio, telemetry, recorder, sanitizer or profiler. Both files use 30 fps FFmpeg testsrc2. Presentation fits the window while retaining the negotiated source dimensions.

```sh
python3 benchmarks/scripts/measure_media.py build/media/bin/gcs_media_probe --seconds 10
```

The script needs Linux, Python 3.11+ and the [fixture tools](MEDIA_FOUNDATION.md#reproduce-the-prototype). It generates files in a temporary directory, reports SHA-256 for each run and deletes the fixtures. Container metadata can vary across generations. CPU is child user plus system time divided by monotonic process wall time, including initialization and cleanup. One core is 100%. The script samples `VmRSS` about every 250 ms after the first second. Each row had 37 readings. A sampled maximum can miss a peak.

| Source | CPU | Median / max RSS MiB | Received / delivered / textures | First sample ms | Largest delivered arrival gap ms |
| --- | --- | --- | --- | --- | --- |
| Live pattern 1280 × 720 | 12.04% | 40.27 / 40.27 | 299 / 299 / 299 | 66.30 | 34.71 |
| VP8/WebM 1280 × 720 | 13.66% | 50.79 / 50.79 | 300 / 300 / 300 | 31.61 | 42.57 |
| H.264/MP4 1920 × 1080 | 22.73% | 85.20 / 85.30 | 300 / 300 / 300 | 51.44 | 39.09 |

No application inbox replacements or overdue cleanup occurred in these three runs. The live window stopped by timer and had no predetermined frame count. The files reached EOS. Sample times start at the session open and end at the appsink callback. Delivery gaps compare arrival times of accepted observations. No timestamp here confirms screen presentation. Upstream drops, copies in Qt and drivers, GPU load, thermal behavior, long-term memory, codec hardware paths and recording cost are unknown. Do not extrapolate to ARM or count these short runs toward P08–P12 or E01–E11.

## M07 concurrent recording

**Short engineering samples only.** Run `python3 benchmarks/scripts/measure_media.py build/media/bin/gcs_media_probe --compare-recording --seconds 10` separately from builds. This uses a Linux x86-64 Release process, Debian 13, Qt 6.8.2, GStreamer 1.26.2, the Efficiency profile, Qt offscreen software renderer, a four-core cgroup quota and a dedicated directory on overlay storage. Processing includes start, the presentation interval, stop and readback to EOS. CPU sums user and system time divided by process wall time, with 100% equal to one logical core. RSS is sampled from `/proc` every 250 ms after the first second. The observed maximum can miss peaks. Input files are locally generated with FFmpeg at 30 fps. Compare each source with itself. Audio is excluded.

### Paired runs on the final build

| Input | Mode | CPU | Median / max RSS MiB | Wall s | Received / delivered / textures | Verified frames |
| --- | --- | --- | --- | --- | --- | --- |
| Pattern 720p | preview | 14.31% | 43.86 / 43.86 | 10.153 | 301 / 299 / 298 | — |
| Pattern 720p | concurrent | 62.62% | 91.30 / 91.30 | 11.041 | 301 / 301 / 297 | 300 |
| VP8 720p | preview | 18.75% | 49.34 / 50.84 | 10.134 | 300 / 300 / 300 | — |
| VP8 720p | concurrent | 63.19% | 89.05 / 94.07 | 10.803 | 300 / 300 / 300 | 299 |
| H.264 1080p | preview | 24.36% | 85.25 / 85.28 | 10.136 | 300 / 300 / 300 | — |
| H.264 1080p | concurrent | 107.42% | 172.75 / 172.90 | 11.500 | 300 / 300 / 300 | 299 |

All three concurrent attempts returned Saved, with one library notification each and no preview inbox replacements. The live baseline replaced two waiting preview images. The live writer added 48.31 percentage points of one core and 47.44 MiB of median RSS. The accepted live interval was 10,000 ms. Both file runs began after frame one. The 1080p recording touched all four raw slots. Four subsequent independent 5 s H.264/1080p runs each received 150 preview samples and verified all 149 accepted frames. The matched ten-second runs and four short repeats give no sustained headroom guarantee.

### Capacity and codec decision

The first 1080p attempt with two VP8 threads ended after three accepted frames while preview delivered 300. A separate 150-frame unpaced decode, convert and encode probe took 3.56 s with two threads and 3.13 s with four. Four threads alone did not resolve overload. The original fixed reservation could reject a frame when native slots were idle. The current budget charges each private BGRx allocation until final release. Four such frames at 1080p use 33,177,600 bytes under the 32 MiB cap. The cap excludes I420 and other codec memory.

With that accounting, three of four intermediate 5 s 1080p runs reached the raw limit at encoder `cpu-used=6`. One input delivery gap exceeded 220 ms. In an unpaced GStreamer comparison on the same 150-frame testsrc2 clip, four threads and a 10 Mbit/s target, `cpu-used` settings 6, 10 and 12 took 3.29, 3.23 and 2.90 s respectively. FFmpeg SSIM against the decoded input across all planes was 0.973225, 0.973257 and 0.973210. These single observations support trying 12 on wide inputs. They say little about detail retention on camera imagery. The explicit transcode profile fixes this choice at open. It never adapts quality to queue pressure.

### Interpreting the counters

An application view can skip a superseded image. Qt can also coalesce texture updates. Neither count measures physical scanout. Capture starts after preview reaches Running and the writer is armed. Recorded frame counts are compared with the accepted timeline, excluding any earlier frames. After stopping, validation decodes the whole clip, so process wall time includes that cost. A saved result requires clean EOS, checked readback, safe publication and the expected library event in the harness. An overload invalidates the attempt even if an earlier prefix decodes.

P08–P12 and E08–E11 remain open. Require sustained target recordings, paired frame identifiers, verified color and latency, touch timings, 50 clean starts, storage pressure on a physical volume, crash recovery, thermal data and actual graphics counters before product sign-off. A desktop success cannot establish 1080p30 reliability on this host or on ARM.

## M08 Live View

**Observed on one desktop run.** Debian 13 x86-64, GCC 14.2, Release, Qt 6.8.2 offscreen software rendering, GStreamer 1.26.2. A 1280 × 720 logical window showed a paced local 720p30 test pattern. The [native UI test](../tests/multimedia/LiveUiTest.cpp) turned the grid on and off with synthesized mouse clicks, first in preview and then while writing VP8/WebM to temporary local storage. Animation was off and the test used Balanced. No compiler or second suite ran in parallel.

| Mode | Clicks | Click to next Qt swap p95 | Maximum | Source deliveries during sample |
| --- | --- | --- | --- | --- |
| Preview | 20 | 7.789 ms | 8.557 ms | 52 in 1.724 s |
| Preview and recording | 20 | 7.528 ms | 8.320 ms | 51 in 1.716 s |

During a separate full-suite run the same 20-click test measured p95 of 8.056 ms for preview and 10.443 ms during capture. At 150% scaling the values were 38.153 ms and 12.170 ms respectively. The largest scaled sample reached 86.794 ms. Investigate variability on target hardware before setting a frame or response guarantee.

Use `ctest --test-dir build/media -V -R '^media[.]live_ui$'`. For each click, arm a `frameSwapped` observer, start a monotonic clock, locate and click the control, check its state changed and wait for the next observed swap. Pause 80 ms before the next iteration. Read sample 19 in ascending order for nearest-rank p95. The 500 ms test guard detects stalled event handling. It is separate from the interaction budget. Counts refer to the session delivery counter. The footer shows negotiated format.

The timing includes event dispatch and may include a swap already scheduled for video. It cannot establish visible pixel change, physical touch latency or sustained throughput. The small difference between modes does not establish a speed advantage. Recheck P08–P12 and the [embedded gates](../PERFORMANCE_BUDGET.md#embedded-gates) with marked moving footage, hardware input, real presentation feedback and long thermal runs. The review screenshots used a separate, temporary 12-second H.264 file made from the existing still illustration. No camera or hardware codec was verified.

## M09 media library

The Debian 13 x86-64 Release build used GCC 14.2, Qt 6.8.2 with the QSQLITE driver and GStreamer 1.26.2. Run `ctest --test-dir build/media -V -R '^media[.]library$'` to measure a fresh temporary catalog. The timer starts after fixture generation. It includes opening the database, indexing 10,000 WebM names and loading the first six rows. One file contains seven invalid bytes and the rest are empty. The first isolated run took **300 ms**, an earlier release suite measured **352 ms** and the final suite measured **324 ms** after the full-index replacement fix. This exercises filesystem and index costs. It does not estimate the time to decode 10,000 videos.

| Resource | Bound or observation |
| --- | --- |
| GUI metadata | Six rows per page, one replaceable pending query. Additional selection tokens identify immutable revisions. |
| Thumbnail work | One worker. Up to six visible-page preroll requests, one at a time. 12 cached posters × 384 × 216 × 4 bytes is at most 3,981,312 bytes of pixel data before textures and decoder allocations. |
| Disk work | One connection per job, 10,000 rows, 30 MiB database page cap. The scan temporarily holds up to 10,000 names and revisions. One export uses a 256 KiB copy buffer and checks a 64 MiB free-space margin. |
| Preview interaction | In an isolated window run the M08 grid check observed p95 of 8.895 ms in preview and 7.667 ms while recording. The full release suite saw 38.239 and 13.436 ms. At 150% scaling it saw 42.789 and 8.558 ms. The final repeat at 100% saw 43.861 and 7.009 ms, with one preview sample reaching 121.887 ms. The 150% repeat saw 11.652 and 12.145 ms. These 20-click samples show variance and cannot establish a performance advantage. |

The integrated tests exercise loaded pages and real thumbnails separately. The UI timing samples use the same 720p30 pattern and click-to-swap path as M08 while the library is closed. They do not measure physical touch, scan latency on removable media, concurrent library interaction or process memory. Measure sustained playback, cold seeking, peak resident memory and storage fault recovery on a physical target before qualification.

## M10 engineering

Short observations on Debian 13 x86-64, four CPU equivalents in the cloud cgroup, GCC 14.2, Release, Qt 6.8.2 offscreen software scene graph, GStreamer 1.26.2, 1280 × 720 window. The [workspace](DIAGNOSTICS.md) and the tests use actual application callbacks. Test inputs are artificial. These runs exercise neither a physical camera nor display. The Qt Test event pump, software renderer, shared-host load and screenshots can affect timing.

Run the following separately from builds and other traces after warming the registry. The extended window test holds the full-size test pattern constant, including the same 30 fps format and window. It opens no graph page. Only observer collection at 1 s cadence and its status label change. Process CPU time is measured across all threads with `std::clock` on Linux and divided by actual elapsed monotonic time. Delivery counts refer to GUI lifecycle acceptance.

```sh
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software GCS_DIAGNOSTIC_BENCH=1 \
  build/media/tests/multimedia/live_ui_test diagnosticCost
```

| Collection | Seconds | CPU % of one core | Delivered frames | Delivered fps |
| --- | --- | --- | --- | --- |
| Off | 6.060 | 28.67 | 172 | 28.38 |
| On | 6.001 | 23.29 | 172 | 28.66 |
| On | 6.000 | 35.58 | 169 | 28.17 |
| Off | 6.001 | 19.80 | 179 | 29.83 |

Simple means of the two intervals per state were 24.24% off and 29.44% on, a difference of +5.20 percentage points of one core. Mean delivered rate changed from 29.11 to 28.42 fps. The variation within a state exceeds the difference between means. Isolating the cost of observation requires more repetitions on a quiet target, including a separate comparison with the graphs visible. Treat these as samples only.

A separate **27.0 s** Engineering run played a local 720p30 baseline H.264 fixture generated from project art. It used `openh264dec` and recorded VP8/WebM for part of the run. There were 28 sample points, seven lifecycle observations, 19 inbox replacements across 811 receives since source open, and no missed render hooks. The last sample reported 779 swaps with a fresh texture since observation started and 805 total swaps. The writer published 8,452,221 bytes after verifying 576 accepted frames spanning 19.2 s. Private raw slots peaked at 18,432,000 bytes. Highest sampled process RSS was 146,116 KiB. GPU busy, physical display and decoder loss counters were unavailable.

| Final rolling window | n | p50 ms | p95 ms | p99 ms |
| --- | --- | --- | --- | --- |
| Window swap interval | 804 | 31.33 | 45.96 | 85.56 |
| Appsink reader to GUI submit | 791 | 5.95 | 12.76 | 49.23 |
| Press to subsequent synchronized swap | 4 | 8.16 | 17.32 | 17.32 |

One additional press was coalesced. Four responses are insufficient for a tail-latency conclusion. Compare [timing definitions](DIAGNOSTICS.md#measurement-boundaries) before using the data. None of these intervals qualifies capture-to-display latency or continuous 60 Hz motion.

**Recording stress observation.** One extra Release suite run with UI screenshot output enabled, overlapping part of the sanitizer and analysis work, failed two existing recording assertions. The scaled library workflow did not reach its expected timer reading and a repeated capture ended Incomplete. The recorder test does not use the workspace. The original run did not retain a specific capture error. A subsequent isolated run passed all 27 tests. The timing and resource cause remains unconfirmed. Record the attempt error and raw-slot peak on a recurrence. Preserve the recorder's integrity checks and repeat under controlled CPU and storage pressure before qualification.

## M17 RTSP receiver

[Measured controls](M17_VERIFICATION.md) cover synthetic loopback only. Keep P08–P12 and the embedded limits unchanged. The 500 ms receiver freshness threshold is a stale-image safety rule. The configured jitter window, local arrival age, decoder time, reconnect delay and physical capture-to-display latency have different boundaries. Account for the extra compressed queue, native tasks and decoder memory. Exclude failed recordings from healthy throughput estimates and retain them in the acceptance decision. The 1080p30 concurrent control exhausted the recorder cap. Never raise the cap or silently lower quality to mark the workload supported.
