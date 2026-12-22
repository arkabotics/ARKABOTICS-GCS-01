# Milestone 16 · Baseline hardening and architecture preparation

**0.16.0-research.1 is an evaluation candidate. Keep the recording qualification hold.** This report covers local software paths only. There is no verified radio, aircraft session, network video, camera-to-screen latency, production acceleration, certification or physical handheld result.

## Revision and method

Work began on branch work at 87bbfbf84a3fb5418e63b3f029d7737b50237522 with pre-existing changes. All 342 paths in the [16.1 working-tree manifest](M16_BASELINE_AUDIT.md) matched before editing. Those files identified themselves as 0.15.1-research.1. The [0.15.0 verification](release/VERIFICATION.md) and previous benchmark directories remain historical. No reset or publication.

The Debian 13.7 x86-64 VM exposed AMD EPYC 9V74, five logical CPUs, four CPU equivalents by cgroup, 32 GiB and overlayfs. Kernel 6.18.64, GCC 14.2, CMake 3.31.6, Ninja 1.12.1, Qt 6.8.2, GStreamer 1.26.2, FFmpeg 7.1.5, LLVM 19. Qt offscreen and the Software scene graph were forced. No camera or DRM devices were present. The run used local temporary fixtures, separate XDG paths and storage fault injection in disposable binaries only. Performance is sensitive to VM scheduling.

## Evidence and decisions

| Finding | Change and result | Qualification boundary |
| --- | --- | --- |
| H1 | LocalSource checks explicit top-level extents before decoding. Pipeline considers natural single-track EOS separately from requested Stop. The four audit cuts saved playable prefixes in 16.1. They are now rejected before frame delivery. | Unknown lengths are unsupported. Complete byte counts alone cannot prove provenance. Missing timeline metadata, longer secondary tracks, decoder concealment and a consistently rewritten shorter clip limit detection. |
| H2 | Recorder admission requires a fresh frame. Attempt records a first pressure cause and queue and push maxima. WebmWriter limits encoder threads to available CPUs, retains the bitrate, speed settings, frame and byte limits, and gates callbacks on retirement. | Capacity remains finite. Overload stops the attempt explicitly. Affinity is a software constraint, not a handheld or power model. No qualification of arbitrary concurrent workloads. |
| H3 | A bounded, transactional SQLite recovery inventory reconciles partials, uncertain final names and staged removals on startup. A committed matching revision is required for managed deletion. A failed index no longer suppresses the file publication event. | No automatic salvage, repair, ownership promotion, cross-resource atomic commit or power-loss guarantee. Use the [recovery guide](FAILURE_RECOVERY_GUIDE.md). |
| H4 | Stop-to-terminal timing is latched by the worker. Longer readbacks distribute complete VP8 groups to bounded queues. Every accepted frame still requires decode, a matching timestamp and geometry. The matched 120 s trial improved markedly but missed P10. | The dominant cost remains full software decode. No p95 qualification from one run. No overlapping pre-publication validation, segmentation or weaker integrity standard. |

The original decoder-thread experiment used the same 15 s recording twice per thread setting. The 0, 1, 2 and 4 settings all took about 1.25–1.37 s. This justified testing independent keyframe groups instead. [ADR 0018](adr/0018-recording-evidence.md) documents limits and storage evidence. [ADR 0019](adr/0019-session-isolation.md) documents the separate flight contracts. The flight owner is tested through a local mock and has no live transport. Existing simulation, replay and media lifetimes remain independent.

## Performance comparison

[Raw results and reproduction](../benchmarks/results/m16-linux/README.md) use the original shell workload and stop boundary. The first 120 s run, six short fixture processes and eight tour measurements were taken during implementation, after adding recovery and bounded verification. Subsequent changes included an additional EOS check, callback lifetime protection, flight contracts, event reporting a UI test synchronization correction and the one-worker change. The last column repeats the full UI trial with the final binary.

