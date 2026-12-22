# Milestone 16.1 · Baseline and reliability audit

**Decision — retain the research-only recording hold.** This audit evaluates the current working tree. It introduces no runtime, build, test, schema, workflow or dependency changes. The remedies below are proposals for review.

## Baseline identity

| Item | Observed baseline |
| --- | --- |
| Checkout | `work` at `87bbfbf84a3fb5418e63b3f029d7737b50237522` (“test error resolved”), no upstream shown by `git branch -vv`. No fetch, reset, commit or push. |
| Working tree at intake | 260 tracked files, 50 modified and unstaged, 82 additional non-ignored files, no staged changes. Includes desktop, deployment, CI, media, tests and docs work. A checkout of the commit alone will produce a different system. |
| Tested snapshot | 342 paths, including 72 C++ translation units, 54 headers and 40 QML files across source, tests and benchmarks. SHA-256 of the path-sorted file checksum manifest is `3444b0c21173e277b4c0179692fa82bd411c0d04433de456180281066bbef4d5`. The report itself is outside that baseline. |
| Version | `0.15.1-research.1` from [CMake](../CMakeLists.txt). [Release verification](release/VERIFICATION.md) records **0.15.0** with 19/33 tests. [Platform compatibility](../PLATFORM_COMPATIBILITY.md) and [15.1 observations](../benchmarks/results/m151-linux/README.md) are newer. [M13](M13_RELIABILITY_AUDIT.md) used `021b89c`. Its line numbers and findings must be rechecked. |
| Host | Debian 13.7, Linux 6.18.64 x86-64, KVM AMD EPYC 9V74, five visible logical CPUs, cgroup 400,000 µs per 100,000 µs and 32 GiB. Overlayfs with 54,593,146,880 bytes free at inventory. Shared scheduling and caches. |
| Kit | GCC 14.2.0, C++20 without extensions, CMake 3.31.6, Ninja 1.12.1, Qt 6.8.2, GStreamer core/app/video 1.26.2, FFmpeg/FFprobe 7.1.5, Python 3.12.14, LLVM 19.1.7. Existing SDK only. Qt SQL with QSQLITE is required for the media library. |
| Display and hardware | Qt offscreen, software scene graph. No input, video or DRM render nodes or supported device counters in the inventory. No physical touchscreen, camera, GPU utilization, thermal, power, eMMC, Windows or ARM64 result. No claim about acceleration, camera-to-screen latency or real-time service. |

## Scope and architectural impact

The [product scope](../PRODUCT_REQUIREMENTS.md), [development plan](../DEVELOPMENT_PLAN.md), [architecture](../ARCHITECTURE.md), [media design](MEDIA_ARCHITECTURE.md), [recording policy](RECORDING_ARCHITECTURE.md), [test strategy](../TEST_STRATEGY.md) and [embedded guide](EMBEDDED_LINUX.md) distinguish implemented local research features from future qualification. The [17 ADRs](adr/) record the stack and boundaries (1–6), backend and recording isolation (7–8), profiles (9–10), local preview, verification, Live View and catalog (11–14), diagnostics, local workspaces and desktop parity (15–17). Some early ADR statuses are still proposals. This review uses the compiled targets and observed behavior to resolve conflicts.

| Boundary checked | Existing design to preserve | Implication for hardening |
| --- | --- | --- |
| Core and build | `gcs_domain ← gcs_contracts ← gcs_application / gcs_services`. Core-only returns before Qt discovery. CMake checks direct first-party links. | Keep backend evidence typed and portable. Link allowlists cannot prove thread safety, include isolation or lifetime correctness. |
| Composition | `gcs` wires `gcs_bootstrap`, `gcs_files`, services, QML modules `gcs_presentation` and `gcs_shell`, optionally `gcs_live`. GUI controllers own commands and snapshots. | Keep the desktop and embedded clients on one path. No pipeline control, SQLite, per-frame processing or recovery logic in QML. |
| Preview | `gcs_video` owns Session and Recorder. `gcs_gstreamer` implements the backend. The session uses a playback worker, streaming callbacks and a latest-frame handoff. The window owns the `gcs_video_surface` endpoint. | Evaluate source completeness before reducing terminal state. Visibility can suppress surface updates independently of recording. |
| Recording | One private BGRx copy before preview replacement, dedicated writer thread, appsrc → I420 → VP8 → WebM. Explicit lossy, video-only selection. Recorder lifetime includes drain, verification and publication. | Preserve bounded admission, timestamps and readback. Keep native callback and descriptor lifetimes valid even when shutdown fails. |
| Persistence and reporting | Linux LocalOutput stages and syncs. `gcs_library` uses worker-owned Qt SQL and separate files. `gcs_diagnostics` observes. The root waits asynchronously for pending work. | Treat source end, valid output, durable file, index transaction and journal observation as separate facts. No path-based ownership. Review WindowsOutput independently before claiming parity. |

