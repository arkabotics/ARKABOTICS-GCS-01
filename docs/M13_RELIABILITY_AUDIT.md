# Milestone 13 · Independent architecture and reliability audit

**Decision — hold recording qualification.** The Linux prototype protects many failure paths, but a damaged input can look complete, recording can fail under contention, and file recovery after a crash or uncertain publication is incomplete. Both five-minute workloads failed their acceptance checks for different reasons. One overloaded after 43.5 seconds of recording. The other produced a verified file but exceeded the Stop deadline.

**Baseline** — arkabotics/ARKABOTICS-GCS-01 at `021b89c69cc8a43c96704373211e346e915ca3fe`, whose Git subject is `milestone 14`. That label does not establish completion of later milestones. The audit used the requested M13 scope. No runtime, architecture, build, test or CI changes. The separate evidence archive includes audit-only harnesses and raw measurements. No changes pushed.

| Severity | Count | What needs a decision |
|---|---:|---|
| Critical | 0 confirmed | Continue testing native failure and recovery paths. |
| High | 4 | Source completeness, overload under contention, crash recovery and Stop latency block recording qualification. |
| Medium | 5 | Resolve concurrency uncertainty, benchmark checks, journal accuracy, export durability and memory retention. |
| Low | 3 | Improve capacity errors, smoke-test scope and stale documentation. |

## Scope and interpretation

The inventory covered 259 tracked files, including 70 C++ translation units, 52 headers and 40 QML files. The review traced CMake targets, source includes and QML imports, product rules and ADRs, application wiring, source and recording paths, storage, UI, telemetry, diagnostics, CI, tests and prior measurements. Detailed manual review concentrated on lifetime, error and data-loss paths. This is a risk-based review, not exhaustive verification of every branch.

- **Critical** means demonstrated silent corruption of verified output, destructive loss of unrelated data or a comparable systemic failure. **High** covers unreliable capture, misleading completion, recovery or shutdown risks blocking qualification. **Medium** covers bounded failures, misleading evidence or material unresolved engineering risks. **Low** covers narrower reporting and maintenance issues.
- **Observed** identifies a local reproduction. **Review** identifies a code path or coverage gap. **Unresolved** identifies evidence without a proven cause. Line references use the baseline. Paths starting with `multimedia/` are relative to `src/services/`.
- The lab used Debian 13 x86-64, AMD EPYC 9V74 VM, five visible logical CPUs with a four-core quota, 32 GiB cgroup memory limit, overlay storage, Qt 6.8.2 offscreen software rendering, GStreamer 1.26.2, GCC 14.2, CMake 3.31.6, Ninja 1.12.1, LLVM 19.1.7 and FFmpeg 7.1.5. Recordings use explicitly requested VP8/WebM. All media were locally generated. The fixture and fault programs used disposable directories.
- The first Release suite, fault probes, compilation, analysis and long run overlapped. The repeat suite overlapped sanitizer tests and short cycle checks. The repeat long run overlapped one static analyzer process and portions of the UI and allocator trials, without the main compilation load. Neither is a controlled throughput comparison. The failures are retained. No precise cause follows from co-occurrence. Probe notifications count recorder signals. The UI benchmark waits through successful library indexing. These boundaries differ.

## Critical

No Critical defect was confirmed in these experiments. In particular, none of the forced write, seal or directory sync failures produced a save notification. Race and durability risks remain open.

## High

### H1 · Truncated input can finish normally and publish a shorter capture — observed twice

**Evidence.** In `faults.jsonl` and `faults-repeat.jsonl`, the full four-second, 640 × 360, 30 fps VP8 control delivered 120 frames. Cutting the file to half its byte length before opening delivered 62, ended normally, exited 0, and produced one Saved notification for 61 accepted frames (about 2.03 s). Changing the same fixture while open produced an interruption, Incomplete and zero notifications. The saved prefix passed output validation. The missing signal concerns **source completeness**, not proof of a malformed output.