| 720p30 synthetic UI trial | 16.1 | M16 intermediate | M16 final |
| --- | ---: | ---: | ---: |
| Confirm click to observed active | 96.05 ms | 98.80 ms | 99.88 ms |
| Stop click to library observer | 11,062.62 ms | 4,115.15 ms | 3,923.74 ms |
| Worker Stop to verified publication | Uninstrumented | 4,096.86 ms | 3,908.21 ms |
| Drain / sync and reopen / verify / publish (ms) | Uninstrumented | 4.15 / 35.98 / 4,055.85 / 0.88 | 7.40 / 33.74 / 3,865.56 / 1.51 |
| Accepted and independently counted | 3,603 | 3,603 | 3,603 |
| GUI deliveries during 120 s | 3,600 | 3,595 | 3,600 |
| Click to Qt swap p95 / max | 8.11 / 20.64 ms | 8.24 / 58.38 ms | 9.85 / 34.23 ms |
| Whole-process CPU, one core = 100% | 68.90% | 79.41% | 78.06% |
| Sampled peak RSS | 115.21 MiB | 125.48 MiB | 114.36 MiB |

Stop-to-library fell by 64.5% on the final run. Both candidate runs exited 1 because the maximum remains 3 s. Verification consumed approximately 99% of the worker interval. The final file was 90,531,519 bytes with one notification and no partials. The observer sampled up to 15 threads. Mean CPU increased by 9.16 percentage points of one core versus 16.1. Peak RSS was within 1 MiB of baseline in the final run. Startup, swaps, delivered frames and actual emitted light are distinct boundaries. A click to the next Qt swap does not demonstrate presentation of the intended pixels.

| 10 s input | Baseline CPU % preview / capture | M16 CPU % preview / capture | M16 peak MiB preview / capture | Matched output frames |
| --- | --- | --- | --- | ---: |
| VP8 WebM 720p30 | 35.75 / 76.21 | 15.84 / 68.42 | 51.02 / 90.81 | 299 |
| H.264 MP4 1080p30 | 29.11 / 115.48 | 27.69 / 133.88 | 85.58 / 180.90 | 299 |
| H.264 MP4 720p60 | 29.39 / 123.27 | 26.96 / 134.13 | 58.06 / 105.23 | 599 |

All six processes exited 0. The first preview frame precedes recording. Two runs each of off, capture, navigation and the 12-step tour passed. Across both runs, nearest-rank click-to-swap p95 in ms changed from 8.66 to 9.02, 8.34 to 9.05, 22.12 to 31.51 and 26.75 to 22.81 respectively. The tour maintained approximately 30 GUI deliveries/s. Matching accepted and decoded counts of one now fail the benchmark's requested-duration check. None of these short comparisons proves sustained throughput, absolute display latency or causal CPU improvements.

## Fault injection and resource limits

The following checks preceded the final low-resolution encoder adjustment. The shortened source, transaction and verification paths are also covered by the automated suite. The evidence bundle retains failed runs and successful controls. A zero driver exit means the experiment ran. Individual child outcomes determine the finding.