[Build CI](../.github/workflows/build.yml) covers desktop presets, Linux sanitizers, Qt-free libraries, quality checks, optional media and staged packages. [Desktop distribution](../.github/workflows/desktop-distribution.yml) adds desktop media, ARM64 packaging, Ubuntu container checks and a conditional self-hosted board job. Hosted workflows were inspected only. The build workflow's explicit expected-name set still covers the older base inventory. CTest also runs the newer desktop tests. Protect those names and the full media inventory against accidental removal.

Earlier results provide context. [M11](../benchmarks/results/m11-linux/README.md) measured 9.441 s from Stop to library for 120 s. [M12](../benchmarks/results/m12-linux/README.md) used an earlier tour schema. [M14](../benchmarks/results/m14-linux/README.md) saved 3,602 frames but exceeded the deadline. [M15](../benchmarks/results/m15-linux/README.md) failed one of three 1080p attempts. The short 15.1 result does not supersede these longer or higher-load failures.

## Reproduction and measured baseline

The snapshot was built with separate fresh Ninja directories. The Qt-free checks used the documented core-only options with Debug explicitly set. `debug` is the base desktop build. `media` is Release with `-O3 -DNDEBUG`, GStreamer and Qt SQL enabled and QML profiling off in the application. The benchmark profiler uses its dedicated executable. CTest runs were serial. The bounded ASan/UBSan run selected six multimedia cases and their two generated fixtures. It did not run the full sanitizer matrix. The first Release and ASan/UBSan suites overlapped significant compiler and analysis activity. Repeats ran after builds finished, with Clang-Tidy still active. No case was skipped.

Use the [build guide](../BUILD_GUIDE.md) and [benchmark instructions](../benchmarks/README.md). To reproduce the tested file set from a matching working tree, the manifest is relative to that tree. The generated report and ignored build or distribution outputs are absent from it. Match the manifest first. Shell commands below use Bash and the workspace's pre-existing Qt and GStreamer SDK activation files. On another machine, use an equivalent kit.

```bash
audit_dir="$(mktemp -d)"
evidence_dir=/absolute/path/to/extracted/evidence
sha256sum --quiet -c "$evidence_dir/manifest"
mkdir -p "$audit_dir"/{tree,config,data,cache,temp,runtime}
chmod 700 "$audit_dir/runtime"
tar -cf - --null -T "$evidence_dir/files0" | tar -xf - -C "$audit_dir/tree"
cd "$audit_dir/tree"
source /workspace/.gcs-tools/activate.sh
source /workspace/.gcs-tools/gst-1.26.2/activate.sh
export XDG_CONFIG_HOME="$audit_dir/config" XDG_DATA_HOME="$audit_dir/data"
export XDG_CACHE_HOME="$audit_dir/cache" XDG_RUNTIME_DIR="$audit_dir/runtime"
export TMPDIR="$audit_dir/temp" GST_REGISTRY="$audit_dir/registry.bin"
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software PYTHONDONTWRITEBYTECODE=1
```

[The local evidence archive](../dist/audit/Arkabotics-GCS-01-M16.1-evidence.zip) contains source and binary checksum manifests, exact commands with UTC start, exit code and monotonic elapsed seconds, logs, JUnit and raw measurements. The helpers use generated clips, scratch volumes and harness-only fault injection. Use new filenames for all benchmark output, run timed workloads separately from builds and inspect child results inside the diagnostic logs. A zero wrapper exit means the wrapper completed and can include an intentional child failure. The host benchmarks use process CPU as a percentage of one core, sampled RSS and application handoff or swap proxies. None measure physical pixels, camera latency or thermal behavior.

