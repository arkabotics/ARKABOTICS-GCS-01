# Development plan and review agenda

**Milestone 08 · Live View.** The optional Linux shell now uses the verified local recording path. Review the [native interface](docs/DESIGN_SYSTEM.md#live-view), [timings](docs/PERFORMANCE_BUDGET.md#m08-live-view) and remaining hardware checks before M09.

## Review package

1. [Product requirements](PRODUCT_REQUIREMENTS.md) and [repository assessment](ARCHITECTURE.md#repository-review) identify retained functionality and proposed changes.
2. [Media architecture and layout](docs/MEDIA_ARCHITECTURE.md), [external input contract](docs/MEDIA_INTERFACE_CONTRACT.md) and [recording protocol](docs/RECORDING_ARCHITECTURE.md) define proposed boundaries and failure handling.
3. [Compatibility findings](docs/MEDIA_COMPATIBILITY.md), [ADR 0007](docs/adr/0007-media-backend.md) and [ADR 0008](docs/adr/0008-recording-isolation.md) explain the candidate engine, alternatives and recording isolation.
4. [Base budgets](PERFORMANCE_BUDGET.md), [media budgets](docs/PERFORMANCE_BUDGET.md) and [test strategy](TEST_STRATEGY.md) map acceptance to evidence.
5. Existing decisions cover [C++20](docs/adr/0001-cpp20.md), [Qt Quick](docs/adr/0002-qt-quick-qml.md), [CMake](docs/adr/0003-cmake-ninja.md), [modular monolith](docs/adr/0004-modular-monolith.md), [source execution](docs/adr/0005-source-execution.md) and the [shell](docs/adr/0006-touchscreen-shell.md). Historical milestone references in those records reflect the earlier schedule.
6. [Embedded guide](EMBEDDED_OPTIMIZATION_GUIDE.md), [profile decision](docs/adr/0009-resource-profiles.md) and [device budgets](PERFORMANCE_BUDGET.md#embedded-gates) define the handheld constraints.

7. [Configuration contract](PERFORMANCE_CONFIGURATION.md) and [ADR 0010](docs/adr/0010-performance-configuration.md) define the shared policy for all future modules.

8. [Local engine and harness](docs/MEDIA_FOUNDATION.md), [prototype decision](docs/adr/0011-local-video-prototype.md) and [initial measurements](docs/PERFORMANCE_BUDGET.md#m06-short-runs) document the implemented slice.

9. [Verified local recording](docs/adr/0012-verified-local-recording.md), [reproduction steps](docs/MEDIA_FOUNDATION.md#record-a-local-clip) and [matched costs](docs/PERFORMANCE_BUDGET.md#m07-concurrent-recording) describe M07.

10. [Window ownership](docs/adr/0013-live-view-binding.md), [media preset](BUILD_GUIDE.md#live-view) and [window tests](TEST_STRATEGY.md#local-video-checks) describe M08.

**Review requested now.** Assess explicit lossy transcoding, the 18,000-frame ceiling, validation time and the supported filesystems. Decide on source remux, device test targets and durability requirements before production use.

## Development order

Deliver one runnable slice at a time. Build only modules used by that slice. Prove timing and teardown with a small workload before layering on media, maps and history.

| Milestone | Depends on | Deliverable and exit evidence |
| --- | --- | --- |
| M00 · Environment assessment | Initial checkout | Existing engineering rules and Linux toolchain probe. Desktop product verification remains open. |
| M01 · Requirements and architecture | M00 | Review the documents above. Check requirement coverage, links and Mermaid. Record decisions and unresolved items before implementation. |
| M02 · Build and lifecycle foundation | M01 review | C++20 CMake targets, Ninja presets, minimum Qt version supported by both kits, composition root and minimal launch/exit only. Establish Qt Test, Qt Quick Test, CTest, lint, dependency checks and Windows/Linux CI. Package a shell on each desktop. Capture baseline startup and memory, including shutdown failure paths. Add `BUILD_GUIDE.md`, `CODING_STANDARD.md` and `DEBUGGING_GUIDE.md` with verified commands. |
| M03 · Domain models, application state and simulation | M02 | [Pure C++ session and replaceable sources](docs/SESSION_DATA_FLOW.md), indexed simulation with repeatable faults, bounded CSV replay and a read-only presentation model. Verify the service portion of FR-02 at the C++ boundary and the service portion of FR-04. Defer visual controls and screen acceptance. |
| M04 · Application shell and reusable QML design system | M03 | [Design tokens and controls](docs/DESIGN_SYSTEM.md), six destinations, partial View, status, recovery, and temporary theme selection. Test mouse and touch navigation, session continuity, component states, scaling and layout. |
| M05 · Product and multimedia architecture | M04 | Review the specifications, probes, test mappings and ADRs above. Re-run unchanged shell and core checks. Record unresolved decisions. |
| M05.1 · Embedded efficiency | M05 | Introduce launch profiles, verify banner notifications and graphics retention settings, rerun the suite and define E01–E11. Preserve media independence. Stop before M06. |
| M05.2 · Performance settings | M05.1 | Add typed Auto and Custom policy, persistent preferences, actual device information and an interactive Setup page. Verify save, failure, restore, migration, restart boundaries and workload costs. Stop for review. |
| M06 · Multimedia engine foundation | M05.2 | Opt-in local GStreamer prototype, public Qt playback comparison, independent harness, source switching, failure tests and initial resource evidence. No writer or premium UI integration. |
| M07 · Independent recording | M06 | Add separate recording commands, bounded handoff, storage admission, verified WebM publication, library notification, pressure tests and matched measurements. Keep premium controls deferred. |
| M08 · Live View | M07 review | Connect the native surface, recording, storage, settings, telemetry and recent verified clips. Exercise touch, navigation, fullscreen and faults. Retain physical camera, renderer, pool and format-change qualification as open FR-13, FR-14, FR-20 and P08–P09 gates. |
| M09 · Recording qualification and recovery | M08 | Harden reservations, evaluate remux and recover interrupted files. Verify the controls against real camera and storage hardware. Test full, slow and removed volumes. Complete FR-15 and FR-16 and measure P10–P11. Preserve View and telemetry. |
| M10 · Library and standalone playback | M09 | Build a bounded index, reconcile interrupted publication, page through items and play a selected verified file. Verify FR-17, recovery and independent decode. |
| M11 · Telemetry and paired review | M10 | Complete interactive simulation, CSV import, source selection, seek and paired video. Verify FR-02 through FR-05 including offsets, superseded seeks and P05–P06. |
| M12 · Map and history | M11 | Verify FR-06 and FR-09 with a bounded raster, trail, paged history and separate SQLite event retention. Check navigation during active capture. |
| M13 · Operations and preferences | M12 | Complete health, local inputs, engineering, settings, diagnostics and failure reporting. Verify FR-01, FR-07, FR-08, FR-10, FR-11 and FR-18. |
| M14 · Desktop qualification | M13 | Verify FR-12, FR-19 and all NFRs with packaged Windows and Linux builds. Run T01–T26 and P01–P12 on each claimed profile. Resolve or record defects and unsupported paths. |
| M15 · Embedded qualification | M14 and board selection | Cross-build and run on a named board and panel. Measure display, decoder, memory, storage, power and thermal behavior. Revisit limits with a separate device budget. |

Bring timing hooks and error reporting into the slice introducing each capability. Check board feasibility early when a kit becomes available. The sequence above proposes delivery order, without committing to an engine or requiring a source-tree move.

## Resource acceptance at every milestone

Each subsystem must consume the existing effective configuration, document which changes are immediate, deferred or restart-only, and prove unrelated settings preserve media fidelity and recording state. Add controls only with working consumers. Apply the [measurement protocol](EMBEDDED_OPTIMIZATION_GUIDE.md#evidence-for-each-milestone) to each increment. Record baseline, profile, changed dependencies, limits and comparative costs. Include idle, pressure and cleanup evidence. Introduce bounds and tests with the first consumer. Document unavailable hardware and leave related gates open.

| Milestone | Additional exit evidence |
| --- | --- |
| M06 | Add backend capability evidence to the shared snapshot. Keep the graphics preference separate from decoder selection. Actual renderer, codec path, copies, pools, CPU and GPU load, deployment and shutdown. Include reference-board feasibility even when unavailable. |
| M07 | Verify pressure and cancellation behavior, no false saves, resource release and matched preview versus recording cost. Carry physical volume and sustained load evidence into M09. |
| M08 | Measure simulated interaction and delivery with preview and concurrent capture. Repeat hide, restore, first frame and touch on an accelerated physical panel before device sign-off. |
| M09 | Compare preview with recording enabled. Exercise sustained writes, quota boundaries, blocked or removed external media and recording integrity. |
| M10 | Bound catalog pages, thumbnails and playback memory. Check storage growth and repeated recovery. |
| M11 | Measure maximum CSV import, paired playback, seek bursts and cancellation. |
| M12 | Measure raster replacement, trail caches, hidden-page inactivity and eviction during recording. |
| M13 | Check idle wakeups, diagnostic sampling, persisted preferences, unavailable probes, log retention and redaction. |
| M14 | Verify P01–P12, package inventory and regressions on both desktops. Exercise portable parts of T27–T29. Desktop results cannot close ARM gates. |
| M15 | Complete T27–T29 and E01–E11 with measured thermals, energy, screen, storage and media path. Requalify each shipped hardware configuration. |

## Media qualification gate

After review, compare the same fixtures and UI workload on matching hosts. Keep experiment targets separate from the application. Preserve the default no-SDK build as rollback. Report supported, failed, blocked and unmeasured combinations for each platform.

- Prove public API integration, correct colors and timestamps, frame-to-display correlation or explicit measurement gaps, bounded ingress, ownership of buffers and safe binding replacement.
- Demonstrate a writing path and branch-local stop under storage pressure. Compare remux and raw encoding only where supported. Extract independent frame IDs and time the finalization and shutdown path.
- Measure preview and touch while recording. Inventory queues, copies, memory, thread count, CPU, graphics path and deployable dependencies. Document unsupported platform combinations, codec rights and license obligations.
- Recommend a path only for demonstrated capabilities. If no path can preserve preview, account for output and release safely, bring alternatives back to review. Do not add a mandatory SDK or merge an experimental adapter by default.

## Review decisions

| Decision | Proposed default | Evidence or approval still needed |
| --- | --- | --- |
| D01 · Deployment | Windows 11 x86-64 and Debian 13 x86-64, shared Qt 6.8 family | Confirm actual kits, plugin bundles, redistribution terms and clean-machine launch. |
| D02 · Reference equipment | Four-core desktop, 8 GiB RAM, SSD and 60 Hz 1080p touchscreen | Name hosts, panels, drivers, capture tools and acceptable measurement uncertainty before timing gates. |
| D03 · Telemetry | Retain deterministic 20 Hz scenarios and bounded CSV v1 | Review supported origins and duration before M11. Long timelines may need a paged index. |
| D04 · Trust | Local approved providers and self-contained, rights-cleared fixtures | Define producer identity, release guarantee and mounted-volume checks. Revisit process isolation for untrusted content or unbounded shutdown. |
| D05 · Media scope | One silent stream, explicit live or replay selection and optional signed offset for paired replay | Confirm external offer variants, memory and timing guarantees, orientation, color and required recording profiles. No upstream format assumption. |
| D06 · Map | Generated north-up raster with simple bounds | Approve projection, licensing, coverage and zoom before M12. |
| D07 · Persistence | Local SQLite catalog and separate event store, versioned preferences and bounded redacted logs | Confirm retention, deletion, recovery UX, access control and what to retain when a volume disappears. |
| D08 · Embedded target | Use UNO Q 4 GB as a reference and retain portability. | Confirm board, BSP, Qt kit, panel, GPU, decode and encode separately, storage endurance, thermals, power measurement and update policy. |
| D09 · Backend | Optional GStreamer first, public Qt Multimedia comparison | Review M06 and M07 evidence. Choose minimum versions and production dependency only after the experiment. |
| D10 · Recording | Compatible encoded remux preferred, raw encoding separately qualified, no overlays | Approve container and fragmentation, keyframe wait, file limits, volume and durability policy before M09. |
| D11 · UX and limits | Existing six tabs, persistent Stop, library under Logs, diagnostics under Health, proposed P01–P12 | Confirm navigation and safety of status presentation, queue caps, quota and thresholds against touch and hardware trials. |

## Milestone controls

- Before starting each assignment, propose affected modules and dependencies, unresolved decisions, risks, rollback approach and verification. Request approval for major dependencies and architectural rewrites.
- Preserve working behavior with regression tests. Include error paths, cancellation and resource ceilings in the slice introducing them. A missing platform result stays open. Resolve defects or record a reviewed disposition before claiming acceptance.
- Update requirements, budgets, guides and ADRs when their subject changes. Promote a proposed ADR to accepted only after review. Preserve superseded decisions with a link to their replacement.
- Report changes, affected files, decisions, actual build and test commands, observed outcomes, measurements with conditions, limitations and the suggested next milestone.