**Cause.** `multimedia/backends/gstreamer/Pipeline.cpp:169–203,244–265` treats file EOS without an error as normal. `multimedia/sources/LocalSource.cpp` checks signature and revision since open. Neither checks a declared extent against actual end. `multimedia/sessions/Session.cpp:226–239` consequently requests a normal drain. `ValidateWebm.cpp` verifies only accepted output frames.

**Correction and regression.** Check reliable container extents and segment timing on natural EOS. Surface truncated or unknown completeness explicitly. Preserve the distinction between early user Stop and unexpectedly short playback. Do not infer loss solely from frame rate or duration rounding. Exercise intact, head/mid/tail cuts, seek, unknown duration, variable timestamps, extra audio, explicit stop and in-place modification for each supported container. Require no unqualified completion on known loss.

### H2 · Recording can stop well before the requested interval under contention — observed

**Evidence.** `extended.json` ran 300.59 s with a planned 120 s capture. The writer stopped after 1,305 accepted frames (43.5 s), reported writer-overloaded, left one partial, no publication and exit 1. Peak private raw storage was 33,177,600 bytes. Preview received 9,001 frames, delivered 8,997, replaced four and made 8,984 textures. Peak sampled RSS was 113.51 MiB. CPU averaged 14.86% of one core over the whole run, including most of the interval without encoding. In the first Release suite, `RecordingTest.cpp:143` failed after nine frames with the same error and a lower 11,059,200-byte high water mark. The first post-kill restart also overloaded after 24 frames. The subsequent successful restart series does not support blaming the orphan itself. Subsequent captures succeeded.

**Cause.** `multimedia/recording/Attempt.cpp:40–51,61–108,145–166` and `multimedia/backends/gstreamer/WebmWriter.cpp:160–194` combine full slot budget, queue age, push deadline and other conditions into one overload outcome. Nine 720p slots exhaust capacity. The exact trip condition cannot be inferred from the peak alone. The bounded fail-closed policy protected the preview and prevented false success.

**Correction and regression.** Keep bounds and quality. Report first trip site, queue age, outstanding slots, demand wait, encode and storage timings at failure. Run graduated CPU and I/O load separately on the same fixtures. Define a sustained supported envelope or reject unsupported combinations before starting. Verify every accepted frame inside the envelope and a timely warning with no save outside it. Include 720p30, 1080p30 and repeated navigation.

### H3 · Crash and post-rename recovery lack a durable outcome — observed plus review

**Evidence.** Killing only the disposable recording child after writes began left a nonempty partial across three relaunches. No automatic promotion occurred. The linker-injected directory sync failure in `fs.jsonl` left a final-name WebM decoding to 45 frames. The recorder reported publication-failed, Incomplete, zero published bytes and zero notifications. This is appropriate uncertainty. The control saved 45 frames with one notification. A file sync error left only a partial.

**Cause.** `multimedia/recording/LocalOutput.cpp:120–150,217–259` counts leftovers and renames before syncing the directory. The rename cannot be undone safely by assuming ownership after an error. `src/services/media_library/Catalog.cpp:110–186` grants ownership through publication and discovers other files without ownership. `Files.cpp:17–24,93–110` excludes partial and removal staging names. The index and filesystem have no durable shared recovery step. A crash between validated publication and indexing or during staged deletion is another review risk. The probe used for the kill test has no SQLite subscriber. The actual catalog restart test covers normal publication.

**Correction and regression.** Design a bounded persistent recovery record for recording ID, folder identity, revision and last durable step. Reconcile asynchronously on startup. Expose unresolved files for inspection. Never infer ownership from a filename or automatically delete uncertain data. Inject failure before and after file sync, rename, directory sync, indexing and staged removal. Kill and restart at each boundary, repeat recovery twice and verify idempotence, unrelated hashes, catalog integrity, quota and one notification at most. Seek approval for persistence changes.

### H4 · Whole-file verification exceeds the Stop budget — observed