| Check | Exit | Seconds | Result |
| --- | ---: | ---: | --- |
| Qt-free configure and build | 0 / 0 | 0.211 / 6.271 | Libraries built without discovering Qt |
| Debug configure and build | 0 / 0 | 1.483 / 454.330 | Base desktop built |
| Release media configure and build | 0 / 0 | 1.123 / 342.303 | Application, probe and test executables built |
| Debug CTest | 0 | 12.543 | 26/26 |
| Release CTest, loaded and repeat | 8 / 0 | 105.228 / 64.520 | 37/40 then 40/40. Initial failures were both Live UI variants and recording. |
| Targeted ASan/UBSan CTest, loaded and repeat | 8 / 0 | 22.993 / 18.722 | 7/8 then 8/8. First test failed with overload and interruption assertions. No ASan/UBSan error in these logs. |
| QML lint, Debug / media | 0 / 0 | 0.959 / 1.934 | Both `check-qml` targets passed |
| Clang-Format 19 | 0 | 0.844 | All 126 C++ source and header files across `src`, `tests` and `benchmarks` |
| Python benchmark unit tests | 0 | 0.271 | 11/11 |
| Telemetry smoke | 0 | 0.137 | Debug application accepted local CSV |
| Media smoke, pattern / WebM / MP4 / absent | 0 / 0 / 0 / 1 | 0.244 / 0.159 / 0.207 / 0.171 | 1 is expected for missing source. Times include process startup and shutdown. |
| TSan recorder / repeat / independent GStreamer control | 66 / 66 / 66 | 0.477 / 3.388 / 1.855 | Unresolved native/thread lifetime evidence (M1) |

The probe detected pattern, V4L2, VP8/WebM, H.264/MP4 and VP8 recording factories. It reported zero hardware-tagged decoder factories. Factory availability and the Software scene graph establish the local path only. No Windows translation unit requiring MSVC and Win32 headers was included in Linux Clang-Tidy. Targeted sanitizers leave the Qt/GStreamer dependency binaries uninstrumented. Linux media fixture and package compatibility records are distinct from the audit. This audit does not repeat package install and physical board qualification.

Clang-Tidy 19 completed successfully in 692.442 s in the Release compilation database. It covered 71 Linux C++ source paths, including both compile configurations for `ShellBench.cpp`. The tool suppressed non-user diagnostics under the project configuration and emitted no project diagnostics. Both benchmark clients and the copy probe built. QML Profiler and GStreamer tracing completed in 42.431 s. The Engineering trace counted 2,693 binding events over 7.40 s. Navigation counted 8,381 bindings and 3,220 creation events over 8.35 s. Trace overhead, different workloads and concurrent analysis preclude performance comparisons with earlier captures. The trace logged 75 encoder and 75 validator decoder buffers, and FFprobe independently matched all 75 frames. Buffer observations at element boundaries can include the same memory.

The copy benchmark ran 300 copies at each geometry. p95 was 0.178 ms for a 3,686,400-byte 720p frame and 3.652 ms for an 8,294,400-byte 1080p frame. The stage microbenchmarks made three unpaced 120-frame passes. Median CPU seconds for raw, conversion to I420, and conversion plus VP8 encode were 0.103 / 0.386 / 2.301 at 720p and 0.291 / 1.131 / 50.563 at 1080p. H.264 1080p decode and decode with BGRx conversion took 0.613 and 0.781 CPU seconds respectively. These comparisons rank the likely software encode cost on this host. Shared load and codec content sensitivity prevent converting them into sustained FPS or a supported envelope.

### Short playback and concurrent recording

A single pass through the existing Release fixture matrix used 10-second generated clips and the Efficiency profile. There were no active compiler, analyzer or CTest processes at the start of the measurement sequence. The tiny benchmark predicate check ran during this sequence. This is a shared VM without exclusive CPU, storage or thermal control.

| Input | CPU % of one core, playback / recording | Peak sampled RSS MiB, playback / recording | Source frames delivered per run | VP8 output independently decoded |
| --- | ---: | ---: | ---: | ---: |
| VP8 WebM 720p30 | 35.75 / 76.21 | 50.94 / 94.26 | 300 | 299 |
| H.264 MP4 1080p30 | 29.11 / 115.48 | 85.41 / 180.94 | 300 | 299 |
| H.264 MP4 720p60 | 29.39 / 123.27 | 58.06 / 126.22 | 600 | 599 |

