# Verification strategy

**Milestone 04 · Application shell and reusable QML design system.** Run all eleven CTest entries with the [build guide](BUILD_GUIDE.md). The [product requirements](PRODUCT_REQUIREMENTS.md) and [architecture](ARCHITECTURE.md) define the full acceptance plan.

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

CI checks the JUnit inventory for all eleven names. The two new shell entries have 30 s deadlines. The other entries have 20 s deadlines. Source and session unit tests need no GUI. Process and integration tests use software rendering offscreen. Repeat the asynchronous integration test with `ctest --preset debug --repeat until-fail:5 -R '^session[.]integration$'`. The [scenario table and fixtures](docs/SESSION_DATA_FLOW.md#deterministic-scenarios) document reproducible inputs. Hardware, UI and performance gates remain open.

## Milestone 04 shell checks

| CTest entry | Scope | Required outcome |
| --- | --- | --- |
| `shell.quick` | Qt Quick Test using the embedded module at default scale | Exercise six destinations with mouse and synthesized touch. Verify the incomplete state, return button, minimum 48 × 48 targets, instrument bounds, expansion, theme, press and disabled states and modal close. Preserve title and lifecycle checks. |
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
3. **Adapter contracts.** Run shared behavior tests against a fake and its real adapter. Use temporary local files and a fresh per-test storage directory. Verify SQLite reopen and migration on disk, Qt Multimedia with an approved marked clip and platform behavior on each OS. Check both admission and completion errors.
4. **Presentation.** Use Qt Quick Test with injected models for workspace bindings, touch, focus, sizing, disabled states and visible error recovery. Use Qt Test signal spies for notification counts and model integrity checks for inserts, resets and paging. Wait for observable conditions with a deadline. Do not use arbitrary sleeps to settle races.
5. **Integrated process.** Launch a packaged build under a supervisor. Exercise the actual composition root, desktop plugins, cancellation, shutdown and restart, entirely offline. Run real touch and media tests on reference equipment. Keep benchmark and resilience workloads separate from small pull-request tests.

## Acceptance traceability

Test IDs identify planned verification groups. The final column is the first milestone that must demonstrate the complete behavior. Earlier slices test their own subset. Re-run integrated acceptance in M10.

| Group | Requirement | Evidence and discriminating cases | Gate |
| --- | --- | --- | --- |
| T01 | FR-01 | Qt Quick workspace traversal by touch and mouse at all display profiles. Switching while playing preserves one source and current state. Failed media never blocks navigation. | M09 |
| T02 | FR-02 | Compare every simulated index for identical seed and version, including after skipped ticks and replay. Verify pause across five seconds of fake elapsed time, end and stop. | M03 |
| T03 | FR-03 | Golden values, units and source tags in Overview. Compare zero, missing and stale fields including a visible unavailable video surface and a valid clip. | M06 |
| T04 | FR-04 | Import valid and rejected files, seek boundaries, single-row end, repeat, cancel mid-read, reverse result order and stop while seeking. No partial publication. | M05 |
| T05 | FR-05 | Exercise a real marked clip and fake delayed backend. Check signed offsets, end before telemetry, unsupported codec, failed seek, old sink callback and reattachment after navigation. | M06 |
| T06 | FR-06 | Generated raster with corner and center markers, pan/zoom/recenter, missing coverage, track gaps, backwards seek and eviction. Compare with independent pixel coordinates. | M07 |
| T07 | FR-07 | Inject unavailable CPU readings, source silence, sample gaps, queue pressure and subsequent recovery. Check labels, ages and loss counters independently. | M09 |
| T08 | FR-08 | Synthetic local events plus physical touchscreen check. Exercise simultaneous press and motion, release, focus loss and device removal. Assert no saved keystrokes or output path. | M09 |
| T09 | FR-09 | Query 201 rows, duplicate event timestamps, filtering, old-session selection, concurrent insertion, retention rollover, missing storage, restart and integrity check. | M08 |
| T10 | FR-10 | Read defaults, change, cancel, reject invalid fields, restart, migrate, reset, deny writes, conflict revisions and preserve a newer schema. | Preferences |
| T11 | FR-11 | Feed a known distribution of frame intervals, drops and timing gaps. Compare visible counts with injected values. Toggle panel repeatedly and inspect subscription counts. | M09 |
| T12 | FR-12 | Close from every lifecycle and transport state, including blocked store and late decode. Repeat close, verify handles released, check database and reopen. | M10 |
| T13 | NFR-01 | Trace GUI handlers and exercise P01, P02 and P03. Investigate backend calls, file access and queued waits on the GUI thread. | M10 |
| T14 | NFR-02 | Drive every capacity to limit and one beyond. Stall each consumer. Inspect maximum pending work, counters, disk footprint, release and P04. | M10 |
| T15 | NFR-03 | Run deterministic fixtures, P05, P06 and P07. Check crashes, timed-out requests, lost progress, leaked resources and corruption separately. | M10 |
| T16 | NFR-04 | Disable networking, monitor attempted connections, reject URL and remote-reference fixtures, inspect logs, settings, crash evidence and SQLite for injected sensitive markers. | M10 |
| T17 | NFR-05 | Check each primary touch target, scale, truncation, single-finger alternatives, error wording and non-color status cue. Confirm physical usability on the selected display. | M10 |
| T18 | NFR-06 | Clean Windows and Linux builds, dependency and include audit, headless domain tests, packaged desktop smoke and substitute-adapter contract tests. | M10 |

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
