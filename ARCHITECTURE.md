# ARKABOTICS GCS-01 | System architecture

## M17 · Explicit network input

[RTSP acquisition](docs/M17_NETWORK_VIDEO.md) extends the typed Source and the existing GStreamer graph. The lifecycle owns state. Session serializes generations, deadlines and bounded retry. LiveController routes user commands. QML holds a transient editor and receives only redacted status and negotiated information. The recorder and the native Qt surface still share one frame reader. [ADR 0020](docs/adr/0020-rtsp-input.md) defines the trade-offs. Earlier local-only descriptions identify the pre-M17 scope.

## M16 baseline hardening

[Recording evidence](docs/adr/0018-recording-evidence.md) and [session isolation](docs/adr/0019-session-isolation.md) extend the existing targets. The domain owns typed bindings, measurement validity and media source policy. Contracts describe data and cancellation. The application reduces serialized connection events. Only the GStreamer adapter examines buffers, and only the library worker writes the recovery inventory. See [aircraft sessions](docs/UAV_SESSION_ARCHITECTURE.md) and [the transaction](docs/RECORDING_ARCHITECTURE.md). No new library target, service process, transport or presentation dependency is required.

The [desktop window policy and platform adapters](PLATFORM_COMPATIBILITY.md#capability-and-ownership-boundaries) extend the existing composition root. Desktop options never own a media session. The Windows output port is selected at build time. Linux keeps its original storage provider.

**M14 · [Embedded deployment](docs/EMBEDDED_LINUX.md).** The composition root requests fullscreen after configuring the window and attaching Live View. Display selection remains with Qt and the operating system. The media smoke check reads the existing surface counter on the GUI thread after a swap notification and follows the ordinary close path. External benchmark processes own hardware sampling. Domain, service ports, frame ownership, codecs and recording limits are unchanged.

**M12 · Supporting workspaces.** See [ADR 0016](docs/adr/0016-supporting-workspaces.md) and the [implemented resource boundaries](docs/WORKSPACES.md). SessionRunner hands off an immutable Timeline from the loaded source. HistoryModel projects a bounded path or one history page for a loaded view. The window-local InputMonitor observes active input. Health and About consume existing models. EventJournal subscribes to lifecycle changes and batches writes through an independent EventStore port. The media controller remains in the composition root.

**Engineering diagnostics.** Names describe contracts and responsibilities. They do not require a class, thread or library for each row. Introduce each boundary with its first consumer. The [requirements](PRODUCT_REQUIREMENTS.md) define product behavior and the [plan](DEVELOPMENT_PLAN.md) identifies decision points.

## Engineering observation

In the optional media composition, `gcs_live` adds [DiagnosticsController](src/app/live/DiagnosticsController.cpp) → `gcs_diagnostics` → `gcs_domain` and Qt Core. The controller also updates the GUI-owned [DiagnosticsModel](src/presentation/include/gcs/presentation/DiagnosticsModel.h) through the existing presentation target. The telemetry-only build stays free of multimedia SDKs. No polling thread, database or graph library is added.

The window and surface own their rendering objects. Direct callbacks retain only shared counter state. Bounded summaries cross into QML on a profile-controlled timer or explicit request. Lifecycle edges travel separately. Shutdown disconnects producers before session retirement and waits for outstanding probe and export operations. See [ADR 0015](docs/adr/0015-engineering-observation.md) and the [measurement contract](docs/DIAGNOSTICS.md). The M12 event journal is independent. Larger event retention and rotating diagnostic files below remain proposals.

## Implemented through M04

The [session data flow](docs/SESSION_DATA_FLOW.md) maps the current targets, thread ownership, clock rules and errors. The Qt-free application coordinates a single session. Its source contract returns one observation or a typed failure. The infrastructure adapter validates CSV v1 and returns a complete timeline. The playback service owns that timeline and selects observations. [ADR 0005](docs/adr/0005-source-execution.md) explains the single outstanding request and cooperative cancellation.

The [M04 shell](docs/DESIGN_SYSTEM.md) consumes a typed, C++-owned `SessionModel`. The View workspace receives formatted readings. Reusable controls have no source dependencies. Navigation and theme are per-window state. Header actions request changes through the model and runner. Only the composition root selects concrete providers. [ADR 0006](docs/adr/0006-touchscreen-shell.md) records this boundary. Setup hosts performance preferences, hardware and About. The other supporting views load independently of the optional Live View media stack.

## Implemented media slice

The [M06 engineering path](docs/MEDIA_FOUNDATION.md#implemented-path) adds a Qt-free video lifecycle and source types alongside telemetry. The separate `gcs_media_probe` root injects the existing settings controller, `gcs_gstreamer` backend, `gcs_video` session and `gcs_video_surface` endpoint. The private service contract permits only a mapped CPU image for this experiment. No SDK types enter the policy layer. [ADR 0011](docs/adr/0011-local-video-prototype.md) explains the boundary. M07 adds [recording commands](src/contracts/include/gcs/contracts/VideoRecording.h), a domain snapshot and a Qt-free admission policy. `Session` implements these commands, owns a recorder and injects independent [output and writer ports](src/services/multimedia/include/gcs/media/RecordingPorts.h). This extends the existing target graph. The optional Linux storage adapter owns directory and file descriptors. The GStreamer adapter borrows the file only until NULL. The binding is detachable and the session remains the shutdown owner. [ADR 0012](docs/adr/0012-verified-local-recording.md) and the [actual data flow](docs/MEDIA_FOUNDATION.md#implemented-path) distinguish this subset from the production diagrams below.

The optional Linux `gcs` composition root links `gcs_live`. [LiveController](src/app/live/LiveController.cpp) connects the same ports to a [LiveModel](src/presentation/include/gcs/presentation/LiveModel.h) and a window-owned native output. The video item stays mounted across workspace changes. QML requests actions and projects state. No pixels, SDK handles or file validation cross into QML. Storage and settings use short worker jobs while the preview owns a dedicated, single-slot executor. Close waits asynchronously for settings, telemetry, storage and media settlement. See [ADR 0013](docs/adr/0013-live-view-binding.md).

M09 adds `gcs_library` as a sibling service in the media build. The [controller](src/app/live/LibraryController.cpp) receives verified publications, serializes Qt Concurrent jobs and connects a GUI-owned `LibraryModel`, a bounded image provider and the current playback owner. The worker handles Qt SQL, directory and file checks and GStreamer preroll. There is no second player. [ADR 0014](docs/adr/0014-media-library.md) defines authority and seek behavior.

## Embedded execution policy

Apply the [embedded guide](EMBEDDED_OPTIMIZATION_GUIDE.md) and [resource gates](PERFORMANCE_BUDGET.md#embedded-gates) to each increment. Keep a single dependency graph for all profiles and processors. [ADR 0010](docs/adr/0010-performance-configuration.md) extends [ADR 0009](docs/adr/0009-resource-profiles.md) with persistent requests and effective limits.

The [settings flow](PERFORMANCE_CONFIGURATION.md#architecture-and-ownership) uses the existing target boundaries. `gcs_domain` owns the values, `gcs_contracts` the repository and probe ports, `gcs_application` the pure policy and `gcs_files` the local adapters. `gcs_bootstrap` connects the GUI-owned controller, Qt window observations, bounded worker submissions and a `gcs_presentation` model. `gcs_shell` never sees the repository or probe. Every future consumer takes the resolved snapshot through composition. No new package, database, permanent worker or global service.

1. **Startup.** Validate CLI options and start one worker job for preference loading and hardware discovery. Inject the controller's model before loading the root. Apply a supported software renderer request before creating the first window. Qt Auto allows the deployment default. Auto uses conservative limits until the first initialized renderer observation, then freezes the recommendation. The simulation factory remains lazy.
2. **Lifetime.** On full window hide, Qt may reclaim resources according to the profile. On workspace departure, stop secondary subscriptions, release heavy per-view resources and retain bounded UI state. Keep the active source, recording and stop path independent. Recreate lost output bindings only after the new context is valid. Never assume texture persistence.
3. **Delivery.** `SessionModel` classifies the effective notice in C++ and publishes only a changed condition or fault detail to the banner. Keep the general revision, reading and clock contracts intact. Avoid polling hidden views. The current 50 ms telemetry timer remains scoped to active reads and playback. Measure before changing that scheduling contract.
4. **Capability.** The shell reports the initialized Qt renderer and screen. CPU, memory, home storage and thermal readings originate on workers. The optional single-shot device timer runs only in active Setup. A sample never overlaps another. Future media, power, thermal and storage providers belong behind the existing platform and media ports. They report value, units, sample time and availability or a reason. No board macro, power governor or MCU dependency belongs in application policy.
5. **Admission.** For future consumers use per-profile discretionary limits below hard caps. Estimate peak concurrent in-flight allocations and storage headroom before admitting work. Release optional caches and reject unsupported operations with a visible reason. Preserve source quality, integrity and fault reporting even in the lowest profile.

## Repository review

The M05 review below examined baseline `2c7d23e` with 81 tracked files. The tables below preserve the design review from that milestone. M05.1 added launch profiles and a twelfth test. M05.2 added persistent configuration, runtime preferences and three further CTest entries. M06 added one backend-free test and six optional checks. M07 added the recording test. M08 adds two integrated window checks for a total of 25 with the media preset. M09 adds the library service test for 26. The [implementation map](docs/MEDIA_ARCHITECTURE.md#module-layout) shows how to add media without relocating working code.

| Area inspected | Retain | Extend or revise and why |
| --- | --- | --- |
| `src/domain` and `src/contracts` | Pure C++ `Models.h`, validity, units, monotonic reasoning, `Source` and `RecordingReader` | The seekable `readAt` API and CSV vectors have no representation for unknown duration, compressed buffers or frame ownership. Give media its own values and ports. Keep the telemetry freshness and duration limits local to telemetry. |
| `src/application` and `src/services` | `Session`, its generation checks, `Simulation` and `Recording` predecessor selection | Extend composition with separate live and recording control. Do not drive video from the telemetry cursor or reuse the CSV reader as a writer. |
| `src/app` | `main.cpp`, `Bootstrap` injection, CLI, smoke path and `SessionRunner` for one cancellable request | A QtConcurrent task can change threads between reads. The 50 ms timer, stop-on-last-window and Idle exit predicate cannot guarantee media affinity, visible drain or safe finalization. Intercept close earlier and wait asynchronously for all owners. |
| `src/infrastructure` | Bounded CSV validation and local read checks | `LocalRecording` reads an existing file. Creation, capacity, device removal, synchronization, no-replace publication and catalog recovery need distinct output capabilities. |
| `src/presentation` and `src/shell` | Typed `SessionModel`, `Readouts`, `Main.qml`, per-window theme, glyphs, instruments, touch controls, dialogs and navigation | Keep transport intents scoped to telemetry. Add dedicated media and recording models. Compose the View surface under existing overlays. Keep the labeled static image for non-media demos only. Extend status priority without hiding recording state. |
| CMake, presets, CI, tests and fixtures | `GCS_CORE_ONLY`, Qt 6.8 Quick/Concurrent, official QML modules, four presets, eleven tests including scaled touch and CSV faults | Direct target checks alone miss transitive SDK includes. Add dependency audits, explicit backend jobs and recursive tidy coverage when introducing nested files. Keep the QML URI, resource paths, Quick Test imports, Windows `--qmldir` and JUnit inventory aligned. |
| Engineering guidance and ADRs | C++20, CMake/Ninja, Qt Quick, modular monolith, cancellable telemetry and shell boundaries | Replace an assumed Qt Multimedia engine with a [capability decision](docs/adr/0007-media-backend.md). Add [recording isolation](docs/adr/0008-recording-isolation.md). Keep previous telemetry and map commitments in the revised plan. |

## System shape

Deploy one native process. The application layer owns the meaning of time, state transitions and failure policy. Telemetry supports time queries. Live media is producer-paced and can run alone. The application controls media lifetime independently of the visible page. A page may disappear without interrupting playback. Optional services degrade independently. A process crash still affects the whole viewer.

```mermaid
flowchart LR
    User[Researcher] --> UI[Qt Quick views]
    subgraph Process [GCS-01 process]
        UI <--> PM[GUI models]
        PM <--> App[Use cases]
        App --> Rules[Domain policy]
        App <--> Data[Source and map]
        App <--> Media[Media session]
        App <--> Writer[Recording controller]
        Media -->|bounded branch| Writer
        Writer --> Store
        App <--> Store[Storage and catalog]
        App <--> Host[Health and input]
        App --> Obs[Diagnostics]
        Media -->|presentation bridge| UI
    end
    Recording[Local files] --> Data
    Recording --> Media
    External[Local media handoff] --> Media
    Store <--> Disk[App storage]
    OS[Operating system] --> Host
    Obs --> Disk
```

These arrows show runtime interactions. In particular, the media sink is a rendering connection, never a domain dependency. The [modularity decision](docs/adr/0004-modular-monolith.md) describes the cost of this choice.

## Dependency direction

Arrows below mean “may import or link against”. Keep a small contracts target for application-owned ports, commands, events and read-only projections. This allows adapters and presentation to build without linking to concrete use cases. Domain and contracts are C++20 with no Qt includes. Use the same compiler and runtime throughout one build. There is no plugin ABI.

```mermaid
flowchart TD
    Root[Native composition root] --> Views[Presentation and QML]
    Root --> Cases[Application use cases]
    Root --> Services[Source and projection services]
    Root --> Adapters[Infrastructure adapters]
    Views --> API[Application contracts]
    Cases --> API
    Services --> API
    Adapters --> API
    API --> Domain[Domain]
    Cases --> Domain
    Services --> Domain
    Views --> Quick[Qt Quick and QML]
    Adapters --> IO[Qt Core, optional engines, SQLite, OS]
    Root --> Quick
```

- Only the composition root knows concrete providers and consumers together. It wires a service to an infrastructure port when necessary. Avoid a global locator, mutable singleton or application-wide event bus.
- The services layer implements replaceable algorithms and source behavior. Infrastructure owns operating-system handles, file access and the database. Optional media adapters own engine details and container processing. Their placement under services is an implementation detail. They are separate leaf targets. Neither calls presentation nor concrete application code. Results travel through narrow application contracts.
- Keep includes private by default. Export only the declared contract headers. Enforce allowed direct target edges, exported includes and absence of cycles in CI. Check forbidden includes as well as links, including Qt in the domain. A test harness may assemble fakes at its own root.
- QML imports registered presentation types and approved Qt UI modules. No QML file parsing, SQL, timers driving playback, worker access or direct backend construction. Views receive required model properties. Touch intents enter through model actions.

## Modules and public surface

The notation below describes operations and outcomes, not synchronous signatures. A query over an already published immutable value is cheap. A command that touches a worker returns an admission result and request ID immediately, followed by a terminal result. Concrete types remain private. Keep related operations together until independent clients require separation.

| Module and layer | Public operations or data | Responsibility and exclusions |
| --- | --- | --- |
| Domain | Validate a sample, compute freshness, select an observation, normalize units, project a coordinate, derive a session time | Pure deterministic rules on values. No timers, I/O, Qt or mutable shared state. |
| Application contracts | Session commands, source requests, immutable projections, operation results and the ports below | Stable vocabulary. No implementation ownership, UI types or backend error codes. |
| Session use cases | Open simulation or recording, cancel, play, pause, seek, stop, observe session state | Authorize transitions, assign generation, advance the timeline, coordinate source and optional video. No parsing or rendering. |
| Workspace use cases | Request track or page, select history row, inspect health, change units, apply/reset settings, enable diagnostics | Translate intent into scoped port calls and projections. Keep history, preferences and health independent of transport internals. |
| Simulation service | Prepare scenario with seed, sample at index, read bounded range, close | Produce deterministic values and gaps. Same observation contract as replay. |
| Recorded source service | Prepare recording, select at time, read rows or track window, cancel, close | Own the validated timeline and index on its worker. Use a recording reader port. Expose no raw vectors to views. |
| Recording and map adapters | Open local file, stream validated-size rows, inspect image header, decode approved raster, release | File access and parsing on workers. Return domain values or bounded immutable image resources via a view-specific bridge. |
| Map service | Validate coverage, project points, build a clipped track for a viewport and time | Apply bounds and gap rules. No online provider. Return normalized geometry independent of QML. |
| Media control and engine adapters | Negotiate input, start, stop, report status, bind output and align paired replay | Follow the [media contracts](docs/MEDIA_INTERFACE_CONTRACT.md). The [media session](docs/MEDIA_ARCHITECTURE.md) owns delivery. Pixels bypass the GUI model. |
| Recording, storage and library | Admit a destination, start a branch, stop and finalize, reconcile and page the catalog | Follow the [recording protocol](docs/RECORDING_ARCHITECTURE.md). Output progress and errors remain separate from display and telemetry. |
| Preferences port and adapter | Read, validate schema, commit candidate, reset, report revision | Own small versioned local settings and atomic file replacement. Application decides when a candidate becomes active. |
| Event store port and SQLite adapter | Append event batch, request ordered page, prune, close | Maintain a bounded local event journal. Recording rows stay in their original source. SQL types stay private. |
| Platform ports and adapters | Read monotonic time, locate app storage, report host metrics and capabilities, observe local input and focus | Isolate native differences. Present unavailable capabilities explicitly. Local input is observational. |
| Diagnostics port and adapters | Count, sample interval, read aggregates, submit structured log, flush | Bound work and storage. Separate product events from diagnostic details and external qualification traces. |
| Presentation models and QML | Session status and actions, overview fields, track, health, input state, paged rows, preference draft and metrics | GUI-thread QObject properties and list models. Notify changed properties only. Keep view-local state such as scroll position in QML. |
| Composition root | Construct graph, attach views and resource bridges, initiate shutdown | Select providers for this platform, own long-lived objects and enforce teardown. No business rules. |

### Telemetry and workspace contract rules

| Operation | Inputs | Successful result and settlement |
| --- | --- | --- |
| Open | A synthetic specification or validated local source reference | A new descriptor and initial observation at zero, or a terminal load failure. Start paused. |
| Playback control | Session ID, requested action and seek time when relevant | A transition revision with the resulting state and effective cursor. A new seek supersedes an older pending seek. |
| Observe | A read-only projection consumer scoped to a workspace | Immediate current state and a revocable subscription. Releasing it cancels page queries and removes callbacks. |
| Query rows or track | Session, generation, filter or viewport revision, time window, cursor and bounded limit | An immutable page and next cursor or a bounded track. Absence of a next cursor means complete. |
| Apply settings | Candidate snapshot and expected revision | Committed snapshot at the next revision, or failure with the existing revision preserved. |
| Stop | Current session ID | Completion after release. Repeated requests observe the same stop. A stop in Idle is a successful no-op. |

Commands return either a rejection or an accepted ID. An accepted command settles as succeeded, failed, cancelled or superseded. Settle it once even if its originating view has gone away. Continuous subscriptions use revisions rather than unbounded outstanding commands.

A viewport and a session are deliberately different lifetimes. For example, the map adapter owns the decoded image resource while a GUI image provider holds a bounded read-only handle. The model publishes its resource key. Release the old handle and invalidate the QML image cache entry when replacing a map. The map port carries dimensions and coverage, never a Qt texture.

## Domain values

| Value | Fields and invariants |
| --- | --- |
| Session descriptor | Opaque session ID, source kind, fixture or schema version, optional seed, elapsed duration and capabilities. No file handles. Generate a new ID for each open. |
| Session time | Signed 64-bit integer milliseconds from session zero. Bound to the validated duration. Use monotonic deltas for progression and UTC only for event correlation. Never subtract timestamps from different clocks. |
| Observation | Sequence number, session time and optional typed values. Position is an atomic latitude/longitude pair in inclusive ranges −90…90 and −180…180 degrees. Altitude is finite metres MSL, speed finite and nonnegative m/s, heading in [0, 360) degrees and battery in [0, 100] percent. Reject NaN, infinity and overflow. |
| Timeline | Immutable, nonempty, strictly increasing validated rows or deterministic generator. Duration is the last sample time. Use upper-bound search and its predecessor. A single-row recording displays one observation and immediately ends on play. |
| Projection | Session ID, generation, revision, requested time, observation time, age, field validity and source state. An absent field has no value. A stale field retains its last observed timestamp and an explicit stale flag. |
| Map reference | WGS 84 west, south, east, north edges and pixel dimensions. Proposed first raster is north-up, equirectangular with nonzero spans and no antimeridian crossing. Reject unsupported projections. |
| Paired replay alignment | Signed offset in ms, measured clip duration, status and optional timestamp of the frame at the sink. Offset is the session time corresponding to video time zero. |
| Health and input | Metric name, origin, unit, monotonic capture time and availability. Current normalized pointer location and held controls are transient and cleared on focus loss. |
| Event and failure | Stable event ID, UTC, optional session ID and time, severity, component, machine-readable code, safe context, recovery action and request ID when relevant. No raw positions or keystrokes. |
| Settings | Performance schema, revision, profile and custom choices. Future unit and diagnostics preferences must share this port. Stored units affect presentation only. |

For the first map, normalized x is (longitude − west) / (east − west) and y is (north − latitude) / (north − south). Convert to pixel centers with width − 1 and height − 1, then apply the viewport transform once. Do not clamp an out-of-coverage coordinate to the border. Break segments at missing coordinates, out-of-coverage spans or intervals over 500 ms. Select only points at or before the cursor, including after a seek.

## Application lifetime and ownership

```mermaid
stateDiagram-v2
    [*] --> Boot
    Boot --> Shell : create root and load QML
    Boot --> Fatal : required runtime unavailable
    Shell --> Initializing : first window ready
    Shell --> Fatal : root view failed
    Initializing --> Ready : defaults or validated settings
    Initializing --> Closing : close requested
    Ready --> Closing : close requested
    Fatal --> Closing : report and unwind
    Closing --> Exited : resources released
    Closing --> Delayed : shutdown deadline exceeded
    Delayed --> Exited : owners confirm release
    Exited --> [*]
```

1. Create the GUI application first so it outlives all Qt objects. Build the root with safe defaults, inject models before loading the engine and report a missing root component as a startup failure. Launch optional I/O asynchronously. Show unavailable states until each probe completes. Enable session commands after preferences resolve or a reported fallback is chosen.
2. The root owns controllers, adapters, worker supervisors, long-lived GUI models and engine through explicit RAII. Choose one owner per object, either a parent in its affinity thread or an owning C++ handle. Mark injected objects as C++ owned. QML owns visual children and transient delegates. References into the root are borrowed and must expire first.
3. A session controller owns its descriptor, clock anchors, pending operations and cancellation scope. The source worker owns the timeline. Leaving a page cancels its pending presentation queries and releases its view resources. It does not destroy the session. Detach a video sink before the output dies and reacquire at current time when the page returns.
4. Intercept close before hiding the last window. Refuse new work, cancel telemetry, detach the display, close the recorder intake and drain accepted units while its resources and completion path remain valid. Follow the [ordered shutdown](docs/MEDIA_ARCHITECTURE.md#shutdown) before releasing the backend and closing files and SQL connections on their owners. Drain accepted events and diagnostics within a deadline. Handle a second close idempotently.
5. Deliver worker disposal while their event loops still run, request thread exit and observe completion asynchronously. Stop callbacks before destroying engine, models, controllers and providers in dependency order. Never block on a running worker in a GUI destructor. A timeout enters a visible delayed state, records the offending component and fails the shutdown gate. Never force-kill a thread or free live dependencies. A backend with no bounded cancellation requires redesign before qualification.

## Session protocol

This state machine describes simulation and CSV only. [Live lifecycle](docs/MEDIA_ARCHITECTURE.md#lifecycle) and [recording state](docs/RECORDING_ARCHITECTURE.md#recording-state) progress independently.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Loading : open
    Loading --> Active : first snapshot ready
    Loading --> Failed : invalid source
    Loading --> Stopping : cancel
    state Active {
        [*] --> Paused
        Paused --> Playing : play
        Playing --> Paused : pause
        Playing --> Ended : last sample
        Playing --> Seeking : seek
        Paused --> Seeking : seek
        Ended --> Seeking : seek or replay
        Seeking --> Seeking : new target
        Seeking --> Playing : resume
        Seeking --> Paused : hold
        Seeking --> Ended : final time
    }
    Active --> Failed : source error or timeout
    Active --> Stopping : stop
    Failed --> Stopping : acknowledge or retry
    Stopping --> Idle : released
```

- **Clock.** While playing, cursor = min(duration, anchor session time + monotonic elapsed since anchor). Sampling deadlines are hints. Derive the current cursor after a slow tick instead of replaying every missed UI update. Pause captures the current cursor and requests its exact observation. Re-anchor on resume. Simulation derives sample index from the cursor. A system resume requires explicit play after resetting the anchor.
- **Seek.** Reject out-of-bounds targets. Freeze the cursor, increment the generation, cancel obsolete work, hide stale imagery and request a new snapshot and track. Keep only the latest seek target and intended resume state. A seek from Ended holds paused unless replay was requested. Reaching the final time takes precedence over hold or resume. Replay seeks to zero and plays. Commit the cursor and observation together, clear old derived views until their matching result arrives, then resume or hold. Reject illegal commands with reasons.
- **Liveness.** Use monotonic time for operational deadlines even while paused. Proposed thresholds are 1 s without source progress while playing for a stall indication, 5 s without progress for a session failure, and 5 s for a seek result. During imports report progress, allow cancellation and fail after 10 s without progress. A stationary session clock in Paused or Ended is expected. A stop invalidates in-flight results immediately. Retry starts a new open after release.
- **Identity.** Carry session ID, generation and request ID across every asynchronous boundary. Within a generation, apply increasing snapshot revisions only. Page queries also carry a viewport or filter revision. Discard stale payloads, count them and still release their resources. A late completion can settle an old request but cannot mutate a newer session. Control acknowledgments are independent of sample delivery.

## Threads and synchronization

| Owner | Work and communication | Invariant |
| --- | --- | --- |
| GUI event loop | Application transitions, cheap clock arithmetic, model changes, input events and media facade | No disk or SQL calls, waits, frame conversions, unbounded loops or locks held over callbacks. QML and list models change only here. |
| Source worker | Cancellable chunked validation, generation, indexed lookup, row pages and track selection | Single owner of the source. Check cancellation between bounded chunks. Prioritize stop and seek over pages. Never send one queued signal per input sample. |
| Storage worker | Future event database and rotating log writes with bounded batches | Construct, access and close a named SQLite connection on this thread. Release all queries before removing the connection. Separate disk stalls from source playback. |
| Background jobs | Image decode and slow platform probes, at most two concurrent jobs and one pending per kind | Use immutable inputs and cooperative cancellation. At most one raster decode. No worker touches an item, model, native GUI handle or QPixmap. |
| Media control, callbacks and recording | Dedicated affinity, nonblocking display handoff and isolated file worker per [media ownership](docs/MEDIA_ARCHITECTURE.md#ownership-and-threads) | Keep callbacks bounded. Deliver state via revisions. Never drain on a streaming thread. |
| Qt render thread | Qt owns render scheduling | Treat scene-graph callbacks as render-thread code. Capture only small timing records. Bind the sink on its affinity thread. Never dereference GUI objects from a decoder callback. |

Use queued delivery with a receiver context for cross-thread callbacks. A QThread object belongs to its creator. Move unparented workers before opening their resources. Do not rely on queued cancellation reaching a worker stuck inside a long call. Pass a thread-safe stop token that can be checked during work. Avoid nested event loops and blocking queued connections.

| Channel | Bound and overload policy |
| --- | --- |
| Telemetry presentation | One immutable latest value per stream and one pending wakeup. Poll or publish at ≤ 30 Hz. Exchange a value handle under a short guard, release before processing. A contended GUI read defers to the next tick. Count replaced samples. No backfill burst. |
| Commands and completions | Up to 16 accepted requests per service including outstanding completions. Reject excess as busy before enqueue. Reserve a separate cancellation flag and stop acknowledgment. Settle each accepted request exactly once, including superseded requests. |
| Track, input and pages | One active and one newest pending query per view. Bound the trail and page as in the requirements. Coalesce pointer motion, process releases and focus loss immediately. Keep transient state local. |
| Events and diagnostics | 512 pending events and 1,024 log entries, each ≤ 1 KiB, with 32 slots in each reserved for errors. Batch up to 64 writes. Drop low severity first, count any loss, show history incomplete and emit one summary on recovery. Never route a storage fault recursively into the failed queue. |
| Host and timing | Poll slow metrics at 1 Hz with one outstanding request. Bound frame detail to 60 s and 7,200 samples, whichever is smaller. Use fixed histograms for longer windows. Count overflow explicitly. |

Use immutable values for small messages. Transfer ownership of larger buffers, or share a const handle only when simultaneous readers require it. Never hold a queue lock during I/O, signal emission, parsing, allocation-heavy work or shutdown. A worker never waits for GUI acknowledgment to exit.

## Runtime data flow

This diagram describes telemetry with optional paired replay. See [media flow](docs/MEDIA_ARCHITECTURE.md#data-flow) for producer-paced video and recording.

```mermaid
flowchart TB
    File[Local CSV] --> Reader[Chunked reader]
    Reader --> Rows[Validated immutable rows]
    Gen[Seed and index] --> Select[Select by elapsed time]
    Rows --> Select
    Cursor[Session clock] -->|time and generation| Select
    Select --> Slot[Latest snapshot]
    Slot --> Gate[Identity and freshness check]
    Gate --> Models[GUI models]
    Models --> Views[Workspace bindings]
    Rows --> Page[Bounded page or track]
    Gen --> Page
    Page --> Gate
    Cursor --> Align[Apply clip offset]
    Align --> Player[Playback adapter]
    Player -->|frame| Sink[Video output]
    Player -->|PTS and state| Gate
    Gate -->|counts and timing| Metrics[Diagnostics]
```

The projection contains a consistent observed time and values. Map and history read bounded slices of the generator or recorded index. Do not show a new clock label next to an old sample without its age. Source selection and UI refresh can skip intermediate samples. History queries use indexed source rows and explicit session events, never a reconstruction from coalesced UI values.

### A seek with a late result

```mermaid
sequenceDiagram
    actor User
    participant Model as GUI model
    participant App as Session
    participant Source as Source worker
    participant Media as Video adapter
    User->>Model: Seek to 8 s
    Model->>App: Seek request
    App->>Source: Select 8 s, generation 4
    App->>Media: Hide and align to 8 s
    User->>Model: Seek to 3 s
    Model->>App: Supersede request
    App->>Source: Select 3 s, generation 5
    App->>Media: Replace pending target
    Source-->>App: Result for generation 4
    App-->>Model: Old request superseded, no data applied
    Source-->>App: Result for generation 5
    App-->>Model: Publish 3 s and matching sample
    alt Current frame verified
        Media-->>App: Matching frame timestamp
        App-->>Model: Reveal video
    else Missing or timed out
        Media-->>App: Media fault
        App-->>Model: Continue telemetry with video unavailable
    end
```

### Video synchronization

For paired local replay only, the application clock remains authoritative. Live input uses its own timestamps and monotonic arrival. Never pause live input on a telemetry seek. For session time **t** and offset **o**, the requested clip time is **t − o**. For a clip starting 2 s late and a cursor at 5 s, request 3 s. Outside [0, clip duration) pause and hide the sink. An earlier clip end must not end the session.

Serialize backend seeks, retaining only the newest pending target. A Qt position change alone cannot acknowledge a seek. Associate callbacks with the active source binding, discard old frames and require an in-range timestamp near the requested time before revealing output. Never stamp an unidentifiable callback with the latest request ID. If the backend cannot distinguish operations, drain or replace its binding and verify the first frame again. On missing timestamps show synchronization unknown. During seek keep the output hidden until verified.

During normal play compare frame presentation time plus offset with the session clock using a common monotonic observation point. Proposed recovery triggers are absolute drift above 150 ms for 500 ms or no frame for 1 s while in range. Indicate loss of sync, allow one realignment per incident and throttle attempts to one per 5 s. If the adapter cannot verify alignment within 2 s, detach, continue telemetry and offer explicit retry. An unsupported codec or non-seekable backend is a capability failure. Do not force decode or copy frames on the GUI thread. Validate backend call latency and seek semantics early on both platforms.

## Platform boundary

Implement a small adapter for each platform capability that varies. Keep elapsed time, application directories and core input on portable Qt or standard library APIs where possible. Use a Windows or Linux provider for process memory, host load, graphics and media capability reporting. A probe returns a timestamped value with units or an explicit unavailable reason. Do not make an OS identifier a proxy for codec or GPU support.

Accept live input only through the [external handoff](docs/MEDIA_INTERFACE_CONTRACT.md#external-input). For file imports accept only user-selected local data. Resolve links, check the opened file identity, size and volume, and reject unsupported origins before passing a path to a backend. Reject network shares, playlists, remote references and untrusted schemes. Check for changes during import. Prefer controlled self-contained fixtures on an approved local volume where a backend must reopen a path. A file extension or a local-looking path alone cannot establish safety. Unknown volume type fails admission until [D04](DEVELOPMENT_PLAN.md#review-decisions) is resolved. Public models receive an opaque source ID and safe display label.

Map local input to transient normalized coordinates and approved control identifiers. Clear state on focus loss, suspend and removal. Keep text entry and system shortcuts out of diagnostics. On resume, recheck capabilities and clock anchors, then await explicit playback. No OS headers, native input handles or Qt objects cross into the domain.

## Configuration, persistence and observability

**Settings.** [Performance configuration](PERFORMANCE_CONFIGURATION.md) implements the preferences boundary for the first real consumer. Explicit launch override wins over validated stored preference, then Auto. Read one per-user JSON document of at most 64 KiB. Schema 2 stores the profile and requested Custom settings. Parse on a pool worker, migrate v1 in memory and write only on Apply. Preserve corrupt data before explicit reset and protect newer formats. UI and resource limits apply after commit. Renderer changes are restart-only. Background readings never change the active profile.

Apply at most one pending change. Check the expected revision, validate all fields and use atomic replacement with direct-write fallback disabled. Only a successful commit advances the revision and replaces the active immutable settings snapshot. Reject concurrent edits with a conflict. A failed save keeps the editable draft and previous active values. Store no raw input, media bytes or recent file paths.

**History.** Use SQLite in the app data directory for structured local session events. Proposed fields are a monotonic database row ID, UTC, session ID, optional elapsed time, type, severity, code and bounded safe detail. Index session, elapsed time and ID. Use parameterized, keyset-paged queries with ID as the tie breaker. Freeze a high-water ID per query so new inserts do not shift pages. If retention invalidates the requested range, flag the gap and refresh. A stored session ID alone never authorizes reopening files.

Use one writer, short transactions and a schema version. Prefer rollback journaling for a single connection. Enforce a 32 MiB database via page-count limit, budget 33 MiB for the rollback journal and limit settings, history, logs and their temporary storage to 80 MiB. The [recording store and catalog](docs/RECORDING_ARCHITECTURE.md#storage-admission) have separate limits. Include journal overhead in disk checks before writes. Decline an operation if the bound cannot be kept. Prune before writes and handle a full database explicitly. If rollback, migration, disk space or integrity checks fail, stop history writes, preserve data and expose the failure. Do not delete user data during recovery. Never store sampled telemetry or video in this database.

**Diagnostics.** Distinguish durable product events such as open, pause, seek, stop and failure from diagnostic output such as latency, buffer utilization and backend state. Use bounded structured logs with UTC, monotonic offset, severity, category, session, generation, request ID and stable code. Allowlist context, redact paths, suppress repeated messages with a count, and keep raw user input, coordinates and video out of logs. Aggregate counters independently of the panel. Sample heavy probes only when enabled. A full disk must still leave a visible in-memory fault. Keep external qualification traces separate and opt-in.

## Failure and recovery contract

Return a typed success value or a failure carrying category, stable code, safe parameters, affected operation, retryability and recovery action. Cancellation and supersession are terminal outcomes distinct from faults. Convert native errors at adapter boundaries, translate user-facing text in presentation and record the failure once at the responsible use case. No exceptions cross a Qt callback or worker boundary. A receiver that no longer exists cannot prevent release or cancellation.

| Failure | Observable behavior | Recovery |
| --- | --- | --- |
| Missing required Qt runtime or root QML | Report fatal startup error through available platform channel and exit unsuccessfully | Fix package and relaunch. Never present an empty operational view. |
| Bad source, stall or source seek timeout | Freeze or clear affected data, label failure and stop advancing | Cancel outstanding work, release, return to Idle and allow a different source. |
| Missing field or time gap | Mark unavailable or stale with timestamp, break track | Recover on a valid observation without manufacturing samples. |
| Recording or catalog failure | Keep View running. Distinguish incomplete, failed and saved but unindexed. | Follow [recovery rules](docs/RECORDING_ARCHITECTURE.md#recovery). |
| Missing map, video, metric or input capability | Disable just the affected surface, explain reason | Retry explicitly after a local file or capability change. |
| Storage unavailable, incompatible or full | Retain last committed preferences, signal incomplete history and count loss | Preserve original data. Recheck on explicit retry. Never claim a save succeeded. |
| Busy, cancellation, duplicate close or late callback | Return the appropriate result and update counters | Coalesce where permitted, let callers retry busy commands and keep stop available. |
| Shutdown overdue | Show delayed component and record an unsuccessful gate | Continue safe cleanup. Reproduce under supervision before release. |

## Verification and design risks

[Tests](TEST_STRATEGY.md) cover the contracts and state transitions. [Measurement protocols](PERFORMANCE_BUDGET.md) distinguish rendered frames from on-screen presentation. The [decision register](DEVELOPMENT_PLAN.md#review-decisions) identifies choices that should wait for evidence.

| Risk before implementation | Early check and response |
| --- | --- |
| A session controller accumulates all feature logic | Review command ownership at each slice. Keep the clock and transitions in session policy, projection, media, storage and metrics behind separate consumers. |
| GUI handles appear asynchronous while their backend calls block | Measure open, stop, seek, sink detachment and teardown on each backend. Require an affinity-safe alternative if calls miss the input budget. |
| Shared Qt process cannot contain a hung or crashing decoder | Restrict formats and use trusted local fixtures first. Run malformed-input and watchdog tests. Revisit isolation through an ADR if recovery cannot meet the gate. |
| Untagged media callbacks or queued results reveal future data | Exercise reversed completions, stale bindings and seek storms with marked frames. Fail closed on unverifiable correspondence. |
| A small compressed input allocates excessive memory | Bound decoded footprint, validate dimensions before decode, prevent concurrent replacements and measure peak CPU and GPU memory. |
| A noisy source floods the Qt event loop or starves close | Saturate each channel and measure pending work, admission failures, GUI heartbeat and stop latency. |
| Map projection, local-file checks or timing semantics vary by platform | Use grid, symlink, URL, suspend and offset fixtures. Reject ambiguous input. Document limits of local filesystem detection on mounted network volumes. |
| Desktop success masks embedded constraints | Measure an actual board, display path and decoder before promising frame rate or introducing ARM-specific optimization. |

See [ADR 0017](docs/adr/0017-desktop-development.md) for the opt-in desktop window policy, the Windows CRT and native file boundaries, and platform-specific packaging decisions.

The optional native vector-map foundation and its render-thread boundary are documented in [ADR 0021](docs/adr/0021-optional-native-map.md).

[ADR 0022](docs/adr/0022-live-position.md) describes the single live position store, source selection and read-only gateway boundary.

[ADR 0023](docs/adr/0023-offline-map.md) separates map reachability and ambient cache state from aircraft communications and future regional archives.
