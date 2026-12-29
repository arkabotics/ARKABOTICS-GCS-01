# Development plan and review agenda

**17 · Network video development.** Validate opt-in RTSP/H.264 against the native shell and recorder. [Scope](docs/M17_NETWORK_VIDEO.md) and [qualification](docs/M17_VERIFICATION.md) distinguish local tests from target and production deployment. Keep M16 timing, resource and hardware gates open. No M18 work. Encoded remux and flight association remain deferred to M19.

**16 · 0.16.0-research.1 candidate.** [16.1 evidence](docs/M16_BASELINE_AUDIT.md) remains immutable. The implementation covers source integrity, pressure attribution, startup review, bounded readback, session isolation and regression tests. See the [validation report](docs/MILESTONE_16_VALIDATION_REPORT.md). Keep P10, long soak, exceptional native teardown and physical qualification open. These gates remain open during M17 network qualification. M16 did not include transport.

**15.1 · Cross-platform desktop development.** Use the [qualification matrix](PLATFORM_COMPATIBILITY.md) to track remaining Windows, Ubuntu and physical ARM64 tests. Package generation and hardware validation are separate gates.

**M15 · [Research prototype](RELEASE.md).** This assignment moves physical qualification to a separate gate. The host release does not close that gate. Prioritize the [audit](docs/M13_RELIABILITY_AUDIT.md) recording failures before expanding deployment.

**Milestone 14 · [Embedded Linux deployment](docs/EMBEDDED_LINUX.md).** Prepare a native build, stage the fullscreen application and reproduce the desktop controls before collecting a second series on the device. [Host measurements](benchmarks/results/m14-linux/README.md) cannot establish ARM readiness. Carry the [M13 audit findings](docs/M13_RELIABILITY_AUDIT.md), operations tests and both desktop release gates forward.

**Milestone 12 · [Supporting workspaces](docs/WORKSPACES.md).** The assigned scope combines local history, offline map, health, input visualization and device information. Interactive paired video review and release qualification remain future work. See [measurement evidence](benchmarks/results/m12-linux/README.md).

**Milestone 11 · [Multimedia performance engineering](benchmarks/results/m11-linux/README.md).** The assigned benchmark work moves telemetry and paired review to a separate follow-up. Prioritize the recording deadline investigation. Request design review before changing validation or pipeline ownership. Keep device and physical-camera qualification open.

**Milestone 10 · [Multimedia engineering diagnostics](docs/DIAGNOSTICS.md).** [ADR 0015](docs/adr/0015-engineering-observation.md) covers opt-in observation. The assigned M10 replaces the previous recording qualification slot. Reservations, remux evaluation, interruption recovery and camera and removable-volume tests remain open before release.

**Milestone 09 · Media library and storage management.** The assigned library work moved ahead of physical recording qualification. See [usage and limits](docs/MEDIA_LIBRARY.md) and [ADR 0014](docs/adr/0014-media-library.md).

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
| M09 · Media library and storage | M08 | Persistent metadata, bounded thumbnails, search, sorting, playback seeking, guarded export and deletion. Exercise FR-17 and carry recovery and target qualification forward. |
| M10 · Multimedia engineering diagnostics | M09 | Exercise FR-11 with bounded observations of the current source, window and recorder. Verify local export, failure reporting and controllable overhead. |
| M11 · Multimedia performance engineering | M10 | Preserve reproducible media, UI, library and sustained baselines. Compare approved changes one at a time. Track overdue publication and unavailable devices. |
| Paired review · proposed follow-up | M11 | Complete interactive simulation, CSV import, source selection, seek and paired video. Verify FR-02 through FR-05 including offsets, superseded seeks and P05–P06. |
| M12 · Supporting workspaces | M11 | Exercise local map, history, device and source health, inputs, About and settings. Verify scoped observation, independent event storage, navigation and continued recording. |
| M13 · Independent reliability audit | M12 | Review architecture, exercise failures and prioritize risks. Physical input, health, preferences and recovery still need qualification. |
| M14 · Embedded Linux deployment | M13 | Native ARM64 staging, fullscreen media smoke, peripherals and matched benchmark runs. Record the board, image and actual paths. Hardware execution remains open. |
| Desktop release gate | M13 | Verify recovery, operations and all NFRs on packaged Windows and Linux builds for each claimed feature. Retain T01–T29 and P01–P12, including unsupported paths. |
| M15 · Research prototype | M14 host work | Clean-build, package, document and verify the local demo and disclose incomplete qualification. |
| Embedded qualification | M14 and board selection | Resolve recording blockers. Measure display, decoder, memory, storage, power and thermal behavior on the chosen board and panel before release. |

Bring timing hooks and error reporting into the slice introducing each capability. Check board feasibility early when a kit becomes available. The sequence above proposes delivery order, without committing to an engine or requiring a source-tree move.

## Resource acceptance at every milestone

