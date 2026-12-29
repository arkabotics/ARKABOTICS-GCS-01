# Verification strategy

## M17

Run media.lifecycle, media.integration, both Live UI scales and media.rtsp. The Linux loopback fixture exercises the shipping executable and engineering probe in separate processes. Require an actual texture, generation-safe retries, independent decoding, explicit incomplete capture on loss, and rejection of invalid configurations and missing plugins. See [method and results](docs/M17_VERIFICATION.md). Use disposable paths and run performance trials separately from compilers and sanitizers.

## M16 fault and identity checks

Run flight.session on both desktop configurations. Exercise media.integration with the generated WebM and fast-start MP4 clips, length cuts, malformed header, early EOS and a finite producer. Exercise media.recording with stalled and failed storage, cancellation, duplicate Stop, uncertain rename, delayed observation, real multi-group readback and mismatched timelines. Exercise media.library with two restarts and a blocked database. Repeat the [16.1 fault harnesses](docs/M16_BASELINE_AUDIT.md), independently count output frames, and check child exit codes and artifact hashes. Run timing-sensitive checks separately from builds. [Validation evidence](docs/MILESTONE_16_VALIDATION_REPORT.md) separates expected fault exits from healthy runs and unresolved gates.

The [desktop qualification matrix](PLATFORM_COMPATIBILITY.md) requires preview geometry at four sizes and fractional scaling, keyboard navigation, mouse and touch, rejected launch combinations, desktop multimedia sessions, restart, independent recording and clean package tests. Run both native Linux presets serially on a quiet host. Record overloads even if a rerun passes.

[Package checks](docs/release/DISTRIBUTION.md) cover the exact extracted binaries, metadata, target architecture, version and startup errors. Keep emulator results separate from physical target, input, latency and performance evidence.

**M15 · [Release checks](docs/release/VERIFICATION.md).** The Linux base now has 19 tests, including a version check. The optional media configuration runs 33 in total. Validate the extracted runtime separately and compare the demo recording against an independent FFprobe decode. Treat a deadline miss as a failure even when the file decodes.

**M12 · Workspace and regression checks.** Run the seventeen base checks and eleven additional checks in the optional Linux build with the [build guide](BUILD_GUIDE.md). The [product requirements](PRODUCT_REQUIREMENTS.md) and [architecture](ARCHITECTURE.md) define the full acceptance plan.

## Supporting workspaces

`workspace.integration` checks projection, bounds and gaps, reverse seeks, page selection, local pointer and keyboard cleanup, touch, journal filtering, rollover, restart, unavailable storage and real QML navigation. `shell.quick` and `shell.scaled` exercise page activation by mouse and simulated touch. `settings.integration` covers About. The two live UI tests visit all supporting pages while recording, check continued delivery and persistent Stop access, return to the original surface and play the verified file. Use the [M12 benchmark](benchmarks/results/m12-linux/README.md) for resource comparisons.

## Performance checks

Use the [Linux benchmark protocol](benchmarks/README.md) independently of CTest. Run `python3 benchmarks/scripts/test_benchmarks.py` to check failure retention, resource bounds, trace attribution, units and evidence requirements. Keep the real device, synthetic pattern and file columns separate. Compare the same profile and renderer in alternating order, without compilers, tracers or other tests competing with an uninstrumented run. Retain per-trial evidence and investigate every overdue finalization even when decoding succeeds.

In `media.live_ui` and its scaled variant, check that Engineering preserves timing and resource objects while readings change, refreshes arrival rate, replaces the right fields on tab changes and clears the prior rate on a new run. Verify the steady-state creation count separately with QML Profiler. Compare identical sample counts and keep the trace warm-up cut fixed.

## Local video checks

The [harness guide](docs/MEDIA_FOUNDATION.md) covers required SDKs and commands. Run the full media build on Linux and the base suite without SDKs. Keep the video fixtures out of deployed assets.