All six exited 0. Each capture had one save event and no partials. The independently decoded counts matched the accepted counts and the output geometry and size. Camera and physical renderer comparisons were unavailable. These short samples do not close the sustained gates or certify operation at those formats.

All eight short UI sessions passed. Both full workspace tours completed 12 steps, returned to Live View, and independently decoded all 183 accepted frames. Stop-to-library was 544 and 598 ms, with peak process RSS of 118.30 and 114.83 MiB. Median click-to-next-swap was 11.67 and 12.66 ms, with a worst observation of 29.71 ms across these tours. Only 12 actions were sampled per tour. The lower texture count during navigation reflects the intentional suspension of the Live View surface. Source delivery stayed at 180 samples for each six-second action interval.

The copy, independent stage, profile, paired and workspace observations are host baselines. Real touch, camera, physical display confirmation, sustained GPU/power/thermal performance, full sanitization of dependencies, lock and sync semantics on physical removable media, and an eight-hour single-process soak remain outside the completed verification.

The five-minute 720p30 pattern workload completed 300.192 s and delivered all 9,001 received previews to the application, with 8,994 texture submissions and a 100.14 ms largest delivery gap. The recorder independently captured for 120 s and saved one 90,490,356-byte file. FFprobe matched all 3,602 accepted frames, with one notification and no partials. The recorder flagged overdue and the probe and benchmark exited 1, reproducing H4 under the sustained workload. Session cleanup and display loss flags stayed clear. The process averaged 34.95% of one core and reached 109.08 MiB sampled peak RSS. Whole-process CPU includes the preview-only tail and does not represent recording CPU alone. The command including independent decode took 309.678 s.

## Prioritized issue register

| Priority | Issue | Current evidence |
| --- | --- | --- |
| High | H1 · Incomplete input treated as normal EOS | Reproduced for VP8 WebM and fast-start H.264 MP4 |
| High | H2 · Writer overload during otherwise valid capture | Reproduced in the loaded Release suite and synthetic probe |
| High | H3 · Unresolved files after interruption or an uncertain rename | Reproduced at file and directory sync boundaries |
| High | H4 · Long verification and unreliable overdue flag | Timing and detection evidence below |
| Medium | M1 · Exceptional callback retirement | Unresolved TSan evidence and ownership review |
| Medium | M2 · Incomplete benchmark evidence | Current acceptance checks reviewed and tested below |
| Medium | M3 · Catalog failure omits publication from event history | Reproduced with a blocked SQLite path |
| Medium | M4 · Export durability | Confirmed missing destination directory sync. Physical loss untested. |
| Medium | M5 · Retained memory after transitions | Cycle evidence below. Allocation ownership needs attribution. |
| Low | L1–L3 · Capacity error, smoke scope and stale recording documentation | Capacity behavior and documentation discrepancy remain. Explicit media smoke is implemented. |

No Critical failure was observed. Source and output fixtures were generated, isolated and disposable. All relative multimedia source paths below are under `src/services/multimedia/`.

### H1 · Source completeness

**Reproduction.** Generate separate four-second 640 × 360, 30 fps clips (VP8 WebM and fast-start H.264 MP4). Reopen intact, half-length and 90%-length copies, and explicitly Stop recording on a fresh intact control after 1.3 s. All eight probe invocations exited 0, reported normal source end, and emitted one verified file event. FFprobe independently read 120 frames from each intact input. The half/90% WebM copies delivered 62/106, yielding 61/105 saved frames. The half/90% MP4 copies delivered 60/107, yielding 59/106 saved frames. Both cut formats still declared 4 s. Full input saves held 119 frames each because capture begins after the first input sample. Intentional Stop saved 42 WebM and 41 MP4 frames while both sources delivered their full sequence. A separate file truncated during playback produced an interruption, Incomplete and zero notifications. Malformed header input failed with no frames.

**Cause and required behavior.** `sources/LocalSource.cpp:68–119` checks identity, size and revision since open plus signature. `backends/gstreamer/Pipeline.cpp:182,252–273` handles EOS without a bus error as normal for files. `sessions/Session.cpp:226–241` drains the recorder normally. Output validation checks accepted frames, so a playable prefix can legitimately pass it. Detect evidence of short input at natural EOS, represent unknown extent explicitly and distinguish a requested Stop. Do not use nominal FPS as a completeness oracle.