Each subsystem must consume the existing effective configuration, document which changes are immediate, deferred or restart-only, and prove unrelated settings preserve media fidelity and recording state. Add controls only with working consumers. Apply the [measurement protocol](EMBEDDED_OPTIMIZATION_GUIDE.md#evidence-for-each-milestone) to each increment. Record baseline, profile, changed dependencies, limits and comparative costs. Include idle, pressure and cleanup evidence. Introduce bounds and tests with the first consumer. Document unavailable hardware and leave related gates open.

| Milestone | Additional exit evidence |
| --- | --- |
| M06 | Add backend capability evidence to the shared snapshot. Keep the graphics preference separate from decoder selection. Actual renderer, codec path, copies, pools, CPU and GPU load, deployment and shutdown. Include reference-board feasibility even when unavailable. |
| M07 | Verify pressure and cancellation behavior, no false saves, resource release and matched preview versus recording cost. Carry physical volume and sustained load evidence into M09. |
| M08 | Measure simulated interaction and delivery with preview and concurrent capture. Repeat hide, restore, first frame and touch on an accelerated physical panel before device sign-off. |
| M09 | Bound pages, thumbnail memory and outstanding jobs. Measure a 10,000-entry directory. Verify restart, changed files and guarded operations. |
| M10 | Compare the same full-window input with collection off and on. Test history bounds, sample expiry, missing probes and observer teardown. |
| M11 | Verify delegate reuse and refreshed values, match profiler workloads, recheck recording integrity and report timing failures separately. |
| Paired review | Measure maximum CSV import, paired playback, seek bursts and cancellation. |
| M12 | Check trail eviction, stale data, input lifetime, journal bounds, startup recovery and recording during a tour of all workspaces. |
| M13 | Check idle wakeups, diagnostic sampling, persisted preferences, unavailable probes, log retention and redaction. |
| M14 | Inspect package inventory and regressions, run the Linux control, then collect T27–T29 evidence on hardware. Keep P01–P12 and desktop packaging open until tested. Desktop results cannot close ARM gates. |
| M15 | Record runtime archive size, offline CPU and memory, decoder selection and independent recording checks. |
| Embedded qualification | Complete T27–T29 and E01–E11 with measured thermals, energy, screen, storage and media path. Requalify each shipped hardware configuration. |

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
| D03 · Telemetry | Retain deterministic 20 Hz scenarios and bounded CSV v1 | Review supported origins and duration before paired review. Long timelines may need a paged index. |
| D04 · Trust | Local approved providers and self-contained, rights-cleared fixtures | Define producer identity, release guarantee and mounted-volume checks. Revisit process isolation for untrusted content or unbounded shutdown. |
| D05 · Media scope | One silent stream, explicit live or replay selection and optional signed offset for paired replay | Confirm external offer variants, memory and timing guarantees, orientation, color and required recording profiles. No upstream format assumption. |
| D06 · Map | Synthetic north-up vector sheet with fixed coverage | Review map sources, licensing and bounded decoding before adding external rasters. |
| D07 · Persistence | Local SQLite catalog and separate event store, versioned preferences and bounded redacted logs | Confirm retention, deletion, recovery UX, access control and what to retain when a volume disappears. |
| D08 · Embedded target | Use UNO Q 4 GB as a reference and retain portability. | Confirm board, BSP, Qt kit, panel, GPU, decode and encode separately, storage endurance, thermals, power measurement and update policy. |
| D09 · Backend | Optional GStreamer first, public Qt Multimedia comparison | Review M06 and M07 evidence. Choose minimum versions and production dependency only after the experiment. |
| D10 · Recording | Compatible encoded remux preferred, raw encoding separately qualified, no overlays | Approve container and fragmentation, keyframe wait, file limits, volume and durability policy before M09. |
| D11 · UX and limits | Existing six tabs, persistent Stop, library under Logs, engineering via Live View, proposed P01–P12 | Confirm navigation and safety of status presentation, queue caps, quota and thresholds against touch and hardware trials. |

## Milestone controls

- Before starting each assignment, propose affected modules and dependencies, unresolved decisions, risks, rollback approach and verification. Request approval for major dependencies and architectural rewrites.
- Preserve working behavior with regression tests. Include error paths, cancellation and resource ceilings in the slice introducing them. A missing platform result stays open. Resolve defects or record a reviewed disposition before claiming acceptance.
- Update requirements, budgets, guides and ADRs when their subject changes. Promote a proposed ADR to accepted only after review. Preserve superseded decisions with a link to their replacement.
- Report changes, affected files, decisions, actual build and test commands, observed outcomes, measurements with conditions, limitations and the suggested next milestone.

**MAP-01 · Native vector map foundation.** The existing application supports optional MapLibre SDK inspection. The qualified host configuration and physical-device gates for the next map milestone are in the [audit](docs/MAP_01.md).

**MAP-02 · Native OpenFreeMap integration.** The optional renderer runs in the Map workspace. [Implementation and qualification](docs/MAP_02.md) tracks the live endpoint, platform and physical-device gates.

**MAP-03 · Read-only position.** The [local gateway](docs/MAP_03.md) supplies validated position to the HUD and map. Aircraft protocol selection, authenticated transport and hardware qualification remain open.

**MAP-05 · Offline resilience.** [Cache-only operation and recovery](docs/MAP_05.md) use the pinned Core API. Delivery of authorized archives and verified regional coverage remains a separate qualification task.

**MAP-06 · Embedded map performance.** [Profiles and qualification](docs/MAP_06.md) cover native map rendering, live telemetry and recording coexistence.

**MAP-07 · Verification and deployment.** See the [release readiness report](docs/MAP_07_READINESS.md) and [native archive procedure](docs/MAP_07.md).
