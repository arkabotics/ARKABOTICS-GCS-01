# Development plan and review agenda

**Current scope · M04, application shell and reusable QML design system.** The [build guide](BUILD_GUIDE.md) covers the shell, [UI checks](TEST_STRATEGY.md#milestone-04-shell-checks) and desktop CI. This assignment replaces the earlier M04 settings scope. Keep persistent preferences as a separate unassigned milestone before desktop qualification. Hosted CI and desktop deployment remain separate verification steps. Each later milestone is a separate assignment.

## Review package

1. [Product requirements](PRODUCT_REQUIREMENTS.md) define the offline workflows, proposed desktop support, capacity limits and acceptance examples.
2. [Architecture](ARCHITECTURE.md) defines the module contracts, diagrams, ownership, failure policy and risks.
3. [Performance budget](PERFORMANCE_BUDGET.md) proposes qualification workloads and thresholds. [Test strategy](TEST_STRATEGY.md) maps every requirement to a verification group.
4. Proposed decisions cover [C++20](docs/adr/0001-cpp20.md), [Qt Quick and QML](docs/adr/0002-qt-quick-qml.md), [CMake and Ninja](docs/adr/0003-cmake-ninja.md), the [modular monolith](docs/adr/0004-modular-monolith.md), [source execution](docs/adr/0005-source-execution.md) and the [touchscreen shell](docs/adr/0006-touchscreen-shell.md).

## Development order

Deliver one runnable slice at a time. Build only modules used by that slice. Prove timing and teardown with a small workload before layering on media, maps and history.

| Milestone | Depends on | Deliverable and exit evidence |
| --- | --- | --- |
| M00 · Environment assessment | Initial checkout | Existing engineering rules and Linux toolchain probe. Desktop product verification remains open. |
| M01 · Requirements and architecture | M00 | Review the documents above. Check requirement coverage, links and Mermaid. Record decisions and unresolved items before implementation. |
| M02 · Build and lifecycle foundation | M01 review | C++20 CMake targets, Ninja presets, minimum Qt version supported by both kits, composition root and minimal launch/exit only. Establish Qt Test, Qt Quick Test, CTest, lint, dependency checks and Windows/Linux CI. Package a shell on each desktop. Capture baseline startup and memory, including shutdown failure paths. Add `BUILD_GUIDE.md`, `CODING_STANDARD.md` and `DEBUGGING_GUIDE.md` with verified commands. |
| M03 · Domain models, application state and simulation | M02 | [Pure C++ session and replaceable sources](docs/SESSION_DATA_FLOW.md), indexed simulation with repeatable faults, bounded CSV replay and a read-only presentation model. Verify FR-02 at the C++ boundary and the service portion of FR-04. Defer visual controls and screen acceptance. |
| M04 · Application shell and reusable QML design system | M03 | [Design tokens and controls](docs/DESIGN_SYSTEM.md), six destinations, partial View, status, recovery, and temporary theme selection. Test mouse and touch navigation, session continuity, component states, scaling and layout. |
| M05 · Recorded telemetry | M03, M04 | Review CSV v1 and trusted file locations. Extend the M04 transport with source selection, seek, import feedback and row selection. Verify FR-02 and FR-04 interactively, including rapid seeks, invalid input recovery and loaded-memory peak. |
| M06 · Recorded video | M05 | Start with a real backend feasibility test on each OS. Confirm clip rights, media plugin availability, timestamps, seek accuracy and release behavior before integrating Overview. Verify FR-03, FR-05 and preliminary P05–P06. Keep telemetry functional if video fails. |
| M07 · Offline map | M05 | Introduce one bounded map provider, known projection, viewport and trail. Verify FR-06, coverage and gaps, memory on replacement, navigation with active video and offline operation. |
| M08 · History and event storage | M05 | Add the SQLite event store and complete the paged History workspace. Verify FR-09 under retention, restart, unavailable storage and concurrent appends. |
| M09 · Health, local input and diagnostics | M06–M08 | Expose existing counters and host capabilities, local input visualization and dedicated engineering mode. Complete touch navigation. Verify FR-01, FR-07, FR-08 and FR-11 with controlled faults. |
| Preferences · Schedule pending | M04 | Validated unit changes, reset, persistence, migration and nonblocking write failure reporting. Verify FR-10 including invalid configurations and interrupted writes. |
| M10 · Desktop qualification | M09, Preferences | Verify FR-12 across all services and NFR-01 through NFR-06 against packaged builds. Run T01–T18, P01–P07, clean-machine deployment and offline checks. Review defect dispositions and publish the support matrix with measured results. |
| M11 · Embedded feasibility | M10 and board selection | Cross-build, package and run on the selected ARM Linux target. Measure graphics, video, storage, startup, memory, touch, thermal behavior and sustained operation. Propose a separate device budget and document platform changes before optimization. |

M06 through M08 all consume the M05 timeline. Video comes first because timestamp quality and decoder teardown can invalidate the proposed synchronization contract. Map and history work can proceed independently of a delayed codec choice. Verify their interaction again after media integration. Counters and timing hooks enter with the feature they measure, well before the diagnostics panel.

## Review decisions

| Decision | Proposed default | Evidence needed and latest decision point |
| --- | --- | --- |
| D01 · Deployment and licensing | Windows 11 x86-64 and Debian 13 x86-64, a common supported Qt 6 minor, shared Qt libraries | Before M02, confirm OS versions, compiler kits, Qt support and distribution terms, native packaging and CI availability. The Linux probe used GCC 14.2, Qt 6.8.2, CMake 3.31.6 and Ninja 1.12.1. These are observed versions only. |
| D02 · Reference equipment | A four-core, 8 GiB, SSD desktop with integrated graphics and a 60 Hz 1080p touchscreen | Select reproducible machines, display scaling, input panel and measurement tools by M02 baseline. Confirm the proposed performance gates against early evidence. |
| D03 · Simulation and recording fidelity | A deterministic 20 Hz simulation with fault variants and a bounded in-memory CSV v1 recording at 1× without interpolation | M03 uses the proposed channels, MSL altitude and field validity rules. Review the schema, assumptions and maximum duration before M05. Longer sessions may require a paged index. |
| D04 · Offline trust boundary | Local, trusted, self-contained test assets. Reject URLs, network paths and external references | Before M05 identify approved file origins, supported local-volume detection and behavior on redirected or mounted paths. Untrusted media may require process isolation and another ADR. |
| D05 · Video semantics | Single silent, indexed 1080p30 fixture with declared offset and telemetry as master clock | Before M06 confirm format rights, frame timestamp availability, hardware decode expectations, sync tolerance and out-of-range behavior. If verification is impossible, report the unsupported capability and revisit the design. |
| D06 · Map coverage | One generated north-up raster, simple geographic bounds, no antimeridian | Before M07 approve projection, coverage, asset licensing, zoom needs and decoded size. Consider tiled storage only with a demonstrated need. |
| D07 · Persistence and privacy | Versioned per-user JSON preferences, local SQLite event index and bounded redacted logs | Before implementing preferences confirm reset semantics and settings location. Before M08 confirm event retention, deletion policy and whether historical rows need to survive source removal. Proposed history retains events only. |
| D08 · Embedded target | Defer device-specific optimization | Before M11 select the board, GPU, decoder, display interface, memory and thermal envelope, Linux image and update method. Revisit desktop assumptions explicitly. |

## Milestone controls

- Before starting each assignment, propose affected modules and dependencies, unresolved decisions, risks, rollback approach and verification. Request approval for major dependencies and architectural rewrites.
- Preserve working behavior with regression tests. Include error paths, cancellation and resource ceilings in the slice introducing them. A missing platform result stays open. Resolve defects or record a reviewed disposition before claiming acceptance.
- Update requirements, budgets, guides and ADRs when their subject changes. Promote a proposed ADR to accepted only after review. Preserve superseded decisions with a link to their replacement.
- Report changes, affected files, decisions, actual build and test commands, observed outcomes, measurements with conditions, limitations and the suggested next milestone.