**Coverage and correction.** Existing `VideoTest` covers intact, malformed, seek and replacement. `RecordingTest` checks source interruption and truncated output. Add bounded format-specific evidence with head/mid/tail cuts, intact and intentional Stop controls, offset seek, VFR, unknown duration and extra tracks. Check against container extent or reliable available timeline metadata without adding GUI work, whole-file buffering or a second unbounded scan. Require a terminal incomplete outcome on proven loss. Keep the source result separate from the verified output result.

### H2 · Writer overload under contention

**Reproduction.** The loaded Release suite failed three recording-related CTest entries. Recorder attempt 2 entered Incomplete after 10 frames with 29,491,200 bytes of private storage. Under the same shared host load, six 720p30 pattern trials requested 4 s of recording in 6 s of preview. Two unrestricted trials failed after 23 and 63 accepted frames. Four trials pinned to one CPU with 0, 2, 6 and 0 runnable competitors failed after 10 frames each. All hit the 33,177,600-byte high-water mark, left a partial, emitted zero saves and retained preview delivery (154–177 delivered). These runs overlapped build, analysis or CTest, so they cannot isolate the effect of the additional competitors. The uninstrumented Release suite repeat passed all 40 cases after builds finished while Clang-Tidy was still running.


In the controlled repeat after compilation and analysis ended, both unrestricted trials saved (123 and 122 accepted frames). Both one-CPU controls without extra worker processes overloaded after 11 frames each. With two and six runnable competitors on that CPU, capture overloaded at 10 and 6 frames. Peak private bytes reached 33,177,600 in the two pinned controls and the two-competitor run, versus 18,432,000 with six competitors. All four pinned trials showed continuing preview, zero saves and one partial. Affinity is a reproducible load constraint on this VM. It cannot stand in for the ARM device or prove the triggering check.

**Cause and required behavior.** `recording/Attempt.cpp:40–108,145–165`, `backends/gstreamer/WebmWriter.cpp:160–194` and `recording/LocalOutput.cpp:186–200` share a generic overload outcome for exhausted raw slots, queue age, push waits, allocation and output credit. The private high water can reach all nine slots at 720p. It does not establish the first trip site. Preserve the explicit failure and capture/preview isolation. A healthy request within its published operating envelope should finish with exactly the verified set of frames.

**Coverage and correction.** `RecordingTest::storageFaults` stalls the storage branch for one second and checks continuing preview, bounded memory and zero saves. It cannot attribute a natural saturation event. Add first-cause telemetry and per-stage monotonic timing for admission, queue age, demand, encode and write. Run matched 720p30 and 1080p30 tests under separately graded CPU and I/O stress. Refuse unsupported combinations where practical. Preserve credits, frame integrity and encoder settings while measuring.

### H3 · Crash recovery and uncertain publication

**Reproduction.** Killing the recording process after it wrote 48,394 bytes left a partial through three restarts. Two restarts saved 63 independently decodable frames each. One overloaded independently and left a second partial. The Linux fsync wrapper returned EIO on the staged file, leaving a partial with zero saves. EIO on the directory after rename produced Incomplete/publication-failed, zero advertised bytes and zero notices, while FFprobe decoded 44 frames from the final-name WebM. The control saved 45 frames exactly once. Simulated low blocks, quota, permissions and a child-only file size limit also gave explicit errors without publication.

The second harness exited immediately before and after each file/directory sync. All six file-boundary attempts left a partial hidden from the next two catalog scans. Five directory-boundary exits reached the hook and left a final-name file discovered as unowned on both scans. One pre-directory trial exited early without reaching its hook and is counted as a failed setup, not a boundary hit. All 12 scenarios preserved the unrelated sentinel and artifact hashes across both scans. SQLite integrity checks returned `ok`. The process-exit probes bypass application shutdown and do not model filesystem behavior after loss of power. A crash during catalog commit or staged deletion remains a code-review risk.

**Cause and expected behavior.** `recording/LocalOutput.cpp:120–150,217–259` counts partials but has no durable outcome record spanning rename and notification. `src/services/media_library/Catalog.cpp:110–186` grants ownership only with validated publication proof. File discovery is intentionally insufficient. Preserve uncertain artifacts, surface the outcome and allow idempotent reconciliation only with validated identity and durable state.

