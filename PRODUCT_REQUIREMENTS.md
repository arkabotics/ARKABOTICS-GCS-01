# ARKABOTICS GCS-01 | Product requirements

**Milestone 01 requirements · M04 implementation status**

The [session implementation](docs/SESSION_DATA_FLOW.md) covers deterministic simulation and local recording playback through C++ and the command line. The [M04 shell](docs/DESIGN_SYSTEM.md) adds navigation, theme switching and a partial Overview with transport controls. [Shell tests](TEST_STRATEGY.md#milestone-04-shell-checks) cover synthetic touch and mouse behavior. Workspace completion, physical panel testing and platform qualification remain open.

A researcher at a touchscreen reviews a synthetic run or a local recording, inspects what happened at a chosen time and checks the health of the viewer itself. An engineer can reproduce the run, diagnose missing data and measure the cost of displaying it. Both must be able to distinguish recorded, synthetic, local and unavailable information at a glance.

The scope, technology family and offline research use come from the product brief. File formats, numerical limits, interaction details and platform versions below are **proposed acceptance assumptions** pending the [review decisions](DEVELOPMENT_PLAN.md#review-decisions). “Must” defines a future acceptance test. Nothing here certifies a platform or promises real-time behavior.

## Scope and platforms

| Target | Proposed qualification profile | Evidence required |
| --- | --- | --- |
| Windows desktop | Windows 11 x86-64, MSVC with C++20, Qt 6 Quick with D3D11 | Clean packaged launch, touch and mouse, local media and full acceptance suite on a named machine |
| Linux desktop | Debian 13 x86-64, GCC, Qt 6 Quick with OpenGL on Wayland, X11 as a compatibility check | Same suite with compositor, driver and multimedia backend recorded |
| Embedded Linux | Future ARM64 device, display, GPU, decoder, memory and thermal envelope unselected | Separate cross-build, deployment, real panel and sustained-load qualification after board selection |

Plan for landscape 1280 × 720 and 1920 × 1080 at 100% scaling, plus 1920 × 1080 at 150%. Keep the primary flows usable at 1280 × 720 logical pixels. Single-touch operation and mouse fallback are required. No action may require hover, a second finger or a physical keyboard. Provide an on-screen alternative for any essential text or numeric input.

The cloud Linux SDK supports development probes. Desktop packaging, hardware decoding, driver compatibility and embedded deployment remain unverified. No remote account, online map, network service, physical controller or aircraft is needed. Live links, control outputs, mission execution, live capture, cloud synchronization, multi-source fusion and production map distribution are excluded.

## Initial data contract

- One session owns **one** telemetry source. Local input and computer health belong to the viewer and remain labeled separately. Opening another source requires an explicit stop. Starting the viewer opens no previous recording automatically.
- The proposed synthetic fixture runs for 120 s at 20 samples/s, with 2,400 samples from 0 through 119,950 ms. It follows a documented repeatable path with altitude, speed, heading and battery variation. A fixed seed, scenario version and sample index determine every value independently of scheduling. A fault variant includes missing position and a one-second gap. This is a display exercise without flight dynamics.
- The proposed recording is UTF-8 CSV v1 with an exact header `t_ms,lat_deg,lon_deg,alt_m,speed_mps,heading_deg,battery_pct`. Require no byte order mark, accept LF or CRLF, and use decimal points, integer elapsed milliseconds starting at zero, strictly increasing times, WGS 84 coordinates and altitude above mean sea level. The [domain contract](ARCHITECTURE.md#domain-values) defines validity. Empty optional fields mean unavailable. Two empty coordinates mean no position. Reject a half-pair, malformed row, duplicate time or invalid value with a row and reason. Never silently reorder, repair or invent readings.
- A verified recording can include one optional silent local video with a declared offset and one local georeferenced raster. Start with a known, redistributable constant-frame-rate MP4 fixture and a generated grid image. Test fixtures must include provenance, hashes, expected timestamps, known points and expected errors. Exact delivery formats and codec rights require review before distribution.
- Playback uses elapsed session time at 1×. At a requested time display the latest observation at or before it, with no interpolation or borrowing from a future row. An absent field is unavailable immediately. A sample older than 500 ms of **session time** is stale. Label its age and stop treating its position as current. A paused clock does not age the sample. A separate wall-clock watchdog detects a stalled producer while running.

## Functional requirements and acceptance

Each row describes a required observation. The [test strategy](TEST_STRATEGY.md) supplies the test level and negative paths. The [plan](DEVELOPMENT_PLAN.md) assigns delivery order.

| ID | Required behavior | Acceptance example |
| --- | --- | --- |
| FR-01 | Provide a touch-first shell with Overview, Map, Health, Inputs, History, Settings and a distinct engineering mode. Keep session kind, state and time visible in session views. | On every display profile, reach and leave each workspace by touch, including with a failed optional service. Return to the same session and time progression. No duplicate source starts. |
| FR-02 | Offer explicit start, pause, resume, stop and repeat of a synthetic scenario. Identify its version and seed. | Run the same seed twice and compare all domain samples by index. Pause for 5 s and observe constant session time. Restart begins at zero with no preceding trail. |
| FR-03 | Overview shows the selected source, timestamp, position, altitude, speed, heading, battery, units, freshness and optional video. | Compare a golden row with displayed values and units. Show zero as zero, a missing value as unavailable and a gap as stale. Stop clears session values. |
| FR-04 | Validate a local recording before play. Support play, pause, seek while paused or playing, replay from end, cancel loading and stop. | Seek to 1,025 ms between 1,000 and 1,050 ms rows and select 1,000. Rapid seeks settle on the last request. End holds the final state. Reject an invalid file without publishing a partial run, then open a valid one. |
| FR-05 | Present optional local video on the telemetry timeline. Expose loading, seeking, unavailable, out-of-range and synchronization state. | Check a marked frame with a known offset during play and after seek. Pause freezes both. For a missing file, unsupported codec or failed seek, keep telemetry usable and remove misleading imagery. |
| FR-06 | Show a local map, bounded track and recorded or synthetic position. Permit touch pan, zoom and recenter. | Project known grid points within 2 logical pixels at reference zoom. Seeking backwards removes future trail segments. Do not connect across gaps. Outside coverage, label the condition and retain coordinates. No network requests. |
| FR-07 | Distinguish host health, service health and source-reported values. Surface sample age, data loss and unavailable probes. | Inject a stalled source, full queue and missing host metric. Show distinct causes and recovery. An unavailable metric must never appear as a healthy zero. |
| FR-08 | Visualize local pointer, touch and keyboard activity without forwarding it. | Press, move, release and lose focus while pressed. Clear held state on focus loss or device removal. Never retain typed text or emit commands to a device. |
| FR-09 | Browse time-ordered recording rows and local session events, page/filter by time and event severity where applicable, and seek from the active recording. | Cross a page boundary, select a row and verify the same time in Overview and Map. A previous session's event cannot seek the current one. Reopen retained events after restart. Indicate unavailable or incomplete history. |
| FR-10 | Validate, persist and reset preferences including display units and diagnostics visibility. | Change units, restart and verify conversion without changing source values. Reject invalid preferences. Simulate a write failure and preserve the last committed settings. Report fallback on corrupt input. |
| FR-11 | Provide opt-in engineering diagnostics with build, backend, frame intervals, memory, source age, queue pressure, drops, video timing and errors. | Inject a known delay and dropped batch. Verify counters and units, identify unsupported readings and toggle the panel without restarting the session. |
| FR-12 | Shut down cleanly or report the specific failure. Allow a failed session to be stopped and another opened. | Close during load, replay, seek and settings save. Verify cancellation, resource release and valid stored data. Reopen the files on the next launch. A repeated close is harmless. |

## Quality and resource requirements

| ID | Constraint | Acceptance gate |
| --- | --- | --- |
| NFR-01 | Predictable startup and responsive navigation under mixed load | Pass P01–P03 in the [performance budget](PERFORMANCE_BUDGET.md) on both reference desktops. No synchronous file, SQL, decoder or worker waits in GUI handlers. |
| NFR-02 | Bounded memory, disk, work queues and history | Pass P04 and the capacity tests below. Prove that overflow is visible and memory does not grow with run length. |
| NFR-03 | Repeatable playback, recoverability and stability | Pass P05–P07, repeat source and seek fixtures and recover from every specified optional-service fault. |
| NFR-04 | Offline operation and data minimization | Complete all primary flows with networking disabled. Instrument attempted connections. Accept local regular files only, reject network URLs and remote media references, and exclude raw input, user paths and position traces from diagnostic logs. |
| NFR-05 | Touch usability and unambiguous status | Test all profiles with primary hit regions at least 48 × 48 logical pixels, no clipped essential text, readable units, and text or icons alongside color. Validate physical sizing on the selected panel later. |
| NFR-06 | Portable, testable boundaries | Build and run tests on both desktop toolchains. Check the dependency graph, isolate platform APIs and run domain tests without a GUI or multimedia backend. |

### Proposed capacity envelope

Limits apply before expensive allocation. Report actual usage, configured limit and a safe next action. Keep source files read-only. MiB means 1,048,576 bytes.

| Resource | Initial cap | At capacity |
| --- | --- | --- |
| Telemetry | One file ≤ 16 MiB, ≤ 100,000 rows, ≤ 1 h, ≤ 1 KiB per row, ≤ 16 MiB decoded rows | Reject the whole import on the first exceeded bound. No automatic truncation. |
| Map and trail | One raster ≤ 4096 × 4096, ≤ 64 MiB decoded RGBA, latest 2,000 valid points in the previous 120 s | Check dimensions before decoding, reject excess, drop oldest points and break gaps. Release the old raster before replacement. |
| Video | One local stream, qualification up to 1920 × 1080 at 30 fps, no application frame backlog | Decline unsupported profiles visibly, continue telemetry. Measure backend buffering separately. |
| Presentation | One latest snapshot, one pending wakeup, ≤ 30 telemetry deliveries/s, 200 rows per history page | Replace obsolete data, count coalescing, page on demand. Control completions have a separate path. |
| Local records | 10,000 structured events or 32 MiB database, whichever comes first, plus 4 × 2 MiB rotating diagnostic logs | Prune oldest events transactionally, rotate logs and expose loss. Reserve 33 MiB for rollback and cap all app-managed data including temporary writes at 80 MiB. |
| Diagnostics | 60 s of detailed frame samples, fixed-size aggregate counters and histograms | Evict oldest detail and retain run totals. Keep long qualification traces outside product storage. |

## Release decision

A desktop release candidate needs evidence for every FR and NFR on each claimed platform, fixture and build identities, actual results, defect dispositions and reviewed budget results. A skipped, unsupported or unmeasured gate stays open. ARM acceptance is a separate future decision. Product review should resolve the proposed profiles and limits before they become release gates.