| Check | Observations |
| --- | --- |
| Input integrity | Both intact clips saved 119 frames. Explicit Stop saved 41 and 42 frames. FFprobe agreed. WebM and MP4 cut to 50% or 90% delivered zero frames and no publication. Automated tests include 1% and 99% cuts and a WebM declaring more time than the decoded video. A malformed source was rejected. Changing the file during use produced Interrupted, 11 admissions and no successful recording. |
| Writer pressure | Two unrestricted controls saved 122 frames each. On a single CPU with no competition both controls saved 122 or 123, versus failure after 11 in the audit. With two or six competitors on the same CPU the recorder stopped after 29 or 13 admissions. Preview delivered 172 or 160 frames. No notification. Peak private frame bytes 33,177,600. Nine 720p BGRx allocations fit the existing 32 MiB limit. Native codec pools and the rest of the process are additional. |
| Storage | Quota, access denial and file-size limits respectively produced insufficient space, storage access and failed write. Injected low free space and file sync EIO prevented save. Directory sync EIO left a decodable 45-frame final name without a success notification. The control saved 45 frames once. A UI test rebuild overlapped part of these fault runs. No throughput inference. |
| Restart | SIGKILL left a candidate. Two subsequent attempts saved 63 and 62 frames. A third hit the raw limit at 57 with no notification. Separate linker hooks exited immediately before and after file sync and directory sync, three times each. All 12 runs retained identical hashes through two independent restarts each. Exactly one review row per run, no ownership or duplicate promotion, unrelated file preserved, SQLite integrity OK. For these tiny directories the 24 recovery requests took median 11.18 ms and maximum 15.32 ms. |
| Late completion | Delaying regular-file sync 3,250 ms yielded one saved file and an overdue indication in both the responsive and paused observer trials. Observed settlement 3,329 and 4,508 ms. The paused observer previously missed the warning. |
| Lifetime | 100 short start/stop cycles produced one notification each. Settled counts stayed at six descriptors and seven threads. First and last ten median RSS 129.7 and 141.0 MiB, versus 130.5 and 136.0 in 16.1. Increased retained memory warrants a longer soak. This series cannot establish leak freedom or qualify 50 full P10 trials. |
| Other audit findings | The shell now rejects an equal one-frame pair for a longer interval. Extended preview also checks requested capture duration and frame count. With a blocked index, event history still showed publication of a 20-frame file, zero indexed files and a UI warning. This does not establish durable history of the index failure. Linux export traced parent-directory sync. Driver retirement and the baseline TSan findings remain open. |

## VP8 scheduling decision

The initial five-minute probe delivered 8,982 of 9,001 frames with 8,968 texture submissions. Its recording failed after 107 admissions (3.566 s), with peak push 210.63 ms, peak queue age 161.89 ms and all nine private slots held. One partial remained. There was no save or notification. The peak push alone cannot explain every slot holder.

For a controlled comparison, relink only the writer, keep bitrate and speed fixed, request 5 s of 720p30 VP8 during 6.4 s of preview, alternate 2/1/1/2 encoder workers. All eight controls passed across unrestricted and two-CPU affinity. Add one, then two competing CPU jobs pinned to the same two CPUs. All four two-worker attempts exhausted the raw slots after 87, 11, 75 and 121 frames. All four one-worker attempts saved 152–153 frames, peak private bytes at most 7,372,800. This supports a pre-arm limit of one up to 1280 × 720 at 30 fps. Higher rates and larger sizes keep the CPU-limited prior policy. Scheduling and encoded bytes can vary. No claim of visual equivalence, deterministic throughput or universal superiority.

## Sustained probe after the worker adjustment

| 300 s preview with 120 s recording | 16.1 | M16 rerun |
| --- | ---: | ---: |
| Session open to first sink callback | 70.25 ms | 74.17 ms |
| Preview received / delivered / submitted textures | 9,001 / 9,001 / 8,994 | 9,001 / 8,991 / 8,973 |
| Largest delivery gap | 100.14 ms | 114.27 ms |
| CPU, full process including preview-only tail | 34.95% | 35.71% |
| Sampled peak RSS / peak thread count | 109.08 MiB / 12 | 107.02 MiB / 9 |
| Accepted / independently decoded | 3,602 / 3,602 | 3,602 / 3,602 |
| Published bytes | 90,490,356 | 90,542,710 |
| Notices / partials / benchmark exit | 1 / 0 / 1 | 1 / 0 / 1 |

Preview delivered 29.97 frames/s on average. First admission took 34.85 ms from attempt construction. The writer reached nine slots with maximum push 181.26 ms and queue age 258.38 ms. This leaves little headroom. Stop to publication was 4,128.46 ms including 4,091.90 ms for validation. Integrity passed and the original timing gate failed. The process ran for 300.20 s. Independent decode and the harness brought wall time to 311.45 s. The stricter sustained-duration predicate added during the preview-only tail was applied again to the result. It preserves the failing verdict. These measurements include a resumed VM with matching reported CPU, quota, OS and runtime versions. There was no dedicated physical core reservation.