**Coverage and correction.** `LibraryTest::publicationAndRestart` covers normal restart and identity replacement, and `RecordingTest` covers failed publish, quota and collision. Add deterministic fault and restart cases at each durable boundary, including catalog and staged removal. A bounded recovery record with opaque attempt ID, volume/object identity, revision and durable step requires review of schema, migrations, retention and platform-specific sync semantics. Keep asynchronous recovery on storage owners. No automatic promotion or deletion based on names.

### H4 · Finalization latency and an observation-dependent deadline

**Cause.** `recording/Attempt.cpp:165–190` drains the writer, syncs and reopens the file, then runs readback verification and publishes. `backends/gstreamer/ValidateWebm.cpp:37–100` checks the index, decodes the complete accepted timeline and waits up to three seconds for each pull and EOS. It has no total validation deadline. `src/app/main.cpp` waits asynchronously for settlement on close. Stop-to-library includes index and GUI dispatch in addition to recording finalization. Compare it separately with time to verified publication and time to process exit.

**Overdue flag reproduction.** The disposable relink delayed regular-file sync by 3,250 ms. On the repeat with a responsive GUI owner, the valid six-frame recording settled in 3,373 ms and reported overdue. When the owner deliberately paused event delivery for 4.5 s after Stop, a valid five-frame recording settled in 4,506 ms and reported `overdue=false`, with one publication. The first loaded run also reproduced the missed flag in the paused branch. Its responsive control failed before reaching the wrapped sync. `Attempt::checkDeadlines` returns early for terminal states, and `finish` does not independently latch elapsed time before setting Saved. The injected sync itself establishes a deadline overrun even without knowing the exact worker completion instant.

**Expected behavior and correction.** Always latch the actual worker stop-to-terminal interval, even when the GUI does not poll, and report index latency separately. Add delayed sync, late observer, timeout and malformed tail cases alongside existing output checks. Attribute stage costs before changing the verifier. Evaluate bounded overlap or segmentation only with retention of index, timeline, decode and durable publication evidence. The responsiveness requirement applies while finalizing. Qualification still requires p95 ≤ 2 s and maximum ≤ 3 s to verified publication, across the specified workload and cycle count.

The current 120 s capture repeated the missed timing gate without active build or analysis jobs. The harness process exited 0 and published exactly one 90,516,435-byte file. FFprobe independently counted all 3,603 accepted VP8 frames at 1280 × 720. No partial remained. Stop to the observed library notification took **11.063 s**, and the recorder itself flagged overdue. The timing script exited 1. Over its 132.680 s process lifetime the benchmark averaged 68.90% of one core and sampled a 115.21 MiB peak RSS. Three independent demux-only reads had a median 0.0643 s, compared with 9.9529 s for demux and full VP8 decode of the same file. The separate reader processes supply comparative costs, while individual application stage timing remains unmeasured. This single run exceeds the maximum budget and does not establish a percentile.

### M1 · Exceptional teardown and concurrency — unresolved

**Evidence.** GCC ThreadSanitizer stopped at GLib `g_queue_pop_tail` on `RecordingTest::repeatedAndNavigation`. A non-halting repeat emitted 40 warnings and failed the functional assertion at line 143 after eight frames with writer overload. A separately compiled 20-buffer GStreamer-only `videotestsrc ! videoconvert ! fakesink` control emitted nine warnings, including that same GLib site. Each exited 66. Other stacks touch bus inspection in `Pipeline.cpp:181` and native destruction of a wrapped `RecordingFrame` via `RecordingPorts.h:39–45` and `WebmWriter.cpp:190`. Qt, GLib and GStreamer were not rebuilt with TSan. A common native report neither establishes a project race nor clears the other stacks. No demonstrated use-after-free or deadlock.

**Review and next check.** Preview retains shared callback state. In contrast, `WebmWriter.cpp:58–90,122–155,201–216` lends raw writer/output pointers to appsrc, pad and bus callbacks, clears graph objects even on unsuccessful NULL, and `Attempt.cpp:215–230` then releases the writer and output. The interface requires all native borrowers to retire by finish. `RecordingTest` exercises slow storage, interruption and retry, without proving quiescence on a failed native transition. Reproduce with instrumented dependencies and a deterministic delayed callback plus failed NULL. Demonstrate a barrier on the worker or retain isolated state and storage until the last callback retires. Bound new admissions during quarantine. Do not block the UI or suppress the sanitizer globally.


