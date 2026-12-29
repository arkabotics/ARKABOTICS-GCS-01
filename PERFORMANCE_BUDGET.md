# Performance budget and measurement protocol

**M16 measurement note.** Retain the [media gates](docs/PERFORMANCE_BUDGET.md) and all embedded limits. [Measured desktop results](docs/MILESTONE_16_VALIDATION_REPORT.md) cover a software renderer. Account separately for the recorder’s 32 MiB raw cap, readback queues, native codec pools, verification CPU and SQLite inventory. A faster Stop with a higher memory peak requires target review. No profile changes a deadline or relaxes validation.

[Desktop 0.15.1 resource observations](benchmarks/results/m151-linux/README.md) are single-run software-rendered probe samples. Retain the existing controller gates until physical qualification.

The [M14 deployment procedure](docs/EMBEDDED_LINUX.md) separates the offscreen control from the physical display run. Keep [host measurements](benchmarks/results/m14-linux/README.md) out of E01–E11. The current 18,000-frame recording ceiling blocks a continuous 60-minute capture at 30 fps. Repeated shorter files can expose thermal issues but cannot pass that gate.

See the [M12 workspace costs](benchmarks/results/m12-linux/README.md), [M11 benchmark results](benchmarks/results/m11-linux/README.md), [M10 observation comparison](docs/PERFORMANCE_BUDGET.md#m10-engineering), [M09 library workload](docs/PERFORMANCE_BUDGET.md#m09-media-library), [M08 Live View response measurements](docs/PERFORMANCE_BUDGET.md#m08-live-view) and [M07 matched preview and recording runs](docs/PERFORMANCE_BUDGET.md#m07-concurrent-recording) for short desktop observations. [Short M06 samples](docs/PERFORMANCE_BUDGET.md#m06-short-runs) cover the optional software rendering harness. Keep these observations separate from the embedded and sustained qualification gates.

**Milestone 06 · Proposed embedded and desktop targets, pending qualification.** These values are starting hypotheses for the [product requirements](PRODUCT_REQUIREMENTS.md). They are neither contractual guarantees nor results. Review after the first instrumented build and again after integrating video. Never relax a threshold to turn an unexplained regression into a pass.

## Coverage

P01–P07 below retain the startup, interaction, memory, local replay and stability baseline. [Media gates P08–P12](docs/PERFORMANCE_BUDGET.md) add paced live input, visual quality, concurrent recording, capacity faults and restart. Apply P02–P04 during both live viewing and recording. The 3 s shutdown target includes an active recording on a healthy volume. A blocked owner must remain visible and safe even when a deadline fails. P05–P06 concern prerecorded playback, independent of live latency.

M02–M04 observations below are historical software-rendered smoke measurements. The [M05 probes](docs/MEDIA_COMPATIBILITY.md) establish API presence only. No live, recording, hardware or release gate has been demonstrated.

## Embedded gates

**Proposed, unverified.** Start with the [UNO Q 4 GB reference](EMBEDDED_OPTIMIZATION_GUIDE.md#reference-and-evidence) in its intended enclosure. The figures reserve capacity for Linux, Qt, driver buffers, storage and sustained operation. They are hypotheses to test against actual panel, SoC and battery data. The [desktop gates](#gates) remain separate. On the handheld use E03, E05, E06 and E07 for memory, interaction and startup. Preserve P05–P12 media, shutdown and recovery semantics with these device-specific UI thresholds.

### Device protocol

- Use a named ARM64 image, Release with symbols archived separately, matching plugins, fixed panel brightness and refresh, fixed ambient conditions and documented power source. Initial display assumption is landscape 1280 × 720 at 60 Hz with a 1920 × 1080 30 fps marked input. Test a physical 1080p display separately if offered. An unsupported combination is an open decision, never a reason to change the fixture silently.
- Per profile collect three 10-minute Idle runs after 60 s stabilization with no input, plus the [Live, Capture, Interaction, Transitions and Soak workloads](docs/PERFORMANCE_BUDGET.md#workload-definitions). Use the same warm-up and replicate counts. Add a 60-minute continuous recording for the thermal trial with sufficient reserved space. Repeat with diagnostics open. Keep profiler overhead out of acceptance runs.
- Sample process and device counters externally once per second. Report per-run maxima, median and nearest-rank percentiles. Do not pool modes, platforms or sampling windows. Keep frame-level timestamps for event and display gates. Unavailable counters, unsupported interop and missing power instrumentation are **unverified**. Document clock resolution, sensor type and scope.
- For a foundation-only comparison, substitute the deterministic 20 Hz normal scenario and idle shell for unavailable media, label the result exploratory and leave device and media gates open. Evaluate every changed resource in each milestone. Retest the full matrix on a board before claiming support.

| Gate | Provisional acceptance target | How to verify |
| --- | --- | --- |
| E01 · CPU | Idle mean ≤ 2% of one core. Live mean ≤ 120%, Capture mean ≤ 180%, Capture p95 ≤ 240%. | CPU % = 100 × delta process user plus system CPU seconds divided by elapsed seconds. Four usable cores give 400%. Include all threads. Report host load, throttling and wakeups separately. Investigate periodic idle work. |
| E02 · GPU | Idle mean busy ≤ 5%. In Live and Capture mean ≤ 65% and p95 ≤ 85%. | Use documented driver busy and total time over each interval or a calibrated GPU profiler. Record device-wide scope and compositor baseline. Missing hardware counters cannot be replaced with FPS or a renderer label. |
| E03 · Memory | Idle RSS ≤ 150 MiB. Peak RSS ≤ 384 MiB under combined load. Comparable median growth ≤ 16 MiB over 8 h. Zero OOM kills and no persistent growth in outstanding leases. | Track process RSS, high-water mark and proportional size, system available memory, swap and measured shared GPU and codec allocations. Compare first and last steady 10-minute windows after warm-up. Account for shared pages once. |
| E04 · Footprint | Application-specific installed files ≤ 64 MiB. Incremental runtime including required dependencies ≤ 256 MiB on a declared clean image. Settings, events and logs ≤ 80 MiB including temporaries. Catalog ≤ 64 MiB separately. | Compare allocated bytes before and after deployment, count shared files once and include required plugins, fonts and libraries added to that image. List base dependencies separately. Verify log rotation, cleanup and package manifest. Exclude user recordings from install size. |
| E05 · UI frames | During continuous UI motion at 60 Hz p95 ≤ 34 ms, p99 ≤ 50 ms, maximum ≤ 100 ms. | At least 10,000 visible intervals per run. Use compositor or optical capture. Check dropped refreshes separately. Exclude only declared stationary windows. This permits up to two refresh intervals at p95 under simultaneous load. |
| E06 · Response | Event receipt to first visible feedback p95 ≤ 100 ms, maximum ≤ 200 ms. Physical contact to feedback p95 ≤ 150 ms, maximum ≤ 250 ms. | Match 200 identified actions per run to presentation evidence. Include touch controller delay in the physical measure. Separate acknowledgment from asynchronous completion. |
| E07 · Startup | Warm p95 ≤ 3 s over 30 launches, cold p95 ≤ 6 s over 10 first launches after reboot. No failed launches. | Measure process start through first presented shell with an acknowledged tap as in P01. Record time to first media separately. No optional media scan on the launch path. |
| E08 · Media resources | One active preview decode, zero encodes on compatible remux. ≤ 128 MiB of attributable simultaneous media buffers including import, decoder, display and writer. P08–P09 still hold. | Inventory unique outstanding allocations and high-water marks, copies and bytes per frame. Include opaque pools or mark the result unverified. The 128 MiB envelope overlaps RSS where resident. Verify queue ceilings, format and unchanged frame IDs under pressure. |
| E09 · Recording | P10–P12 with zero corrupt, missing or duplicate accepted units on healthy storage. Sustained approved storage write rate ≥ 2× the profile's declared peak one-second output rate over a 10-minute test. | Independently read and decode files. Measure synchronized write throughput and worst stall on a disposable same-type volume. Test quota boundaries, device removal, replacement and restart. Include finalization time and closing reserve. |
| E10 · Thermal | During a 60-minute Capture and the 8 h soak, zero critical alarms, zero documented thermal-throttle events and no temperature above the vendor's sustained operating limit. Final 10-minute p95 visible latency ≤ 110% of the first steady 10 minutes and still within E05, E06 and P08. | Log timestamped zone readings, ambient, frequencies, throttle indicators and media deadlines. Compare like workloads excluding warm-up. Clock changes alone do not establish thermal throttling. Missing limits or events leave the gate open. |
| E11 · Energy | Candidate incremental whole-device mean above a matched display-on OS baseline ≤ 0.5 W Idle, ≤ 3 W Live and ≤ 4 W Capture. | Measure at the same supply boundary, brightness, radio state and battery condition. Integrate watts over elapsed time for Wh and divide by hours. Repeat baseline before and after. Report whole-device and incremental values and meter uncertainty. No runtime estimate without usable battery capacity and conversion losses. |

The memory and CPU targets leave headroom for other work on a shared four-core, 4 GB system. Storage, power and thermal assumptions require early board and enclosure measurements. Compare software and accelerated paths explicitly. If a limit is missed, isolate the stage, measure alternatives and record the trade-off before revising a target.

## Qualification conditions

- **Reference desktop assumption for P01–P07.** Qualify Windows and Linux separately, initially on a four-core x86-64 system with 8 GiB RAM, SSD, integrated GPU and a fixed 60 Hz 1920 × 1080 display at 100% scaling. Use AC power, normal power profile, compositor enabled and a stable thermal state. Select specific CPU, GPU, drivers, Qt minor, OS builds and media backend before judging a release. Repeat usability checks at the other size and scale profiles.
- **Build.** Release optimization with symbols, no debugger, sanitizers or profiler attached for gating runs. Keep standard counters on. Profile separately to diagnose failures. Record whether decode is hardware or software, the render API, refresh rate, power state and display scaling. Never pool results across backends or host types.
- **Clock.** Use a monotonic high-resolution source and a common origin for each trace. Record event boundaries and resolution. Treat UTC as context only. Cross-process startup and OS presentation tools require timestamp correlation with documented uncertainty.
- **Evidence.** Archive revision, toolchain, fixture hashes, machine ID and specs, command or scenario script, raw measurements, invalid runs with reasons, exclusions, maxima, percentiles, sample counts and a pass/fail/unmeasured outcome per gate. Compute nearest-rank p95 and p99 by sorting n samples and selecting rank ceil(p × n). Do not average percentiles. A missed observation or an unsupported counter is a measurement gap.

### Workloads

| Name | Reproducible run |
| --- | --- |
| Start | Launch into an empty usable shell with saved valid defaults, no media and no recording. Repeat with a missing settings file as a separate condition. |
| Mixed | Use a 10-minute, 20 Hz telemetry fixture with known gaps, a 4096 × 4096 map, retained event history and a 1080p30 clip. Exercise Overview with video, Map pan and zoom, History paging, Health, Inputs, Settings and diagnostics on a fixed schedule. Include 200 timestamped touch actions per run. |
| Video | Play a silent, locally stored, constant 30 fps 1920 × 1080 MP4 for 600 s at 1× with visible frame indices and a known telemetry marker every second. Proposed H.264 fixture, subject to licensing and backend approval. No looping or intentional seeks in the continuity interval. |
| Stress | Use a maximum-size valid telemetry dataset, full history and the largest map. Cycle load, play, pause, seek, view change and stop. Inject invalid files, a slow consumer and storage faults in separate controlled segments. |

For Mixed use 60 s of warm-up on a separate session before each of five independent 10-minute runs per platform. Start the measured session at zero. For each measured minute spend 30 s in Overview, 15 s panning Map, 5 s continuously scrolling and paging History and 10 s rotating through the other views. Split actions evenly across minutes. Keep motion active in the rendering samples. For Video run three full clips from the beginning after a separate backend warm-up. Require every applicable run to meet its threshold. Log the scenario schedule and seed.

## Gates

| Gate | Proposed pass criterion | Why this target | Measurement |
| --- | --- | --- | --- |
| P01 · Startup | Warm p95 ≤ 2.0 s over 30 launches. Cold p95 ≤ 4.0 s over 10 independent first launches after reboot. No failed starts. | Keep the first interaction independent of file parsing or media discovery. | Time from external process launch to the first presented shell with navigation enabled and an acknowledged scripted tap. Reuse caches for warm runs. Report first-window and tap markers separately. A restart alone is not cold. |
| P02 · UI frames | During continuous motion at 60 Hz, p95 interval ≤ 18 ms, p99 ≤ 34 ms, ≤ 1% over 25 ms and no interval > 100 ms. | One refresh is 16.67 ms. Tail limits expose stalls hidden by average FPS. | Capture successive presentation times during active animation, scrolling or pan in Mixed. Keep transition stalls. Exclude only predeclared stationary windows. Collect ≥ 10,000 intervals per run. |
| P03 · Interaction | Touch-to-visible-response p95 ≤ 100 ms, maximum ≤ 200 ms. | Each input needs prompt visible feedback even if loading continues. | Pair each scripted contact with the first presented changed state using an action ID. Confirm physical touch latency using external capture on a real panel. Report event-receipt latency separately. |
| P04 · Memory | Idle ≤ 200 MiB after 60 s. Peak ≤ 512 MiB in Mixed, Video, Stress and the live and recording workloads. After warm-up, final steady-state median no more than 20 MiB above the initial comparable median over 8 h. | Reserve headroom for the OS, decoder and future device limits. Catch growth independent of a one-time cache fill. | Sample process resident memory at 1 Hz and track the OS peak. Use a fresh process per peak measurement. Use Linux RSS and VmHWM or Windows working set and peak working set. Compare equal session states over the first and last 10-minute steady windows. |
| P05 · Video continuity | First visible frame p95 ≤ 1.5 s over 30 local opens. In each 600 s clip, ≤ 0.5% missing unique frames, no unexplained visible gap > 150 ms. | Require sustained playback even when telemetry is active. | Measure from accepted play with the clip selected to first matching presentation. Compare unique displayed frame IDs with 18,000 expected frames. At most 90 may be missing. Repeated display refreshes do not count as new frames. |
| P06 · Alignment and seek | During continuous Video playback, absolute alignment error p95 ≤ 100 ms and maximum ≤ 250 ms. For 50 valid seeks, p95 ≤ 750 ms to a matching frame within 100 ms of target. No obsolete frame after reveal. | Keep telemetry and recorded evidence interpretable at normal speed. | Match frame PTS plus signed offset to session time at the same presentation instant. Test deterministic forward and backward targets including near boundaries, paused and running, with zero, positive and negative offsets. |
| P07 · Stability | One 8 h soak per platform and 100 open/close cycles. Zero crashes, unhandled errors, deadlocks, corrupt stores or GUI heartbeat gaps > 1 s. Every requested shutdown finishes within 3 s. | Expose rare teardown races, leaks and stalled services. | External supervisor watches process exit, 100 ms GUI heartbeat and shutdown request to exit. Repeat Mixed in the soak with seek and source replacement between runs. Check database integrity and handles after each cycle. |

### Interpreting evidence

- A 30 Hz telemetry publication cap does not impose a 30 Hz rendering target. Animate touch and viewport changes independently. Never count intentional idle frames as missed refreshes.
- Qt Quick frame timing and swap callbacks measure application or submission timing. Use platform compositor presentation traces or externally captured display frames to validate actual presentation. A video sink callback shows delivery to the sink. It cannot establish that the frame was displayed. Record decoder, sink and display loss separately. If only proxy measurements are available, mark the corresponding gate unverified.
- For alignment, compare matching clocks and include confirmed outliers. Test seeks in a separate run from continuity. Out-of-clip times must show no image. A seek that fails or times out fails the seek gate, even if telemetry recovers.
- Resident memory includes shared pages differently on each OS. Track private bytes, GPU allocations, decoder pools, CPU load, thread count, file handles and queue high-water marks separately. Re-run the same workload with diagnostics off and on, reporting the difference. Do not infer a GPU budget from RSS.
- In Stress, verify the [capacity rules](PRODUCT_REQUIREMENTS.md#proposed-capacity-envelope) at the limit and one over. Measure all queues during a deliberately blocked consumer. An overflow without a counter, a stale result becoming visible or a growing queue is a failure even when RSS passes.
- Keep timing events in bounded buffers. Export traces outside the GUI thread to a controlled test location. Control overhead with paired runs and report lost measurement events. Never store raw input text, paths or coordinates in performance evidence.
- A hosted runner may detect obvious regressions. Offscreen software rendering cannot qualify display cadence, touch latency, GPU use, video presentation or board performance. Set ARM targets only after selecting a device and measuring sustained thermals and power.

## M02 shell observation

A local Release smoke run on Debian 13 x86-64 in the cloud used GCC 14.2, Qt 6.8.2, Ninja 1.12.1 and the offscreen software backend. The staged executable loaded the embedded QML window, reported one swap and closed. After one warm-up, 10 sequential processes all returned zero. Median launch-to-exit time was **65.47 ms** with a range of 57.15–238.95 ms. Maximum observed peak resident memory was **31.42 MiB**.

The harness measured monotonic time immediately before each process spawn through child exit and read Linux child peak RSS via `wait4`. These observations describe the M02 workspace build only. They include teardown, omit user interaction and use no telemetry, media or physical display. Neither P01 nor P04 has been qualified.

## M03 source smoke measurements

The staged Release binary ran on cloud Debian 13 x86-64 with GCC 14.2, Qt 6.8.2, Ninja 1.12.1 and offscreen software rendering. Each workload had one warm-up and ten sequential measured launches. All 22 processes exited successfully. The smoke check requires one frame and an initial observation, then shuts down.

| Workload | Median launch to exit | Observed range | Largest peak RSS |
| --- | --- | --- | --- |
| Normal simulation, seed 42 | 60.61 ms | 55.05–70.68 ms | 31.52 MiB |
| CSV v1, 100,000 rows and 2,769,195 bytes | 88.72 ms | 73.52–249.15 ms | 47.89 MiB |

For reproduction, use the [staged executable](BUILD_GUIDE.md#launch-and-stage) with `--smoke-test --scenario normal --seed 42` or `--smoke-test --recording <local-file>`. Generate the large file with the [v1 header](docs/SESSION_DATA_FLOW.md#recording-v1), LF endings and rows `<t_ms>,12,77,10,4.25,30,98` for zero-based indices 0 through 99,999. Multiply each index by 36 for the timestamp in milliseconds. Generate the file before timing.

The harness measured Python `time.monotonic_ns()` from immediately before `os.posix_spawn` through `os.wait4` and divided each Linux child’s peak RSS in KiB by 1,024. The CSV run exercises the row ceiling with a file below the byte ceiling. Both workloads include process teardown. The measurements provide no evidence for sustained playback, frame cadence, touchscreen latency, desktop qualification or ARM performance.

## M04 shell smoke measurements

Using the staged Release build on cloud Debian 13 x86-64, GCC 14.2, Qt 6.8.2 and the offscreen software renderer, the M03 measurement procedure above produced the following results. One warm-up preceded ten measured launches per workload. All 33 processes exited successfully.

| Workload | Median launch to exit | Observed range | Largest peak RSS |
| --- | --- | --- | --- |
| Idle, no source | 129.94 ms | 116.25–658.20 ms | 46.04 MiB |
| Normal simulation, seed 42 | 121.97 ms | 109.96–549.70 ms | 48.02 MiB |
| CSV v1, 100,000 rows and 2,769,195 bytes | 122.64 ms | 111.08–270.87 ms | 66.42 MiB |

These short runs include teardown. The smoke test waits for a swap and any requested initial sample. The illustration loads asynchronously and may still be decoding at the first swap. The [shell integration test](TEST_STRATEGY.md#milestone-04-shell-checks) separately verifies image readiness. The large spread in launch times warrants a controlled startup trace on a reference desktop. None of these runs measure touch latency, sustained frame delivery or video decode.

## M05.1 observations

**Linux development evidence only.** The staged x86-64 Release executable used Qt 6.8.2 and GCC 14.2 on Debian 13 with the offscreen platform and forced software rendering. The cloud cgroup exposed a four-CPU quota and 32 GiB limit. `QSG_INFO=1` reported software and the bootstrap test confirmed the API after exposure. The installed executable alone measured **3,695,704 bytes**. This excludes shared Qt, system libraries and plugins. E04 remains open.

### Notification and rendering work

- An isolated Qt Test signal probe compared the previous M05 workspace with M05.1. A fixed set of 2,400 normal observations, seed 42, yielded 2,400 snapshot notifications in each run. The notification signal for the `notice` property fired 2,400 times before and **zero** times after the change. The regression test also exercises delayed, diagnostics, invalid, stale, fault, changed line and clear transitions.
- In separate [QML Profiler runs](EMBEDDED_OPTIMIZATION_GUIDE.md#graphics-and-qml) of `ShellUiTest::playbackAndTheme`, the `NoticeBar.message` binding in `Main.qml` ran 13 times before and once afterward. These short event-driven runs have different schedules. Use the fixed signal count for reproducibility. Neither count implies a proportional reduction in CPU time, battery draw or latency.

### Process samples

One illustrative pass per configuration. Start the Release executable with no source, then with `--scenario normal --seed 42` in a fresh process. Wait 2 s and sample `/proc/<pid>/stat` and `status` every second for 10 s. Use the process CPU tick delta over the whole interval with 100 ticks/s and the median of ten RSS samples. Stop these disposable processes externally after sampling. The separate smoke runs exit through normal application shutdown, using one warm-up and ten timed launches per configuration as in M03.

| Build and profile | Idle CPU | Simulation CPU | Median RSS idle / simulation | Median smoke ms idle / simulation |
| --- | --- | --- | --- | --- |
| M05 default | 0.00% | 2.19% | 49.42 / 49.59 MiB | 131.03 / 117.71 |
| Balanced | 0.00% | 2.10% | 49.45 / 49.57 MiB | 127.03 / 129.49 |
| Embedded Efficiency | 0.00% | 2.00% | 49.45 / 49.57 MiB | 110.59 / 125.97 |
| High Performance | 0.00% | 2.00% | 49.45 / 49.57 MiB | 118.30 / 126.81 |

CPU percentages use one core as 100%. A zero value means no tick increment was observed in that window. The shared host, short runs, asynchronous illustration and cold-cache variation preclude ranking profiles. There are no navigation or hide events during sampling. The profiles primarily affect those events. No sustained memory, power or startup acceptance result follows from this table.

The host lacked a DRM device, local camera device, usable thermal zones, battery telemetry, GStreamer development metadata and `gst-inspect-1.0`. GStreamer runtime factory lookup still found no `qml6glsink`. No pipeline ran. No physical display, ARM64, Windows, codec, external recording, thermal or battery result is claimed.

## M05.2 resource evidence

**Observed on Linux x86-64 only.** A temporary native Qt Test probe used the Release `settings_ui_test` target with Qt 6.8.2, GCC 14.2, Debian 13, offscreen software rendering and the 1280 × 720 shell. Five new processes per preset ran in rotating order. In each process, start with empty preferences and an explicit profile, wait for the static preview to reach Ready, then navigate View → Setup → Map with the existing click helper. At each stop wait 500 ms and read `VmRSS` in `/proc/self/status`. Record the image status, loaded Setup page and monitor flag alongside each sample. No simulation, media or screenshot capture. Values below are medians, in MiB.

| Preset | View | Setup | Map after leaving Setup | Map RSS range | Inactive resources at Map |
| --- | --- | --- | --- | --- | --- |
| Efficiency | 51.58 | 47.52 | 47.61 | 47.54–47.64 | Preview null, Setup unloaded |
| Balanced | 51.62 | 53.54 | 53.64 | 53.58–53.67 | Preview ready, Setup unloaded |
| High Performance | 51.61 | 53.54 | 53.58 | 53.56–53.60 | Preview ready, Setup retained |

The median difference between Efficiency and Balanced at Map was **6.03 MiB**. The decoded demo surface alone is approximately 5.99 MiB. The three View readings were close because every profile displayed the same image there. Reopening View in Efficiency requires another asynchronous load. The small difference between Balanced and High Performance at Map cannot establish a cost for keeping Setup loaded. All runs showed the monitor disabled outside Setup. In `performance.unit`, 200 refresh requests before completion resulted in one additional worker call. Timed sampling and power-saving limits were tested separately.

**Launch and footprint comparison.** On the same cloud host with empty configuration, run Release `--smoke-test` without a telemetry source. Interleave the three cases in alternating order, discard one warm-up per case and time process creation through clean exit for twenty launches each. M05.1 Balanced had a median of 124.08 ms (113.60–373.26 ms), M05.2 Balanced 127.62 ms (116.22–304.18 ms) and factory Auto 129.06 ms (118.38–320.11 ms). The observed Balanced median increased by 3.54 ms. The worker read, probe and larger shell add potential startup cost. Variation was too large to isolate a causal effect. This includes shutdown and does not measure first usable touch. The Release executable increased from 3,695,704 to 4,620,240 bytes, a 924,536-byte increase including new QML, settings code and Qt metadata. These file sizes exclude the shared runtime. Verify the packaged footprint on target.

**Limits for future changes.** Retain a single settings draft, a single pending save, at most one device probe and at most one cached static preview. Preserve the 64 KiB document ceiling. A hidden editor must schedule zero periodic refreshes. Compare the [same configuration](PERFORMANCE_CONFIGURATION.md) and workspaces for each change. Keep E01–E11 open until qualified. These short samples cannot establish long-term memory growth, end-to-end video costs, a battery benefit or a startup guarantee.

**MAP-05 disk budget.** A 32 MiB native ambient cache has a 48 MiB monitored working allowance including SQLite sidecars and one separate, non-overwriting quarantine slot up to 48 MiB. Respect the recorder's 580 MiB reserve. [Storage checks](docs/MAP_05.md#cache-policy) are sampled, so enforce strict volume ceilings externally.