## Reproduction and code scope

The evidence ZIP contains paths.txt with 63 modified paths and 15 additions against the audit snapshot, excluding the pre-existing audit report. The source ZIP includes the original working changes. See the source and binary manifests for exact contents. Major touched areas are domain and application lifecycle contracts, GStreamer file acquisition, writer and verifier, recording attempts, media library and catalog, application controllers, presentation state, tests, benchmarks, CI inventory, version metadata and engineering specifications. No production QML layout change, new runtime SDK or transport. ADR 0019 describes admission and expiry. A close request also requires the current binding and a non-regressing timestamp.

Use the existing build kit and the [isolated benchmark procedure](../benchmarks/results/m16-linux/README.md). Representative commands follow. The evidence log runs.tsv records exact invocations, starts, exit codes and wall seconds including intermediate failures.

```bash
cmake -S . -B build/core -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGCS_CORE_ONLY=ON -DBUILD_TESTING=OFF
cmake --build build/core -j4
cmake --preset debug
cmake --build --preset debug --parallel 4
cmake --build build/debug --target check-qml -j4
ctest --preset debug -V
cmake --preset media
cmake --build --preset media --parallel 4
cmake --build build/media -j4 --target check-qml gcs_bench_ui
ctest --preset media -V
python3 -B benchmarks/scripts/test_benchmarks.py
cmake --preset sanitize -B build/media-asan -DGCS_MEDIA_GSTREAMER=ON
cmake --build build/media-asan --target flight_session_test recording_test video_test video_lifecycle_test video_frame_test diagnostics_test library_test --parallel 4
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ctest --test-dir build/media-asan -R '^media[.](lifecycle|diagnostics|integration|library|recording|frame)$|^flight.session$' -V
```

Earlier runs caught a malformed fixture classified as interrupted, a modal interaction before rendered geometry settled, and navigation failing to stay in recording. The first two were corrected. The consent test then passed 30/30, a loaded suite passed 41/41 and four additional navigation runs passed. The failed navigation run had no pressure attribution. Its precise cause remains unknown. The test now retains pressure diagnostics. No disabled tests or automatic retries were added.

## Final pressure and interaction checks

The final six one-CPU comparison trials saved both unrestricted controls (123 frames each) and both single-CPU controls (122 each). With two then six additional CPU jobs pinned to that same core, admission stopped at 109 and 11 frames. Both reported raw-slot exhaustion, zero publication and continued preview (173 and 166 deliveries). The short control regression is corrected on this host. Sustained operation under arbitrary contention remains unqualified. Retain the existing 500 ms age and push limits and visible Incomplete result. Increasing memory limits would defer a service-rate shortfall.

The Release Live UI tests measured 20 grid toggles per phase, click through next swap. While recording, normal and 1.5× scale p95 were 9.56 and 13.74 ms versus 10.41 and 36.29 ms on the audit rerun. Maxima were 24.85 and 27.78 ms in the candidate. Separate 1.25 s diagnostics intervals delivered roughly 29–30 frames/s. Scheduler variability and short windows preclude a sustained improvement claim. Independent physical UI frame timing, input-to-light and camera latency are unmeasured.

## Qualification decision

- **H1 addressed for the tested subset.** Keep the fail-closed container policy. Expand fixtures before widening format support. Explicit Stop is permitted on an otherwise healthy source.
- **H2 mitigated.** Controls, bounded admission and explicit failure reporting work on the tested host. Overload remains possible, including with ordinary preview during shared CPU stalls. Confirm the admissible workload on target hardware.
- **H3 addressed for conservative local restart review.** No silent promotion. Manual inspection remains necessary. Test physical storage removal, power loss, full database, remount and NTFS behavior separately.
- **H4 improved, deadline missed.** Hold P10. Do not remove full verification or measure only drain. A different transaction design, such as verified bounded segments, needs architectural approval and evidence that it preserves user-visible file semantics and final verification.