**Evidence.** The 120 s Live View capture in `ui120.json` produced one 90,542,427-byte VP8 file with 3,603 independently decoded frames and one library notification. Stop to notification took **10.163 s**. The capture succeeded, the timing script exited 1. Three independent demux-only reads had a median 0.064 s versus 9.947 s with VP8 decode on the same file. This is strong evidence of the main cost, not an in-process timing breakdown. The [previous 120-second run](../benchmarks/results/m11-linux/README.md#sustained-operation-and-publication) measured 9.441 s. The [P10 target](PERFORMANCE_BUDGET.md) is p95 ≤ 2 s and maximum ≤ 3 s to verified publication. The UI measurement additionally includes indexing and dispatch. The independent recorder overdue flag measures post-stop work before the library reply. Stop-to-index timing is distinct from process close-to-exit.

**Cause.** `multimedia/recording/Attempt.cpp:165–190` seals then verifies before publication. `multimedia/backends/gstreamer/ValidateWebm.cpp:37–66` decodes every frame with a separate three-second wait per pull. There is no single elapsed validation budget. `Recorder.cpp` retains the attempt until completion. `src/app/main.cpp:112–122` waits for pending owners. This keeps work asynchronous, but a healthy close can still wait on the full verification. Timeouts do not cancel a blocked kernel call.

**Correction and regression.** Instrument drain, file sync, reopen, index check, decode, directory sync and SQLite separately. Evaluate a faster verified reader or explicit duration limits against the approved quality and completeness contract. Retain full validation and the overdue indication until a replacement is approved. Test 30 s, 120 s, maximum frame count, slow storage, stalled verification and close during each phase. Measure actual close separately. Never detach an owner to pass a deadline.

## Medium

### M1 · Concurrency evidence is unresolved, especially on exceptional teardown

**Evidence.** GCC ThreadSanitizer stopped in GLib queue handling during the recording test. A non-halting repeat emitted 45 warnings and the test overloaded. A minimal independent GStreamer program without application code emitted nine warnings, including the same GLib queue site. Reports include `multimedia/backends/gstreamer/Pipeline.cpp:173` reading a bus message and the wrapped frame destructor via `RecordingPorts.h`. The system GStreamer, GLib and Qt libraries were not TSan-instrumented. These counts are neither confirmed application races nor a clean result.

**Review risk.** Preview uses retained callback state. `multimedia/backends/gstreamer/WebmWriter.cpp:79–90,122–155` passes raw writer pointers to appsrc, a pad probe and the bus. Release clears objects even if transition to NULL fails. `multimedia/recording/Attempt.cpp` then destroys writer and output. This relies on native callbacks having quiesced even on teardown failure. No use-after-free was demonstrated. A blocking native transition or storage operation can delay settlement indefinitely. No deadlock was reproduced.

**Correction and regression.** Reproduce with instrumented libraries plus an instrumented fake producer and sink. Prove callback quiescence on failed NULL or retain callback state and storage independently until the last callback retires. Test delayed pad callback, failed NULL, close, failed display and immediate retry. Require no late access, double release or unsafe reuse. Avoid blanket sanitizer suppressions.

### M2 · The shell benchmark can accept incomplete evidence — observed in a controlled predicate test

**Evidence.** `oracle.log` modified copies of a successful M12 tour in memory. Independently replacing 183 decoded frames with one, setting one partial, changing 12 steps to zero or setting 25,000 ms to library still returned true from `benchmarks/scripts/suite.py:119–144`. This demonstrates a weak external check, not a damaged historical recording. `benchmarks/ShellBench.cpp:145–160,191–213` checks navigation in process and allows 30 seconds to settle. The dedicated finalization script separately applies 3 s.

**Correction and regression.** Export expected accepted frame count, check all independent decode errors and exact count, check leftovers, expected steps and final page. Return distinct integrity, workload and timing verdicts. Add one negative case per mutation in `benchmarks/scripts/test_benchmarks.py`. Keep the original evidence unchanged.

### M3 · Library indexing failure can hide a successful recording from event history — review

**Evidence and cause.** `src/app/EventJournal.cpp:84–94` logs RecordingSaved from `LibraryModel::published`. `src/presentation/LibraryModel.cpp:91–99` emits this only on a successful index reply. `src/app/live/LibraryController.cpp:104–111,173–181` can reject a queued index request or receive an error after the recorder has published a valid file. The live UI distinguishes this condition. The journal can show a start without a saved event or index error. Very short Active phases can also pass between recorder snapshots.

**Correction and regression.** Observe recorder publication and catalog result separately at the composition root. Associate them with an opaque attempt key without persisting paths. Force SQLite failure after successful rename, then retry indexing. Expect one file-saved event and a distinct indexing outcome, including after restart. Exercise an attempt shorter than one progress tick.

### M4 · Export confirmation has weaker durability than recording publication — review

**Evidence and cause.** `src/services/media_library/Files.cpp:124–146` checks file sync, size and input revision, then renames with no replacement. It does not sync the destination directory before `Library.cpp` reports export success. Power loss may lose the new directory entry. The original remains intact. No power-loss experiment was performed.

**Correction and regression.** Check final identity, close errors and parent directory sync on qualifying volumes. Report uncertain completion if necessary. Inject file and directory sync failures, remove the device during export and retry against an existing target. Never replace or delete an unrelated destination.

### M5 · Memory rises after repeated session teardown — observed, attribution open

**Evidence.** `cycles.csv` records 100 source opens, recordings and releases in one Release process without a window. Stops alternate between explicit recorder stop followed by source stop and graceful session stop. All 100 saved with 100 signals and 100 final files. Each attempt uses the internal readback verifier. RSS at 30 ms after settlement rose from 26,448 KiB at cycle 1 to 134,288 at 10 and 143,536 at 100. The FD snapshot includes its own directory enumeration. All 100 cycles also saved in a separate process with `MALLOC_ARENA_MAX=2`. Median settled RSS in the final 20 cycles was 143,536 KiB with defaults and 94,804 KiB with two arenas. Each sample showed seven threads and six descriptors in both series. The comparison suggests allocator sensitivity. These short visits to idle in a harness without a window do not establish a safe production setting.

**Suspected cause and regression.** A warm allocator or native pools may retain memory after repeated QThread creation in `multimedia/recording/Recorder.cpp:58–76`, frame copy in `Attempt.cpp:87` or graph turnover in `WebmWriter.cpp`. No linear leak was demonstrated. Track live allocations, outstanding leases, FD and thread counts after comparable idle periods and through the [eight-hour gate](../PERFORMANCE_BUDGET.md#embedded-gates). Profile before changing thread reuse or allocator policy.

## Low

| Finding and evidence | Correction and regression |
|---|---|
| **L1 · Storage limit reported as access failure.** In `edge.jsonl`, 9,999 empty regular files allowed a recording. At 10,000 files the next attempt reported storage-access. `multimedia/recording/LocalOutput.cpp:120–173` bounds enumeration including dot entries and maps exhaustion to Access. The writable directory was unchanged apart from the saved file. | Keep the limit and expose a distinct directory-capacity reason. Test 9,999, 10,000 and 10,001 entries including partials and non-media files, then free a slot and retry. |
| **L2 · Shell smoke success can be mistaken for video success.** `edge.jsonl` shows `gcs --smoke-test --video-file <absent>` returns 0. `src/app/main.cpp:143–203` waits for a window swap and optional telemetry. This is consistent with its narrow shell purpose. | Add an explicit media smoke gate requiring a valid frame from the selected session, a texture and clean settlement. Test missing file, malformed file, missing plugin and valid local clip. Preserve shell-only testing. |
| **L3 · Two versions of library status.** `docs/RECORDING_ARCHITECTURE.md` implemented path step 6 describes the subscriber as future work, while its M09 section, `LibraryController.cpp` and `Catalog.cpp` implement SQLite indexing. | Reconcile the description of current publication and deferred crash recovery. Review the sequence against the publication-and-restart integration test. |

## Architecture and coverage assessment

| Area | Evidence and limits |
|---|---|
| Dependencies | CMake direct-link checks and a clean Qt-free core build support the domain’s independence from Qt. Application and simulation depend on contracts and domain. Presentation consumes contracts and public Qt types. The live composition target wires video, library and diagnostics. No native GStreamer imports in presentation or QML were found. The CMake check covers named direct project links. Indirect includes still require review. Preserve this structure. |
| Preview and recording | `Session.cpp` uses per-open inboxes, queued GUI delivery, stop tokens and a separate worker pool in LiveController. A single producer taps capture before latest-frame replacement. Recorder settlement is part of Session activity. `Surface.cpp` owns textures on the scene graph. Source replacement is refused during capture. Tests cover display loss, retries, source replacement, live EOS, navigation, graceful shutdown and locked storage. Normal lifetime checks passed on the repeat. See M1 for failure paths. |
| Responsiveness | No synchronous disk write, decode loop or explicit wait on the GUI in the normal recording path was identified. Watcher results are consumed on completion. GUI work still includes up to 2,000 history projections in `HistoryModel.cpp`, timing sort, image handoff and QML layout. In the second normal-scale Live UI test, 20 recording grid clicks measured 17.126 ms p95, 96.968 ms maximum to the next Qt swap. This is a short response proxy, not physical display or touch latency. Accelerated render-thread behavior remains untested. |
| Resource bounds | Preview inbox one, private raw slots at most 32 or 32 MiB, capture timeline 18,000 timestamps, media index 10,000 rows, event history 256 with 512 pending, diagnostic series 2,048 observations over 60 s and 60 snapshots. These bounds exclude codec internals, native threads, OS cache and graphics. User-exported reports accumulate independently. The 16 GiB recording quota counts abandoned partials. |
| Diagnostics | `Measurements.cpp` uses monotonic timing and nearest rank. `Report.cpp` separates inbox replacements, negotiated rates, unknown decoder drops, swap estimates and process writes. Hidden time between visible endpoints can lower estimated FPS. Missed hooks can stretch intervals. Exclude affected intervals from qualification. Do not interpret thread CPU samples as GPU use, swap callbacks as scanout or recorder signals as verified library commits. See M2 and M3. |
| Compatibility | Qt 6.8 is required. Media adds Qt SQL with SQLite and GStreamer 1.22+ development modules plus runtime factories. Check versions and the precise WebM index layout on each deployment. This Linux host reported zero hardware decoder factories. Raw test pattern and fixed software decoder paths provide no hardware acceleration evidence. No camera or DRM device was present. Linux FD, flock, renameat2, V4L2 and filesystem allowlists restrict portability. A Windows base-shell build cannot qualify multimedia. ARM64, Windows, physical touch, removable storage, battery, thermal load and hosted CI were not exercised. |
| CI | `.github/workflows/build.yml` separates base sanitizer and Linux Release media jobs. Add instrumented media coverage, retained first-failure logs, clean and stressed suites, and sustained tests on dedicated hardware. Never convert a failed first trial to an unconditional pass on retry. |

## Test ledger

| Run | Outcome |
|---|---|
| Fresh Qt-free Debug libraries, base Debug, Linux media Release, media Debug with ASan and UBSan | Built with project compiler warnings. Existing Qt build trees reconfigured incrementally. |
| Base Debug CTest | 17/17 passed in 10.13 s. |
| Release media CTest | Initial 27/28 in 59.96 s. Only media.recording failed (H2). Repeat 28/28 in 58.36 s. |
| Address, leak and undefined-behavior checks | Media Debug 28/28 passed in 68.53 s. No sanitizer finding in this run. Dependencies are prebuilt. This does not clear M1. |
| ThreadSanitizer | Targeted repeatedAndNavigation run and independent control exited 66. See M1. |
| Static and benchmark checks | Clang-Tidy 19 processed all 70 tracked C++ sources under the project configuration without an emitted project diagnostic. Non-user diagnostics were filtered. Qt QML lint passed with zero permitted warnings. Clang-Format dry run passed across 122 files. Five Python benchmark tests passed. |
| Interrupted sources | Live test-pattern EOS, shutdown and interruption tests passed. On-disk truncation during playback produced source-interrupted with zero notifications twice. Pre-truncation failed to warn twice (H1). |
| Invalid data | Header plus garbage rejected with decode-failed and no frames. Tests cover malformed CSV, out-of-range requests, unsupported formats, corrupt index and invalid layout. Media remain restricted to trusted local inputs. |
| Write and space failures | Read-only directory, 16 GiB sparse quota placeholder, one available block via wrapped fstatvfs, a child-only RLIMIT_FSIZE reduction after writing began, and wrapped file and directory fsync errors. All prevented save notifications. The RLIMIT test ignores SIGXFSZ to exercise the error-return path. No real disk was filled. Slow storage, truncated output, collision and grant refusal tests passed. |
| Recovery | Two shell launches returned 0. Normal publication and database restart tests passed. After forced recorder termination, two of three first-series restarts and all three lighter-series restarts saved. Each of the five outputs independently decoded to 63 frames. The orphan remained. |
| Repetition | 100 short in-process cycles in `cycles.csv`. A separate allocator sensitivity check is described under M5. No physical device was disconnected. |
| Sustained run | Initial five-minute trial failed (H2). The lighter repeat in `extended-repeat.json` also failed the gate. It ran 300.16 s, received 9,001, delivered 8,995 and replaced six previews. The recorder marked Saved **and overdue**, resulting in probe exit 1. FFprobe confirmed all 3,603 accepted frames, 1280 × 720 VP8 and 90,562,488 bytes. One publication, no partials, 95.04 MiB peak sampled RSS and 32.05% of one core averaged across the whole trial. This distinguishes a timing failure from corrupted output. See H4 for the UI measurement. |

## Remediation order

1. **Before trusting another pass/fail report**, retain raw trial results, harden the M2 checks and split recording overload causes. Add H1 truncated fixtures now. Do not relax the writer limits or validation.
2. **Before relying on recorded history**, address H1 and H3. Review the recovery design and terminal outcomes first. Keep uncertain artifacts quarantined and separate recording from catalog events (M3). Apply equivalent durability rules to exports (M4).
3. **Before sustained use**, resolve the H2 operating envelope and H4 verification cost with separately timed stages. Characterize M5. Investigate M1 using instrumented dependencies, a controlled blocked sink and test-only failed shutdown. Treat every confirmed ownership violation as a release blocker.
4. **Before platform qualification**, rerun the full matrix with the low-severity reporting corrections. Run repeated process-loss tests at each persistence boundary, 100 transitions with lease accounting, 60-minute captures using supported segment limits, and the eight-hour soak on target hardware. Verify physical input, thermal stability, display presentation and removable storage. Keep the existing [performance gates](PERFORMANCE_BUDGET.md) open until those measurements exist.

## Reproduction

Use the [build guide](../BUILD_GUIDE.md) and [benchmark instructions](../benchmarks/README.md). Use an empty writable evidence directory as `$T`, preserve failed runs and keep user data separate. The evidence archive includes additional Linux harnesses with a run guide. No deployment dependency was added.

```sh
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
export XDG_CONFIG_HOME="$T/config" XDG_DATA_HOME="$T/data" GST_REGISTRY="$T/registry.bin"
cmake -S . -B "$T/core" -G Ninja -DGCS_CORE_ONLY=ON -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build "$T/core" -j1
cmake --preset debug
cmake --build --preset debug --parallel 1
ctest --preset debug --output-junit "$T/debug.xml"
cmake --preset media
cmake --build --preset media --parallel 3
cmake --build build/media --target check-qml
cmake --build build/media --target gcs_bench_ui -j2
ctest --preset media -V --output-junit "$T/media.xml"
cmake --preset sanitize -B build/media-asan -DGCS_MEDIA_GSTREAMER=ON
cmake --build build/media-asan --parallel 2
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  ctest --test-dir build/media-asan --output-on-failure --output-junit "$T/asan.xml"
git ls-files '*.cpp' '*.h' | xargs clang-format-19 --dry-run --Werror
git ls-files '*.cpp' | xargs -n 4 -P 1 clang-tidy-19 -p build/media
python3 -B benchmarks/scripts/test_benchmarks.py
python3 benchmarks/scripts/long_run.py build/media/bin/gcs_media_probe "$T/extended.json"
python3 benchmarks/scripts/finalization.py build/media "$T/ui120.json" --seconds 120
```

Execute each command separately so a failed test cannot prevent evidence collection. The benchmark scripts create their outputs exclusively. Choose fresh filenames for repeats. Run qualification measurements separately from compilation and fault injection.
