# Performance budget and measurement protocol

**Milestone 01 · Proposed engineering targets, pending qualification.** These values are starting hypotheses for the [desktop requirements](PRODUCT_REQUIREMENTS.md). They are neither contractual guarantees nor results. Review after the first instrumented build and again after integrating video. Never relax a threshold to turn an unexplained regression into a pass.

## Qualification conditions

- **Reference desktop assumption.** Qualify Windows and Linux separately, initially on a four-core x86-64 system with 8 GiB RAM, SSD, integrated GPU and a fixed 60 Hz 1920 × 1080 display at 100% scaling. Use AC power, normal power profile, compositor enabled and a stable thermal state. Select specific CPU, GPU, drivers, Qt minor, OS builds and media backend before judging a release. Repeat usability checks at the other size and scale profiles.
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
| P04 · Memory | Idle ≤ 200 MiB after 60 s. Peak ≤ 512 MiB in Mixed, Video and Stress. After warm-up, final steady-state median no more than 20 MiB above the initial comparable median over 8 h. | Reserve headroom for the OS, decoder and future device limits. Catch growth independent of a one-time cache fill. | Sample process resident memory at 1 Hz and track the OS peak. Use a fresh process per peak measurement. Use Linux RSS and VmHWM or Windows working set and peak working set. Compare equal session states over the first and last 10-minute steady windows. |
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
