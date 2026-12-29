# ARKABOTICS GCS-01 | Product requirements

## M17 network input exception

An operator may explicitly select an anonymous RTSP/H.264 feed on a trusted network. Require negotiated video, bounded reconnection, visible stale state, separate recording integrity and no automatic simulation fallback. Local workflows must remain available offline. No background discovery or remote source restoration. The exception excludes upstream encoding, flight data and commands. See [acceptance evidence](docs/M17_VERIFICATION.md).

## Research release 0.16

- Reject clips with proven short extents and interrupt proven early video EOS. Preserve intentional Stop. Show Finalizing and Verifying until settlement. Never announce a save before validated publication.
- Under pressure preserve the original recording profile, enforce fixed credits and expose an explicit failure independently from preview. Report the missed deadline separately from validity.
- Reconcile interrupted stages and uncertain names at startup. Two restarts must preserve all bytes, create no duplicate publication or ownership, and surface candidates for review.
- In local contract tests discard foreign identities and suppress stale or invalid measurements. M16 exercised local sources only. Telemetry protocols, commands and navigation remain out of scope.
- See [measured scope and open gates](docs/MILESTONE_16_VALIDATION_REPORT.md).

**Desktop development.** Inspect the controller at 800×480, 1024×600, 1280×720 and 1920×1080 without a board. Preserve the same multimedia session and profile behavior. See [platform scope](PLATFORM_COMPATIBILITY.md).

**Research release scope.** [0.15.0-research.1](RELEASE.md) covers trusted offline demonstrations on Linux. The requirements below include future qualification goals. Use the [verification record](docs/release/VERIFICATION.md) to distinguish exercised paths from proposed functionality and unresolved risks.

**Milestone 12 · Supporting workspaces.** [Local review and monitoring](docs/WORKSPACES.md) support FR-06 through FR-10. Synthetic terrain is explicitly labeled. Local input is observational. Changing workspaces must preserve source identity, continuous recording and Stop access. User map imports, physical touch qualification, configurable display units and longer-term event archives remain open.

**Multimedia engineering diagnostics.** Live viewing is the primary workflow. An operator can see incoming video, start and stop a local recording without losing the picture, navigate by touch, and identify what was saved. An engineer can reproduce the workload offline and distinguish input loss, rendering delay, recorder pressure and unavailable diagnostics.

**Working baseline.** The [M03 session](docs/SESSION_DATA_FLOW.md) handles simulation and CSV telemetry replay. The [M04 shell](docs/DESIGN_SYSTEM.md) provides six destinations, themes and a partial View over a labeled static illustration. M05.1 added launch profiles and selective banner notifications. M05.2 adds [Setup → Performance & graphics](PERFORMANCE_CONFIGURATION.md), persistent preferences and measured device information. M06 demonstrates local file and synthetic live preview in an isolated [engineering probe](docs/MEDIA_FOUNDATION.md). M07 adds checked recording in this probe. M08 integrates the same engine with the optional Linux shell. M09 adds [local browsing and storage](docs/MEDIA_LIBRARY.md). The `--recording` CLI switch remains a CSV input.

**Scope requested.** Incoming video, uninterrupted presentation during normal recording, responsive interaction, local resource management, recoverable failures and diagnostics. **Proposals for review** include one silent stream, file policies, formats, thresholds, UI placement, platform versions and the [delivery order](DEVELOPMENT_PLAN.md). Acceptance criteria below define future tests. No timing guarantee is implied.

## M10 acceptance scope

Observe the running source, Qt window and recorder from one [engineering workspace](docs/DIAGNOSTICS.md). Start disabled, collect while requested, stop independently of recording, and export a bounded local report. Show source format, measured delivery, estimated presentation, preview replacements, p50/p95/p99 and sample counts for frame cadence, processing and event response. Include CPU, RSS, GPU when supported, storage writes and space, decoder evidence, buffers, recording progress and structured failures.