Before M17, repeat 50 complete healthy P10 cycles with independent marker checks and the original 2 s p95 and 3 s maximum. Attribute retained memory over the eight-hour soak. Investigate TSan with compatible instrumented native dependencies, failed NULL transitions and blocked driver or filesystem calls. Verify the graphics path, interaction, thermals, memory, permissions, real camera and recording on the intended devices. Require a review of the supported source envelope and any verification redesign. No M17 work or public release was started.

## Release and package verification

Local output directory `/workspace/ARKABOTICS-GCS-01/dist/0.16.0-research.1/`. The SHA256SUMS file names all deliverables. No Git tag, push, signed installer or remote release was created.

| Artifact | Executed check and limit |
| --- | --- |
| arkabotics-gcs-0.16.0-research.1-ubuntu-24.04-amd64.deb and .tar.gz | packaging/ubuntu.py built and checked the private Qt runtime and 800×480 offscreen launch. Checksums passed. Extracted deb ran version, fullscreen pattern, WebM and MP4 using a 24.04 loader and GStreamer sysroot on Debian. Optional plugin load warnings (21) in the incomplete sysroot. An initial extraction used a non-directory and was repeated with a dedicated path. No native install or newer Ubuntu qualification. |
| arkabotics-gcs-0.16.0-research.1-linux-x86_64.tar.gz | CPack and cmake/verify-linux-package.sh exited 0 on this host. Requires compatible system runtimes. |
| arkabotics-gcs_0.16.0~research.1-1_arm64.deb and deploy-uno.sh | ARM64 cross-build, ELF and package content checks, packaging/verify-arm64.sh under QEMU, fullscreen smoke and expected absent-file rejection passed. No physical launch. |
| arkabotics-gcs-0.16.0-research.1-source.zip and -evidence.zip | Source snapshot and reproduction material. Keep the evidence separate from deployed assets. |

The available runtime reported zero hardware decoder factories. The software path is the only one evaluated. Arka-UNOQ name lookup exited 2. There was no board connection from this environment. No device changes, physical display, USB camera, eMMC, GPU, power or temperature results. No Windows build host, Windows package, real Ubuntu 26.04 run or hosted Actions run. See the [release notes](release/RESEARCH_0.16.0.md) and [recovery guide](FAILURE_RECOVERY_GUIDE.md).

## Final automated results

| Check | Exit | Evidence |
| --- | ---: | --- |
| Qt-free Debug, desktop Debug and media Release builds | 0 | CMake and Ninja. Final incremental rebuild including media QML lint 21.58 s. Debug QML lint passed separately. |
| Debug CTest | 0 | 27/27, 13.05 s |
| Media Release CTest | 0 | 41/41, 69.20 s |
| Selected ASan, leak detection and UBSan | 0 | 9/9 including fixture setup, 23.00 s. No sanitizer failures in this selection. No new TSan verdict. |
| Python benchmark tests | 0 | 11/11 including the short-duration rejection |
| clang-format-19 and clang-tidy-19 | 0 | C++ source/header format check and targeted analysis across 15 translation units. No project diagnostics. System warnings suppressed by tool defaults. |
| Debug CSV smoke, Release fullscreen pattern, WebM, MP4 | 0 | 193, 304, 188, 213 ms respectively versus 137, 244, 159, 207 ms in the audit. Single launches including shutdown, different VM scheduling. The pattern increase of 60 ms needs repeated launch profiling before attribution. |
| Missing clip | 1 expected | Explicit unavailable error, 177 ms |
| 120 s shell and five-minute sustained benchmarks | 1 each | Both final files matched accepted counts. Both exceeded P10. No qualification pass. |

No disabled or skipped CTest entries in the three final selections. Build and test logs are in the evidence ZIP. These tests exercise incremental local builds and cannot certify deployment to an untested host.