| CTest entry | Verification |
| --- | --- |
| `media.lifecycle` | Backend-free source admission, invalid identifiers, missing versus zero PTS, opening, starvation, recovery, lost device, timeout, format change, latched cause and overdue retirement. Storage threshold boundaries, rate validation and geometry. |
| `media.webm.fixture` and `media.mp4.fixture` | Create one-second video-only testsrc2 fixtures with FFmpeg in the build tree. Generation errors fail the fixture setup. |
| `media.integration` | Real source negotiation, dimensions, frame counts, retained pixels after release, ten live-to-file switches, cancellation before open, missing and corrupt files, interrupted live EOS, retry and rendered color bars with letterboxing. A test producer submits 64 frames before GUI dispatch. Assert one delivered image, 63 replacements, cancellation on owner destruction and no stale callback. Where OpenH264 is absent, assert the missing-plugin error and leave playback unqualified. |
| `media.diagnostics` | [Deterministic tests](tests/multimedia/DiagnosticsTest.cpp) for nearest rank, expiration, wrap, counter resets, zero versus unavailable, coalesced inputs, swap correlation, overflow and atomic report success and failure. |
| `media.frame` | Verify pointer identity for a controlled contiguous raw sample and exactly one release after the final alias. Reject a short buffer, corrupt flag and fragmented storage. Verify private writer copies and the release of their raw credits after ownership moves. |
| `media.live` and `media.inventory` | Smoke the live window through stop and exercise worker-side discovery without opening a camera. |
| `media.recording` | Live source, three consecutive attempts with real re-decode and replay, detach and restore, display failure, duplicate requests and source switch refusal. Verify graceful stop, premature EOS, early cancellation, unsupported profile, retry, storage access, quota, writer lock and no-clobber publication. Inject a stalled sink, space denial, write, sync and publication faults and actual truncation. Check preview progress and zero false notifications. |
| `media.library` | [Catalog and storage](tests/multimedia/LibraryTest.cpp) with 10,000 entries, overflow rollback, sorted and filtered pages, real WebM metadata, cache eviction, protected files, denied access, export collision, writer lock, corrupt index, restart and replaced recordings. |
| `media.live_ui` | Exercise Engineering start, manual and timed collection, H.264 decoder identification, failure recovery, recording during navigation, stop, restart, export and shutdown. Compare instrumented versus uninstrumented delivery. Run the native window, pattern and writer. Check displayed format, aspect-fit grid, mouse and touch, fullscreen restore, consent and cancel, storage creation, shutdown, settings and telemetry navigation during capture, reduced controls, stop, verified playback, missing file recovery and removed directory. Verify seeking forward and back, session restart, live publication, search, sorting, export, cancel, confirmation and playback deletion guard. Measure [interaction during preview and recording](docs/PERFORMANCE_BUDGET.md#m08-live-view). |
| `media.live_ui_scaled` | Repeat the window suite at 150% Qt scaling. Check surface sizes and hit targets after layout at 960 × 540 through 1920 × 1080 logical pixels. |

The [integrated window test](tests/multimedia/LiveUiTest.cpp) uses Qt input synthesis and a real software scene graph. Unexpected Qt warnings fail the case. Physical touch, display and compositor timing remain open. Run as an unprivileged user to exercise Linux directory mode denial. A separate disallowed-volume check runs even as root. A sparse file exhausts the logical quota without filling the host disk. The 1 s blocked sink must still allow at least six preview deliveries before unblocking. Hardware unplug, physical ENOSPC, power loss and a hung kernel remain unverified.

Repeat `ctest --test-dir build/media --output-on-failure --repeat until-fail:3 -R '^media[.](integration|frame|lifecycle|recording|library|live_ui|live_ui_scaled)$'`. To inspect the real window set `GCS_VIDEO_CAPTURE` to an absolute PNG path during the integration test. For sanitizer checks configure another Debug directory with `GCS_MEDIA_GSTREAMER`, `GCS_ENABLE_ASAN` and `GCS_ENABLE_UBSAN` enabled, build `video_lifecycle_test video_test video_frame_test recording_test library_test live_ui_test` and run the same filter. CTest includes the two fixture preparations.

The first M07 sanitizer pass under compiler load produced overload in two storage-injection cases before the expected errors reached the worker. Reruns alone succeeded. The writer now signals storage failures directly, independent of the next sample. Run correctness checks separately from heavy builds. In pressure tests preserve the earliest failure and never relax the queue bound to force a save.

The release gate still needs unplug and permission-denied hardware, source mutation and plugin stalls, color reference, native pool limits, real display presentation, repeated attachment and the long [qualification workloads](docs/PERFORMANCE_BUDGET.md#workload-definitions).

## Embedded regression checks

Use [M14 deployment checks](docs/EMBEDDED_LINUX.md) and repeat the [benchmark matrix](benchmarks/README.md#fullscreen-device-runs) twice on the board with separate software and panel results. Offscreen CTest verifies the following structural checks. Real contacts, scanout, hardware use, throughput and thermal stability require target evidence. A matching QPA name alone cannot close these gates.

| CTest entry | Coverage | Pass condition |
| --- | --- | --- |
| `app.fullscreen` | Efficiency override and fullscreen launch | Qt reports FullScreen at the smoke check and the process closes successfully. |
| `media.fullscreen`, `media.startup`, `media.startup_errors` | Probe pattern, generated local file, missing file, malformed file and isolated empty plugin registry | Fullscreen texture and shutdown succeed for valid sources. Each failure exits with the media fault diagnostic. |
| `bootstrap.unit` | Default and explicit profiles, hide and restore | Verify motion and persistence settings. Expose and hide twice per profile. Check `QSGRendererInterface::Software` after exposure on the software runner. Verify actual reclamation separately. |
| `profile.cli` | All five profiles and the legacy alias with the same simulation, unknown and duplicate choices | Healthy processes complete a smoke check. Invalid values return failure and a diagnostic where stderr is available. |
| `performance.unit` | Pure policy, low-resource and unknown hosts, store and GUI-thread coordination | Exercise distinct recommendation reasons, unavailable rendering, draft vs active, schema validation and migration, backup and reset, read-only newer settings, external conflict, restart and bounded refresh. |
| `settings.integration` and `settings.scaled` | Real Qt Quick page, input and navigation at 1× and 1.5× | Check lazy load, preview release and retention, touch-sized controls, Apply, Discard, reset, active simulation continuity, theme and resize without QML warnings. Use a temporary settings file. |
| `shell.quick` and `shell.scaled` | Motion disabled, press, dialog, theme and navigation | Wait for the preview to load. Press feedback changes immediately, dialog entry animation is disabled and modal close and navigation work at both scales. |
| `shell.integration` | Warning binding under repeated updates | Publish 2,400 healthy samples with seed 42. Verify 2,400 revisions and zero notice notifications. Then check priority, masked conditions, changed fault lines and recovery. |

Repeat with `ctest --preset debug --repeat until-fail:5 -R '^(shell[.](quick|scaled|integration)|bootstrap[.]unit|profile[.]cli|performance[.]unit|settings[.](integration|scaled))$'`. Test the real target separately for wakeups, rendering, retention and context restoration.

For an isolated visual inspection, create a directory and run `GCS_CAPTURE_DIR=/absolute/path ctest --preset debug -R '^settings[.]integration$'`. Inspect normal, compact, scaled and Full HD layouts, scrolling and any restart notice. The optional captures include real device readings. Do not publish them without review. Recheck the saved backend in a fresh process without a test-forced renderer. Exercise actual GPUs, touch, screen changes, constrained storage, abrupt shutdown and thermal sensors on packaged targets. M05.2 covers telemetry continuity only. Recording continuity remains an acceptance gate with the first writer.

For each future change use the [device procedure](EMBEDDED_OPTIMIZATION_GUIDE.md#measurement-procedure) and [E01–E11](PERFORMANCE_BUDGET.md#embedded-gates). Evaluate idle, the affected active workload, saturation and release on each applicable profile. Record evidence and explain deviations. Unavailable device checks remain open. Hardware-free CI retains deterministic policy and resource-bound tests.

## Milestone 05 review checks

Validate Markdown, links, diagram rendering, requirement mappings, gate references and the proposed dependency direction. Repeat the base build, CTest and QML lint. Build the Qt-free core independently. For the M05 documentation-only revision, check that no non-document file changed. Record [toolchain observations](docs/MEDIA_COMPATIBILITY.md) separately. T19–T26 and P08–P12 are planned tests. The opt-in suite covers preview. Video recording remains unimplemented. The preferences tests do exercise file writes.

## Milestone 02 executable checks

Run `ctest --preset debug` after a [Debug build](BUILD_GUIDE.md). All three entries use the offscreen platform, the software Qt Quick backend and a 20-second CTest deadline.

| CTest entry | Scope | Required outcome |
| --- | --- | --- |
| `bootstrap.unit` | Qt Test with a real QML engine | Initial properties reach a single hidden window. Destroying the engine releases it. A second root is rejected and the first stays intact. |
| `shell.quick` | Qt Quick Test against the embedded application module | The title follows a changed property. The window shows and closes through Qt. |
| `app.smoke` | Native executable in its own process | A first frame swap triggers a queued close. Missing root, early exit or timeout fails the run. |

## Milestone 03 session checks

| CTest entry | Scope | Required outcome |
| --- | --- | --- |
| `sources.unit` | Domain, deterministic generator, recording reader and CSV v1 | Distinguish zero, missing and invalid values. Clear held input. Compare all 2,400 samples with reverse reads interleaved. Check golden fields, fault windows, cancellation, predecessor selection, malformed data, row and duration limits, and a replacement reader. |
| `session.unit` | Qt-free state machine with explicit monotonic time | Verify pause, resume, replay, illegal commands, stop during load, single-row end, late replies, 500/501 ms freshness, deadlines, interruption and recovery. |
| `session.integration` | Worker, GUI event loop, C++ model and QML root | Check model injection and notifications. A burst of 3,001 seeks settles on 3,000 ms with at most three model updates. Exercise recording recovery, cancellation off the GUI thread, provider exceptions and simulated diagnostics failure. |
| `simulation.smoke` | Executable with normal scenario and seed 42 | Receive a frame and the first observation, then stop and exit successfully. |
| `recording.smoke` | Executable with local `flight.csv` | Open and validate the complete fixture before the first observation. Shut down cleanly. |
| `recording.corrupt` | Executable with local `corrupt.csv` | Exit with code 1 on the duplicate timestamp. Also require the line 4 diagnostic where stderr is available on Linux. |

CI checks the JUnit inventory for all sixteen base names. The two M04 shell entries and three M05.2 entries have 30 s deadlines. The multi-process profile check has a 60 s deadline. The other entries have 20 s deadlines. Source and session unit tests need no GUI. Process and integration tests use software rendering offscreen. Repeat the asynchronous integration test with `ctest --preset debug --repeat until-fail:5 -R '^session[.]integration$'`. The [scenario table and fixtures](docs/SESSION_DATA_FLOW.md#deterministic-scenarios) document reproducible inputs. Hardware, UI and performance gates remain open.

## Milestone 04 shell checks

| CTest entry | Scope | Required outcome |
| --- | --- | --- |
| `shell.quick` | Qt Quick Test using the embedded module at default scale | Exercise six destinations with mouse and synthesized touch. Verify the active Loader, settings fallback, return button, minimum 48 × 48 targets, instrument bounds, expansion, theme, press and disabled states and modal close. Preserve title and lifecycle checks. |
| `shell.scaled` | Repeat the same suite with `QT_SCALE_FACTOR=1.5` | Logical test windows of 960 × 540, 1280 × 720 and 1920 × 1080 keep all primary actions reachable. The middle size exercises the layout for 1920 × 1080 physical pixels at 150% with a baseline device ratio of one. |
| `shell.integration` | Real engine, worker, session model, default simulation factory interface and native pointer clicks | Start, navigate while playing, return to the same source, pause, resize, change theme, resume and stop. Exercise interrupted playback, visible recovery, zero, invalid and stale readings, heading wrap and error line numbering. |

Run the shell suite and optionally capture the real Qt windows on Linux after a Debug build.

```sh
ctest --preset debug -R '^shell[.]' --repeat until-fail:3
mkdir -p build/captures
GCS_CAPTURE_DIR="$PWD/build/captures" ctest --preset debug -R '^shell[.]integration$'
```

Inspect Idle, View, Map, Day, Details and Interrupted frames for legibility, realistic touch spacing and visible status on both backgrounds. Capture is opt-in and takes place inside the test harness. It adds work and can change the sample shown. Check actual Windows and Linux panels independently with physical inputs. Screen captures and simulated gestures cannot establish physical touch latency or target size.

## Test layers

1. **Domain.** Exercise C++20 value rules, arithmetic, state transitions and invariants using data-driven Qt Test cases without a window. Link Qt Test to the harness only. Use fixed seeds and manually derived golden values. Keep expected results independent from the implementation.
2. **Application.** Inject a controllable monotonic clock, scripted sources, media, store and platform adapters through the same contracts as production. Advance time explicitly. Enumerate legal transitions and reject invalid ones without changing state. Force duplicate and out-of-order callbacks and verify that every accepted operation settles once.
3. **Adapter contracts.** Run shared behavior tests against a fake and its real adapter. Use temporary local files and a fresh per-test storage directory. Verify SQLite reopen and migration on disk, each candidate engine with an approved marked clip and platform behavior on each OS. Check both admission and completion errors.
4. **Presentation.** Use Qt Quick Test with injected models for workspace bindings, touch, focus, sizing, disabled states and visible error recovery. Use Qt Test signal spies for notification counts and model integrity checks for inserts, resets and paging. Wait for observable conditions with a deadline. Do not use arbitrary sleeps to settle races.
5. **Integrated process.** Launch a packaged build under a supervisor. Exercise the actual composition root, desktop plugins, cancellation, shutdown and restart, entirely offline. Run real touch and media tests on reference equipment. Keep benchmark and resilience workloads separate from small pull-request tests.

## Acceptance traceability

Test IDs identify planned verification groups. The final column is the first milestone that must demonstrate the complete behavior. Earlier slices test their own subset. Desktop acceptance and physical device qualification remain independent gates after the M15 research handoff. T27–T29 begin with M05.1 and require target evidence for closure. M03 and M04 tests cover earlier slices of these behaviors.

| Group | Requirement | Evidence and discriminating cases | Gate |
| --- | --- | --- | --- |
| T01 | FR-01 | Qt Quick workspace traversal by touch and mouse at all display profiles. Switching while playing preserves one source and current state. Failed media never blocks navigation. | M13 |
| T02 | FR-02 | Compare every simulated index for identical seed and version, including after skipped ticks and replay. Verify pause across five seconds of fake elapsed time, end and stop. | Paired review |
| T03 | FR-03 | Golden values, units and source tags in Overview. Compare zero, missing and stale fields including a visible unavailable video surface and a valid clip. | Paired review |
| T04 | FR-04 | Import valid and rejected files, seek boundaries, single-row end, repeat, cancel mid-read, reverse result order and stop while seeking. No partial publication. | Paired review |
| T05 | FR-05 | Exercise a real marked clip and fake delayed backend. Check signed offsets, end before telemetry, unsupported codec, failed seek, old sink callback and reattachment after navigation. | Paired review |
| T06 | FR-06 | Synthetic training sheet with corner and center markers, pan/zoom/recenter, missing coverage, track gaps, backwards seek and eviction. Compare with independent pixel coordinates. | M12 |
| T07 | FR-07 | Inject unavailable CPU readings, source silence, sample gaps, queue pressure and subsequent recovery. Check labels, ages and loss counters independently. | M13 |
| T08 | FR-08 | Synthetic local events plus physical touchscreen check. Exercise simultaneous press and motion, release, focus loss and device removal. Assert no saved keystrokes or output path. | M13 |
| T09 | FR-09 | Query 201 rows, duplicate event timestamps, filtering, old-session selection, concurrent insertion, retention rollover, missing storage, restart and integrity check. | M12 |
| T10 | FR-10 | Read defaults, change, cancel, reject invalid fields, restart, migrate, reset, deny writes, conflict revisions and preserve a newer schema. | M13 |
| T11 | FR-11 | Feed a known distribution of frame intervals, drops and timing gaps. Compare visible counts with injected values. Toggle collection and inspect bounded reports, inactive behavior and automatic sampling. | M10 |
| T12 | FR-12 | Close from every lifecycle and transport state, including blocked store and late decode. Repeat close, verify handles released, check database and reopen. | M14 |
| T13 | NFR-01 | Trace GUI handlers and exercise P01, P02 and P03. Investigate backend calls, file access and queued waits on the GUI thread. | M14 |
| T14 | NFR-02 | Drive every capacity to limit and one beyond. Stall each consumer. Inspect maximum pending work, counters, disk footprint, release and P04 plus P11. | M14 |
| T15 | NFR-03 | Run deterministic fixtures, P05–P12. Check crashes, timed-out requests, lost progress, leaked resources and corruption separately. | M14 |
| T16 | NFR-04 | Disable networking, monitor attempted connections, reject URL and remote-reference fixtures, inspect logs, settings, crash evidence and SQLite for injected sensitive markers. | M14 |
| T17 | NFR-05 | Check each primary touch target, scale, truncation, single-finger alternatives, error wording and non-color status cue. Confirm physical usability on the selected display. | M14 |
| T18 | NFR-06 | Clean Windows and Linux builds, dependency and include audit, headless domain tests, packaged desktop smoke and substitute-adapter contract tests. | M14 |
| T19 | FR-13 | Negotiate one supported raw and one encoded offer where claimed. Reject size overflow, invalid strides, time-base errors, unsupported memory and late epochs. Confirm one release per admitted lease and no telemetry requirement. | M08 |
| T20 | FR-14 | Use marked frames, color charts, aspect, rotation, reordered PTS, stale surface, stall and generation changes. Verify P08 and P09 on real outputs. | M08 |
| T21 | FR-15 | Race start and stop near the independent frame, navigate, detach, change theme and pause telemetry. Decode saved bytes independently, compare every accepted marker and run P10. | M14 |
| T22 | FR-16 | Inject quota boundaries, lying free-space probes, failed exclusive creation, collisions, slow writes, device replacement, short write, flush and rename failures. Check P11 and hashes of prior files. | M14 |
| T23 | FR-17 | Verify a 10,000-entry bounded index, visible-page thumbnails, seeking, restart, export and guarded deletion. Repeat interrupted publication and volume recovery before desktop and embedded qualification. | M09 |
| T24 | FR-18 | Induce a known loss at each stage and simultaneous notices. Verify independent counters, source labels, redaction, unavailable metrics, notification rates and persistent Stop. | M13 |
| T25 | FR-19 | Exercise every lifecycle pair reachable during suspend and close. Test delayed release, duplicate end, stuck calls and interrupted publication under supervision. Check P12 and no obsolete state. | M14 |
| T26 | FR-20 | Configure without either SDK. In a packaged media build remove one required runtime component in a disposable deployment. Verify explicit unavailability, shell navigation and existing telemetry suite. | M08 |
| T27 | NFR-07 | Compare idle and sustained active power, thread count, CPU, GPU, RSS, clocks and temperature. Verify E01–E03, E10–E11, unavailable sensors and release after 100 cycles. | Device qualification |
| T28 | NFR-08 | Run identical inputs and actions in every profile. Check visible state, fidelity, errors, hidden resources, E05–E09 and actual backend evidence. Reject unsupported combinations explicitly. | Device qualification |
| T29 | NFR-09 | On a clean image measure E04 and E09, check package contents, rotate logs at capacity and simulate full, removed and replaced external storage during recording and publication. | Device qualification |

## Planned media verification

1. **Deterministic contract harness.** Inject independent clocks, finite buffer pools with lease counters and a producer that emits discontinuities, malformed units, duplicate callbacks and delayed cancellation. Check 499/500 ms stale and 4,999/5,000 ms failure boundaries, reordered PTS with valid DTS, callback revocation and one final result per accepted ID. At capacity verify stop remains admitted.
2. **Engine and rendering comparison.** Use the same licensed generators, marked clips and expected sequences for each [candidate](docs/MEDIA_COMPATIBILITY.md). Drive the actual surface, change context and verify that late deliveries release exactly once. Keep frame IDs out of QML. Count native and application buffer ownership. Compare matched preview and capture workloads using [P08–P12](docs/PERFORMANCE_BUDGET.md).
3. **Writer and recovery.** A fake filesystem controls free bytes, permissions, changed identity and failure at every write, sync, close, publish and catalog boundary. At C + R bytes of headroom refuse admission. At one byte more allow it if all other checks pass. On a disposable real volume kill a supervised process before and after publication and catalog commit, restart twice, compare prior hashes and check SQL integrity. Do not fill the host disk.
4. **Touch and lifecycle.** Inject typed models for isolated Qt Quick tests. Repeat on real adapters with a packaged build. Check both themes and scale profiles, incomplete pages, visibility of Stop during simultaneous faults, focus, navigation, suspend and close while arming or draining. Observe the GUI heartbeat and use an external deadline for hung workers.
5. **CI evolution.** Retain base builds without media packages. Add separate explicitly enabled jobs with a known plugin manifest, nested-file analysis, transitive include checks, new test names and independent JUnit inventories. A required adapter missing in its job is a failed setup. Record hardware tests on named equipment outside hosted CI.

## High-value fixture checks

- **Selection.** For rows at 0, 1,000, 1,050 and 2,100 ms, a seek to 1,025 returns the 1,000 ms observation. At 1,550 the 1,050 row is still fresh. At 1,551 it is stale. Freeze at 1,550 for 5 s and verify it stays fresh. A missing field at 2,100 stays missing.
- **Ingestion.** Include an empty file, BOM policy, malformed UTF-8, unknown header, half a position, NaN, infinity, decreasing and repeated timestamps, overflow, an overlong line, size changes during read and a decompression-size violation. Assert the first actionable error, no stale session and a successful subsequent load.
- **Race.** Issue seeks to 8 s and 3 s, deliver the earlier source result and frame last, then close the view and stop. Assert the 3 s observation remains authoritative until stop. Count superseded operations. Verify no callback survives its owner. Exercise an untagged callback on an obsolete media binding.
- **Projection.** For a 101 × 101 grid spanning longitude 10…20 and latitude 0…10, map (latitude 5, longitude 15) to (50, 50) and (10, 10) to (0, 0). Verify no segment crosses a gap and no point lies in the future after seeking.
- **Media.** With a +2 s offset, require an empty video view at 1 s and a 3 s marked frame at session time 5 s. With −2 s, the expected clip time at 5 s is 7 s. Remove frame timestamps and check for an explicit unknown synchronization state.
- **Backpressure.** Pause the consumer, flood with revisions, issue stop at capacity and resume consumption. Verify one latest value, bounded wakeups, counted losses, no unpublished operation left waiting and cancellation still admitted. Simulate disk-full errors without filling the host disk.
- **Recovery.** Interrupt a write before replacement and a transaction before commit using a controlled failure point in a temporary profile. The previous settings must reopen and SQLite integrity checks must pass. Test a blocked backend under an external timeout so a deadlock fails the run.

## CI and release evidence

- The [desktop workflow](.github/workflows/build.yml) targets Windows and Linux with Qt 6.8.2. Configure and build with CMake and Ninja, then run CTest with `--output-on-failure --no-tests=error`. Check the expected test inventory for each job. Zero selected tests, timeouts and missing required platform plugins fail the job.
- Check Clang-Format, Clang-Tidy, QML lint, allowed target edges, private includes and a standalone domain build. Add sanitizer runs on supported Linux toolchains for memory and thread ownership. Record third-party findings separately. Never use an instrumented build for performance qualification.
- Use headless software rendering for deterministic binding tests. Real device, codec, graphics, touch, packaging and [performance gates](PERFORMANCE_BUDGET.md) require named hardware runs. Report unavailable jobs as unverified. Never silently replace a required real adapter with a fake.
- Each [milestone](DEVELOPMENT_PLAN.md) supplies a test inventory, executed commands, revision, environment, fixtures and results split into passed, failed, expected failures, skipped and unrun. Attach failure reproductions and actual measurements. Protect user data in logs and preserve fixture licensing records.
- For documentation-only changes check Markdown structure, links and anchors, Mermaid rendering, requirement-to-test mappings and consistency of thresholds. Indicate when an application build was not run.

## Engineering report reproduction

The optional longer capture below repeats MP4 playback, tab navigation, recording, stop and export. Use a trusted local baseline H.264 clip at least 40 s long. A reproducible fixture can be made from the project illustration. Use a fresh output directory because the test refuses to overwrite an existing report copy.

```sh
work=$(mktemp -d)
ffmpeg -v error -loop 1 -i src/shell/assets/AlpineLake.png -t 45 -an \
  -vf scale=1280:720 -r 30 -c:v libx264 -profile:v baseline -pix_fmt yuv420p \
  -movflags +faststart "$work/local.mp4"
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software GCS_LIVE_FIXTURE="$work/local.mp4" \
  GCS_LIVE_CAPTURE="$work" GCS_DIAGNOSTIC_REPORT="$work/run.json" \
  build/media/tests/multimedia/live_ui_test engineeringPlayback
```

Check the exported session ID, negotiated geometry, sample order, nonnegative intervals, unavailable counters, recorded timeline and the Saved event. Compare with a test pattern and a failed open. Use the [paired workload](docs/PERFORMANCE_BUDGET.md#m10-engineering) separately from the capture run. Verify the GPU probe and press-to-photon boundary independently on target hardware.

### Desktop multimedia scheduling

The recording and Live View integration cases require exclusive execution within their CTest invocation. CTest RUN_SERIAL prevents an unrelated parallel test from consuming their CPU budget. Do not run a second suite, analyzer or compiler on the same constrained worker during these cases. The recorder still uses its ordinary queue and deadlines. A genuine overload must surface as incomplete. Screenshot collection is opt-in and retains at most three in-recording images until shutdown for PNG encoding. Normal application builds never use this capture helper.

### MAP-03

`flight.position` checks the SBC adapter, units, ordering, reboot, clock boundaries, socket delivery and shared display projection. `map.workspace` exercises marker rotation against map bearing and expiry using local vector tiles. [Hardware checks](docs/MAP_03.md#verification) remain separate.

### MAP-05

Run `map.offline` with a local OpenGL display. Its disposable server and separate processes test native cache reuse, workspace mode retention, missing tiles, storage refusal, safe rebuild and cold-start reconnection. No public map service or aircraft is required.