Verify the percentile algorithm against known data, distinct video swaps against overlay redraws, unavailable values against first samples, and the 60-point and 64-event bounds after overflow. Check export during navigation, source failure and retry, shutdown and operation at both Qt scales. Compare collection on and off using the same local source. Physical scanout, unsupported counters, target performance and recorder recovery remain open.

## M09 acceptance scope

Reopen a verified recording after restart with date, duration, size, codec and resolution. Browse six thumbnails at a time, search by filename or local date and sort deterministically. Play and seek through the same session. Export without replacing an existing file. Require explicit deletion confirmation tied to the current owned file. Reject changed files, external videos, partials and active operations. Surface permission, corruption, missing-file and indexing errors independently of recording success. Exercise 10,000 entries, cancellation, stale selection, navigation, current volume usage and restart with [media tests](TEST_STRATEGY.md#local-video-checks).

## M08 acceptance scope

- Fill the window with one aspect-fitted source. Identify test pattern, recorded playback and a running camera distinctly. Show negotiated dimensions and frame rate only while running. Expose missing rate, unavailable input, interruption, end and retry without leaving a stale live badge.
- Accept touch and mouse actions for hide, restore, fullscreen, grid, settings, workspaces and recent clips. Preserve the source and recording across navigation. Keep a stop action available during capture, including reduced controls. Exit fullscreen to the previous window mode.
- Show volume space, require explicit lossy video-only consent, report accepted duration, finishing and failure. Surface only verified clips for replay. Block source changes through settlement. Treat a lost destination as a recording fault and keep preview running.
- Exercise the [integrated window](TEST_STRATEGY.md#local-video-checks) at 960 × 540, 1280 × 720 and 1920 × 1080 logical pixels, including 150% scaling. Measure interaction with preview and with simultaneous recording. Real panel latency, physical input and device qualification remain open.

## M07 acceptance scope

An application client can explicitly select a [profile and directory](docs/MEDIA_FOUNDATION.md#record-a-local-clip), start once, observe state, accepted duration and storage failures, stop independently and receive one artifact notification per verified file. Check simultaneous presentation, detach and reattach, live interruption, resource limits, shutdown, file playback and failure isolation in [the Linux suite](TEST_STRATEGY.md#local-video-checks). Require zero false publications under injected faults. Compare concurrent cost against matched preview. The engineering profile is video-only VP8/WebM. The production gates for quality, crash recovery, persistent indexing, navigation on a physical touchscreen and sustained target performance remain open.

## M06 acceptance scope

Exercise a real local live source and both generated file formats while observing frame counts, memory, CPU, failure reasons and release. Confirm the render path on the installed kit, reject unsupported sources, switch sources without overlapping owners, clear stale output and reopen after faults. A camera device must be selected explicitly. A driver factory without an accessible device leaves capture unverified. Preserve source rate and dimensions across performance profiles. No production video, recording or hardware gate is closed by these checks.

## Scope and platforms

| Target | Proposed qualification profile | Evidence required |
| --- | --- | --- |
| Windows desktop | Windows 11 x86-64, MSVC with C++20, Qt 6 Quick with D3D11 | Clean packaged launch, touch and mouse, local media and full acceptance suite on a named machine |
| Linux desktop | Debian 13 x86-64, GCC, Qt 6 Quick with OpenGL on Wayland, X11 as a compatibility check | Same suite with compositor, driver and multimedia backend recorded |
| Embedded Linux | Debian ARM64 on Arduino UNO Q 4 GB as a provisional reference. Preserve other ARM64 and x86-64 paths. | Verify the actual image, runtime drivers, display, thermal limits, recording volume and sustained-load gates on a physical device. |

Plan for landscape 1280 × 720 and 1920 × 1080 at 100% scaling, plus 1920 × 1080 at 150%. Keep the primary flows usable at 1280 × 720 logical pixels. Single-touch operation and mouse fallback are required. No action may require hover, a second finger or a physical keyboard. Provide an on-screen alternative for any essential text or numeric input.

Desktop packaging, hardware paths and embedded deployment require [platform evidence](docs/MEDIA_COMPATIBILITY.md). Apart from explicit RTSP reception, external communications, radio and network transport, upstream encoding, delivery, aircraft integration and control remain outside the product. No remote account, online map, mission execution or cloud upload. Audio, multi-camera mixing, overlay burn-in, editing, background auto-record and automatic deletion are deferred.

## Handheld operating requirements

The [reference assumptions](EMBEDDED_OPTIMIZATION_GUIDE.md#reference-and-evidence) guide every remaining milestone. A desktop result cannot certify an embedded platform. Preserve the same six workspaces, source fidelity, recording integrity, touch affordances and visible errors across profiles. Operator preferences may restrict discretionary work. Do not silently lower resolution, frame rate, bitrate or essential functionality to meet a budget.

**Performance preferences.** On first launch, recommend a stable preset from available CPU, memory and initialized renderer evidence. Show a reason, observed device information and unavailable data. Allow a manual choice and a Custom draft. Require explicit Apply. A saved profile must survive restart. Restore defaults must preserve damaged input before replacement. Keep the previous effective configuration on save failure. Confirm the active renderer after a requested restart. Unavailable display-rate, graph, thumbnail and media functions must have no working-looking controls.

Use synthetic sources, licensed recordings and opt-in local cameras for development. Expose an unsupported capture, display or recording path before activation. Support a verified user-selected local removable recording volume in the future recording slice. Refuse unsafe or insufficient destinations. Never fall back to internal storage without consent. Display brightness and performance preferences must respect detected platform controls and user choice. Physical display control remains pending.

## Media scope

- Start at a [local handoff](docs/MEDIA_INTERFACE_CONTRACT.md#external-input) from an approved provider. Negotiate capabilities before accepting samples. No mandated protocol, container, codec, memory type, frame rate or clock synchronization. Use controlled local generators and files to reproduce real-time arrival without a connection.
- View one live input or review one clip. Neither requires telemetry. Synthetic values shown alongside live imagery must retain a separate source label and clock. Only explicitly paired local replay follows the telemetry cursor. Never imply live correlation without evidence.
- Keep View as the main picture. Preserve aspect ratio, show orientation correctly and keep essential indicators readable on light and dark footage. Provide recording state and stop access across workspaces. Use Logs for a proposed library entry and Health for engineering access. Confirm placement during UX review.
- A recording requires explicit consent for each run. Save source video without UI overlays. Report pending, active, finalizing, saved, incomplete and failed outcomes unambiguously. Leave previous files intact. Do not switch the active input while saving. Retain telemetry controls independently.

## Initial data contract

- [MAP-03](docs/MAP_03.md) accepts one explicitly selected read-only gateway. The map and HUD share validated aircraft state, distinguish loss from degraded quality and remove expired current readings.
- [MAP-05](docs/MAP_05.md) keeps aircraft observation independent of cache availability. Display cache-only and uncertain coverage explicitly. Do not offer regional downloads without enforceable provider limits.
- Each telemetry session owns **one** source. Local input and computer health belong to the viewer and remain labeled separately. Opening another source requires an explicit stop. Starting the viewer opens no previous recording automatically.
- The implemented [synthetic fixture](docs/SESSION_DATA_FLOW.md#deterministic-scenarios) runs for 120 s at 20 samples/s, with 2,400 samples from 0 through 119,950 ms. It follows a documented repeatable path with altitude, speed, heading and battery variation. A fixed seed, scenario version and sample index determine every value independently of scheduling. The missing-data scenario holds the last sample across a one-second gap and then omits position. This is a display exercise without flight dynamics.
- The telemetry input is UTF-8 CSV v1 with an exact header `t_ms,lat_deg,lon_deg,alt_m,speed_mps,heading_deg,battery_pct`. Require no byte order mark, accept LF or CRLF, and use decimal points, integer elapsed milliseconds starting at zero, strictly increasing times, WGS 84 coordinates and altitude above mean sea level. The [domain contract](ARCHITECTURE.md#domain-values) defines validity. Empty optional fields mean unavailable. Two empty coordinates mean no position. Reject a half-pair, malformed row, duplicate time or invalid value with a row and reason. Never silently reorder, repair or invent readings.
- A verified recording can include one optional silent local video with a declared offset and one local georeferenced raster. Start with a known, redistributable constant-frame-rate MP4 fixture and a generated grid image. Test fixtures must include provenance, hashes, expected timestamps, known points and expected errors. Exact delivery formats and codec rights require review before distribution.
- Playback uses elapsed session time at 1×. At a requested time display the latest observation at or before it, with no interpolation or borrowing from a future row. An absent field is unavailable immediately. A sample older than 500 ms of **session time** is stale. Label its age and stop treating its position as current. A paused clock does not age the sample. A separate wall-clock watchdog detects a stalled producer while running.

## Functional requirements and acceptance

Each row describes a required observation. The [test strategy](TEST_STRATEGY.md) supplies the test level and negative paths. The [plan](DEVELOPMENT_PLAN.md) assigns delivery order.

| ID | Required behavior | Acceptance example |
| --- | --- | --- |
| FR-01 | Provide a touch-first shell with Overview, Map, Health, Inputs, History, Settings and a distinct engineering mode. Keep session kind, state and time visible in session views. | On every display profile, reach and leave each workspace by touch, including with a failed optional service. Return to the same session and time progression. No duplicate source starts. |
| FR-02 | Offer explicit start, pause, resume, stop and repeat of a synthetic scenario. Identify its version and seed. | Run the same seed twice and compare all domain samples by index. Pause for 5 s and observe constant session time. Restart begins at zero with no preceding trail. |
| FR-03 | For telemetry review show source, timestamp, position, altitude, speed, heading, battery, units, freshness and any paired clip in View. | Compare a golden row with displayed values and units. Show zero as zero, a missing value as unavailable and a gap as stale. Stop clears session values. |
| FR-04 | Validate a CSV telemetry recording before play. Support play, pause, seek while paused or playing, replay from end, cancel loading and stop. | Seek to 1,025 ms between 1,000 and 1,050 ms rows and select 1,000. Rapid seeks settle on the last request. End holds the final state. Reject an invalid file without publishing a partial run, then open a valid one. |
| FR-05 | Present explicitly paired local video on the telemetry timeline. Expose loading, seeking, unavailable, out-of-range and synchronization state. | Check a marked frame with a known offset during play and after seek. Pause freezes both. For a missing file, unsupported codec or failed seek, keep telemetry usable and remove misleading imagery. |
| FR-06 | Show a local map, bounded track and recorded or synthetic position. Permit touch pan, zoom and recenter. | Project known grid points within 2 logical pixels at reference zoom. Seeking backwards removes future trail segments. Do not connect across gaps. Outside coverage, label the condition and retain coordinates. No network requests. |
| FR-07 | Distinguish host health, service health and source-reported values. Surface sample age, data loss and unavailable probes. | Inject a stalled source, full queue and missing host metric. Show distinct causes and recovery. An unavailable metric must never appear as a healthy zero. |
| FR-08 | Visualize local pointer, touch and keyboard activity without forwarding it. | Press, move, release and lose focus while pressed. Clear held state on focus loss or device removal. Never retain typed text or emit commands to a device. |
| FR-09 | Browse time-ordered recording rows and local session events, page/filter by time and event severity where applicable, and seek from the active recording. | Cross a page boundary, select a row and verify the same time in Overview and Map. A previous session's event cannot seek the current one. Reopen retained events after restart. Indicate unavailable or incomplete history. |
| FR-10 | Validate, persist and reset performance preferences, and later display units and diagnostics visibility. | Verify staged edits, migration, conflict handling, restart-only renderer selection and factory Auto. Change units, restart and verify conversion without changing source values. Reject invalid preferences. Simulate a write failure and preserve the last committed settings. Report fallback on corrupt input. |
| FR-11 | Provide opt-in engineering diagnostics with build, backend, frame intervals, memory, source age, queue pressure, drops, video timing and errors. | Inject a known delay and dropped batch. Verify counters and units, identify unsupported readings and toggle the panel without restarting the session. |
| FR-12 | Shut down cleanly or report the specific failure. Allow a failed session to be stopped and another opened. | Close during load, replay, seek and settings save. Verify cancellation, resource release and valid stored data. Reopen the files on the next launch. A repeated close is harmless. |

| Media ID | Required behavior | Acceptance example |
| --- | --- | --- |
| FR-13 | Discover, negotiate, start and stop a supplied local media input independently of telemetry. | Accept a supported paced fixture with telemetry idle. Reject an unsupported descriptor before allocation. Start a new session after release. No external connection or fallback to synthetic imagery. |
| FR-14 | Present fresh video at the correct geometry and color with explicit waiting, unavailable and stalled states. | Pass P08–P09. Inject silence, a new format and a surface replacement. Suppress stale frames, show the reason and display only the current generation on return. |
| FR-15 | Start and stop one local video recording by touch while continuing preview. | A repeated tap creates no duplicate file. Keep an active indicator, duration and stop action on every page. Continue through navigation, resize, theme change and telemetry pause. Pass P10–P11. |
| FR-16 | Check writable space, quota and output identity before and during capture. | Reject a read-only or undersized destination. At the stop threshold finalize within reserve or report incomplete. A blocked or removed volume cannot freeze View or overwrite prior files. |
| FR-17 | Persist a finalized artifact with verified metadata and expose it in a paged library. | Reopen by ID after restart and compare duration, format, bytes and first/last markers. Show incomplete, missing and unindexed items separately. A damaged index must not destroy video. |
| FR-18 | Explain faults by stage and expose actionable, bounded diagnostics. | Inject input gaps, decoder drops, a lost surface and slow writes separately. Verify counters and user actions. Stop remains available. Verify no raw frame or private path in logs. |
| FR-19 | Contain failures and settle lifecycle commands through interruption, suspend and shutdown. | Race start, stop, detach, close and late callbacks. Recover a new session without reuse of old buffers. Interrupted output never appears as a normal save. Pass P12. |
| FR-20 | Preserve a usable offline shell when media is absent or incompatible. | Run the existing suite without SDKs, then start a media build with the selected runtime plugin missing. Identify unavailable operations, keep navigation and telemetry working and allow explicit retry. |

## Quality and resource requirements

| ID | Constraint | Acceptance gate |
| --- | --- | --- |
| NFR-01 | Predictable startup and responsive navigation under mixed load | Pass [P01–P03](PERFORMANCE_BUDGET.md#gates) on both reference desktops. Repeat P02–P03 during live viewing and recording. No synchronous file, SQL, decoder or worker waits in GUI handlers. |
| NFR-02 | Bounded memory, disk, work queues and history | Pass P04, P11 and the capacity tests below. Prove that overflow is visible and memory does not grow with run length. |
| NFR-03 | Repeatable playback, recoverability and stability | Pass P05–P12, repeat source and seek fixtures and recover from every specified optional-service fault. |
| NFR-04 | Offline operation and data minimization | Complete all local flows with networking disabled. Instrument attempted connections. For file inputs accept trusted local regular files only. At the live boundary admit local providers or an explicitly selected RTSP source. Reject network URLs through local imports. Exclude endpoints, raw input, user paths and position traces from diagnostic logs. |
| NFR-05 | Touch usability and unambiguous status | Test all profiles with primary hit regions at least 48 × 48 logical pixels, no clipped essential text, readable units, and text or icons alongside color. Validate physical sizing on the selected panel later. |
| NFR-06 | Portable, testable boundaries | Build and run tests on both desktop toolchains. Check the dependency graph, isolate platform APIs and run domain tests without a GUI or multimedia backend. |
| NFR-07 | Efficient idle operation and sustained CPU, GPU, memory and thermal behavior | Evaluate E01–E03 and E10–E11 with an idle baseline and simultaneous preview and recording. Verify suspended optional work, bounded growth, safe recovery and measurement gaps. |
| NFR-08 | Consistent operation across Auto, Efficiency, Balanced, High Performance and Custom | Exercise every profile, invalid requests, hide and resume, theme, controls, source fidelity, faults and recording. Verify E05–E09. An unsupported capability is visible. |
| NFR-09 | Compact deployment and predictable storage consumption | Verify E04 and E09 on the staged image. Check configured log retention, unavailable recording media, external volume replacement and write errors. Preserve prior output and preview. |

### Proposed capacity envelope

Limits apply before expensive allocation. Report actual usage, configured limit and a safe next action. Keep source files read-only. MiB means 1,048,576 bytes.

| Resource | Initial cap | At capacity |
| --- | --- | --- |
| Telemetry | One file ≤ 16 MiB, ≤ 100,000 rows, ≤ 1 h, ≤ 1 KiB per row, ≤ 16 MiB decoded rows | Reject the whole import on the first exceeded bound. No automatic truncation. |
| Map and trail | One raster ≤ 4096 × 4096, ≤ 64 MiB decoded RGBA, latest 2,000 valid points in the previous 120 s | Check dimensions before decoding, reject excess, drop oldest points and break gaps. Release the old raster before replacement. |
| Video | One input, one surface, one recording. Initial workload 1920 × 1080 at 30 fps. One pending decoded frame. See [queue caps](docs/MEDIA_INTERFACE_CONTRACT.md#bounded-delivery). | Discard superseded display frames. Fail an overloaded recording visibly. Measure decoder pools independently. |
| Recording storage | Proposed configurable local or removable volume quota up to 16 GiB including incomplete files, 512 MiB free-space floor, 64 MiB closing allowance. Separate catalog budget of 64 MiB including journal. | Use the [admission equation](docs/RECORDING_ARCHITECTURE.md#storage-admission). Never automatically delete output. |
| Telemetry presentation | One latest snapshot, one pending wakeup, ≤ 30 telemetry deliveries/s, 200 rows per history page | Replace obsolete data, count coalescing, page on demand. Control completions have a separate path. |
| Local records | 10,000 structured events or 32 MiB database, whichever comes first, plus 4 × 2 MiB rotating diagnostic logs | Prune oldest events transactionally, rotate logs and expose loss. Reserve 33 MiB for rollback and cap settings, events, logs and their temporary writes at 80 MiB. Video and catalog use the separate limits above. |
| Diagnostics | 60 s of detailed frame samples, fixed-size aggregate counters and histograms | Evict oldest detail and retain run totals. Keep long qualification traces outside product storage. |

The [media measurement protocol](docs/PERFORMANCE_BUDGET.md) extends the [base gates](PERFORMANCE_BUDGET.md#gates). All limits are initial engineering assumptions until measured on the declared hardware.

## Release decision

A release candidate needs evidence for every applicable FR and NFR on each claimed platform, fixture and build identities, actual results, defect dispositions and reviewed budget results. A skipped, unsupported or unmeasured gate stays open. The [embedded gates](PERFORMANCE_BUDGET.md#embedded-gates) apply to handheld qualification. Early desktop evidence remains useful for regression detection. Product review should resolve the proposed profiles and limits before they become release gates.