### M2 · Benchmark workload verification — original gap narrowed, residual gap reproduced

The M13 oracle uses a legacy M12 row missing newer evidence and rejects even its unmodified control. A current-schema M14 tour passed the same predicates. Independent mutations to decoded frame count, missing accepted count, leftover files, step count, final page and publication count were rejected. Delay to 25,000 ms and an overdue flag were rejected by the timing gate while preserving the distinct integrity verdict. This matches the existing negative tests in `benchmarks/scripts/test_benchmarks.py`.

Mutating **both** the accepted and independently decoded counts to one still passed integrity and time. That synthetic row is evidence about the oracle only. It is not evidence that a physical one-frame file survived the in-process tour. In `benchmarks/scripts/suite.py:97–145`, the file count match and navigation checks do not require the recording to span the expected interval. `ShellBench.cpp` checks that recording is active during navigation. Add workload duration and ordered marker checks with defined tolerances for admission delay and explicit Stop. Keep process status, deadline, independent decoded frame count, expected workload and sequence integrity distinct. This is confined to the benchmark and validation tools.

The same mutations also ran against the completed current tour with identical verdicts. Raw fixture trace and mutated predicate results are retained separately.

### M3 · Saved file missing from event history — reproduced

**Evidence.** A separate test driver linked the real UI test libraries, reused the `LiveUiTest` screen, attached an enabled in-memory `EventJournal` and clicked Record, confirm and Stop. With normal SQLite, 18 frames saved, one WebM, one indexed publication and “Recording published” in history. Placing a directory at the temporary `recordings-v1.sqlite` path prevented index opening. The recorder saved 19 frames in one WebM. The UI warned “File saved. Library indexing failed.” History showed Recording started with neither publication nor an indexing failure. Zero indexed publications. This test covers the live event feed, not persistence of the journal across process restart.

**Cause and correction.** `src/app/live/LiveController.cpp:80–83` dispatches verified publication to the library. `LibraryController.cpp:104–111,173–181` can reject or fail indexing. `src/presentation/LibraryModel.cpp:91–99` emits `published` only on success. `src/app/EventJournal.cpp:84–94` derives Saved from that signal. Observe the recorder's terminal publication and the index reply separately at the composition boundary, correlated by an opaque ID. Keep path data out of history and retain bounded event batches. `LibraryTest::invalidIndexAndCache` and normal publication tests miss the combined path. Force catalog failure, retry and restart, assert one durable file event and a distinct index outcome. Also test a capture shorter than the 100 ms progress interval.

### M4 · Export durability — missing sync confirmed, loss unproven

**Evidence.** Linux `strace -f -yy` on `LibraryTest::inspectAndExport` observed a successful staging-file fsync and no-replace rename of Walk.webm, followed by another staging-file sync and a collision returning EEXIST. No destination directory sync followed the successful rename. Byte comparison and collision protection passed. This is a syscall observation on overlayfs. No physical power interruption or actual data loss was tested.

**Cause and correction.** `src/services/media_library/Files.cpp:122–156` returns after renaming and disabling removal. `Library.cpp` then announces export. Verify final identity, close status and parent directory durability on supported volumes. Distinguish uncertain completion from confirmed success, preserve the original, and keep sync latency on the worker. Add injected file/parent sync, close, removal and retry-collision tests. Windows export is explicitly unavailable in this implementation.

### M5 · Retained memory after repeated teardown — observed, cause unresolved

The existing M13 cycle driver linked to the current Release build used 100 open/capture/stop sequences in one process without a window. It alternated explicit recording Stop with graceful session Stop. All 100 produced one verified file and notification each. RSS at 30 ms after settlement was 26,432 KiB in cycle 1, 134,284 at 10, 137,372 at 50 and 140,288 at 100. Median over the last 20 was 139,220 KiB. Every sample had seven threads and six descriptors (the FD snapshot includes enumeration). Files passed the internal writer verifier. This driver did not independently decode all 100.

`recording/Recorder.cpp:58–76`, `recording/Attempt.cpp:87`, `include/gcs/media/RecordingPorts.h:35–53` and native graph teardown in `backends/gstreamer/WebmWriter.cpp` are credible attribution sites. The steep warm-up followed by much slower growth, stable handles and historical M13 sensitivity to allocator arenas permit several explanations. No linear leak is established. The existing settlement test does not capture live allocations and lease retirement. Measure active leases, warmed idle windows, allocator reachability and native pools across repeated matched runs and the long soak. Do not change allocator policy, reuse threads or expand caches until measured. Keep RSS, live allocations and hardware buffer ownership separate.

### Low follow-up

- **L1.** The writable storage fixture allowed recording at 9,999 existing entries and returned `storage-access` at 10,000. `LocalOutput::reconcile` counts direct regular entries within a fixed enumeration limit. Report capacity distinctly and check one below, at and above the limit without relaxing it.
- **L2.** `--smoke-test` is a shell check and still accepts a missing video. The existing `--media-smoke-test` now verifies an initial texture and cleanup and correctly returns 1 for missing video. CTest covers missing, malformed and plugin-unavailable cases. Use the media-specific check in media CI and preserve the separate shell gate.
- **L3.** `RECORDING_ARCHITECTURE.md` step 6 still describes the catalog subscriber as future work. Its M09 section and the CMake target describe the implemented Qt SQL catalog. Reconcile the text during the proposed recovery design update.

## Recommended sequence for approval

These are proposed acceptance conditions. This audit stops before any implementation. Existing [P01–P07 and embedded gates](../PERFORMANCE_BUDGET.md) and [P08–P12](PERFORMANCE_BUDGET.md) still apply.

1. **Preserve the evidence and establish trustworthy failures.** Keep the exact snapshot identifiable before changing it. Promote both-container cuts, the fsync controls, delayed-observer case and negative benchmark mutations to repeatable tests. Record first failure site and monotonic stage boundaries, including Stop, final push, EOS, release, file sync, validation, directory sync, verified publication and index reply. Require separate integrity, completeness and timing results, no silent skipped tests and no change to the configured recording quality or bounds. Run healthy suites without competing compilation and keep deliberate stress as a separate reported job.
2. **Resolve H1 and prove M1 teardown safety before performance work.** Agree how to display unknown source extent and explicit early Stop. Require every known short source to fail or carry explicit incomplete status, intact and intentional segments to complete, and zero unqualified saves on proven loss. Require no callback past resource retirement, double release, hung retry or early reuse in failed-NULL, delayed-sink, source replacement and shutdown tests. A confirmed lifetime violation takes priority over throughput.
3. **Review H3 persistence with M3 and M4 together.** Approve a bounded durable recovery record, retention rules, migration and per-filesystem durability contract before coding. On three exits at each boundary, restart twice. Require idempotent recovery, intact unrelated hashes, SQLite integrity, one terminal outcome per attempt, at most one publication, no overwrite and no deletion rights based on names. Confirm indexing and export separately. Keep the original on any uncertainty.
4. **Characterize H2 before choosing H4 changes.** Define the supported resource envelope by source, geometry, rate, volume, CPU limit and profile. Exercise 720p30, 1080p30, high-rate footage, navigation and graded CPU/I/O pressure independently. Inside the envelope require 50/50 valid outputs with independent frame IDs and timestamps within one time-base tick, Start p95 ≤ 1.5 s, Stop-to-verified-publication p95 ≤ 2 s and maximum ≤ 3 s. Outside it require explicit refusal or a visible fault within 1 s of a limit breach, no false success, no unbounded growth and continued preview through a 5 s writer stall. Review any segmentation or overlapping verification proposal against ADR 0012 first.
5. **Close retention and platform gates.** Track measured allocation and lease lifetimes over 100 transitions and an 8 h soak. Require zero crashes, deadlocks, corrupt stores or growing handle counts, no GUI heartbeat gap above 1 s, healthy close ≤ 3 s and warmed median RSS increase ≤ 20 MiB between comparable ten-minute windows. Repeat with the actual target display and volume. Keep physical P08/P09, touch, hardware decode, power, thermal and ARM resource limits open until measured.

**Decisions requested.** Approve the user-visible semantics for incomplete and unknown source extents, the persistence and recovery ownership model, and the first supported load envelope. Decide whether segmenting or overlapping verification may be prototyped under a separate design review while retaining full verification. No queue increase, silent quality reduction, automatic cleanup of uncertain files, change in stack or relaxation of deadlines is recommended.
