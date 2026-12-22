# Media architecture

## M17 · RTSP over interleaved TCP

The [network adapter](M17_NETWORK_VIDEO.md) adds explicit, trusted, anonymous H.264 input to the current single-owner graph. LocalSource still owns only local handles. No file or camera parameter accepts a network address. Read the [verification report](M17_VERIFICATION.md) for the exercised subset. Earlier proposed constraints on remote acquisition are superseded only for this adapter.

## M16 implementation

Acquisition remains in LocalSource and Pipeline. Container length checks precede graph creation on the playback worker. At natural single-track EOS compare the last timestamp plus supplied buffer duration in stream time against a positive queried duration. Allow 2 ms rounding. Ignore aggregate duration for known extra tracks. A requested Stop is an intentional interval. A missing duration supplies no timeline proof. [Recording](RECORDING_ARCHITECTURE.md) owns complete readback and pressure handling. [Source policy](MEDIA_INTERFACE_CONTRACT.md) and [telemetry](TELEMETRY_INTERFACE_CONTRACT.md) evolve independently. Rendering and ordinary workspace navigation have no authority over file publication.

The [15.1 desktop adapters](../PLATFORM_COMPATIBILITY.md#capability-and-ownership-boundaries) add an experimental Windows path behind the same source, session and output interfaces. Linux remains the exercised implementation.

**M06–M10 implementation boundary.** [Local preview](MEDIA_FOUNDATION.md#implemented-path) now exercises source admission, one asynchronous session, a latest-frame bridge and a Qt Quick surface in a separate target. The [decision](adr/0011-local-video-prototype.md) defers production backend selection. The [implemented writer](RECORDING_ARCHITECTURE.md#implemented-path) and detachable presentation callback now have separate lifetimes. The source is shared until the recording tap. The preview inbox, output graph and storage failure paths are independent after that point. M07 uses one private raw copy and a separate transcode pipeline. Encoded remux, multi-generation surface handling and a recovery catalog remain proposals.

**M10 observation.** [Engineering](DIAGNOSTICS.md) resizes the existing surface into a preview. It records swap cadence and texture progress separately, reads source and recorder counters and observes state changes. GStreamer stays inside the existing adapter. The active tracers and tagged factories come from inspection on a worker. No second decoder or recording stream is created. [ADR 0015](adr/0015-engineering-observation.md) defines the separation between application and device evidence.

**Window integration.** The optional `gcs` executable composes [LiveController](../src/app/live/LiveController.cpp) and a typed model on the GUI thread. One session owns source and recorder. A single-thread playback executor isolates the long wait from short Qt Concurrent jobs. The window owns a native video child. Hidden workspaces retain the session and stop feeding that child. The model receives transitions and coalesced capture updates. The media path never requires a QML signal for each frame. Shutdown waits for session release and the last disk query. [ADR 0013](adr/0013-live-view-binding.md) explains lifetime and resource trade-offs.

**M09 library.** The [library service](../src/services/media_library/Library.cpp) receives verified revision metadata from recording. Its GUI controller supplies one model page and registers a bounded poster provider. Inspection uses a single preroll on the same backend. Seeking replaces the current session graph and sends an accurate flush seek before resuming. See the [decision](adr/0014-media-library.md).

**M05 proposal with M05.1 embedded constraints.** The [repository assessment](../ARCHITECTURE.md#repository-review) describes the working software. This document defines the proposed additions. [Interface contract](MEDIA_INTERFACE_CONTRACT.md) · [Recording](RECORDING_ARCHITECTURE.md) · [Engine evidence](MEDIA_COMPATIBILITY.md) · [Measurement](PERFORMANCE_BUDGET.md)

## Design decision

One process hosts a media session, one replaceable engine, an optional display binding and a separately controlled writer. A session can receive video with no telemetry and can remain active with no visible surface. A slow recorder must lose recording capability before it can stall the picture. Keep two kinds of traffic separate.

- **Control.** GUI-owned C++ controllers authorize commands, own state transitions and publish small revisions. Workers return acknowledgments, diagnostics and errors. Only the composition root selects implementations.
- **Samples.** After negotiation, an adapter transfers bounded leases to engine-owned consumers. Decoded frames go to a C++ rendering bridge. Recording consumes its own branch upstream of any preview discard or overlay. No per-frame model property, QML signal, event bus or telemetry polling.

## Embedded media path

**Design only.** Use a local synthetic generator, a rights-cleared recording or an approved local camera adapter. No transport implementation, pipeline, camera opening or codec dependency enters M05.1. Compare combinations on the [reference platform](../EMBEDDED_OPTIMIZATION_GUIDE.md#reference-and-evidence) and on supported desktops.

1. Record the actual Qt Quick rendering API and device, engine, driver, decoder and encoder, negotiated dimensions, bit depth, color, memory type and synchronization path. Check both hardware directions independently via documented platform and engine interfaces. Compare the same workload with a known software path under supervision. Require negotiated element and driver evidence before declaring acceleration. No private Qt interop.
2. Prefer one decode for presentation and a compatible pre-decode remux branch for recording. Reuse original samples, avoid redundant scaling and color conversion, and enumerate explicit and hidden copies through display and writer. Share only when importer, pool, synchronization and release guarantees hold. Otherwise qualify a bounded copy path or decline that capability.
3. Apply [queue ceilings](MEDIA_INTERFACE_CONTRACT.md#bounded-delivery) to simultaneous consumers. Measure pool residency and temporary conversion peaks against [E03 and E08](../PERFORMANCE_BUDGET.md#embedded-gates). Avoid buffering an entire clip. A visibility change can suspend display-only processing after a proven re-entry point. Preserve the source and all samples required by an active writer. Report overload explicitly.
4. Consume the shared [performance configuration](../PERFORMANCE_CONFIGURATION.md) for discretionary work only. Report actual negotiated media capabilities separately. Defer disruptive changes through finalization. Keep the negotiated resolution, frame rate, precision, timing and recording mode stable. Never mask a thermal or resource failure with a quality downgrade. Expose unsupported operations and retain the last verified artifacts. Validate external storage with [volume admission](RECORDING_ARCHITECTURE.md#storage-admission) and sustained write tests.
5. Collect bounded stage counters in normal mode. Activate optional probes only with a consumer, subject to the [profile limits](../EMBEDDED_OPTIMIZATION_GUIDE.md#launch-profiles). Qualify battery and thermal cost under sustained preview plus recording. Missing power, GPU or thermal evidence stays unverified.

## Data flow

```mermaid
flowchart TB
    Provider[Approved local provider] --> In[Source adapter and admission]
    In -->|timed units| Split[Engine ingress]
    Split -->|encoded or raw| Dec[Decode as needed]
    Dec --> Latest[Latest display frame]
    Latest --> Surface[Qt Quick surface]
    Split -->|compatible encoded units| Gate[Bounded recorder intake]
    Dec -->|raw before display discard| Gate
    Gate --> Writer[Mux or approved encode and mux]
    Writer --> File[Local staging file]
    File --> Commit[Verify and publish]
    Commit --> Index[Media catalog]
    User[Touch intent] --> Control[GUI controllers]
    Control -.-> In
    Control -.-> Gate
    Control -.-> Surface
    Split -.-> Metrics[Aggregated diagnostics]
    Latest -.-> Metrics
    Writer -.-> Metrics
    Metrics -.-> Control
    Control --> Models[State and actions]
    Models --> UI[Status and overlays]
```

Solid sample paths to the recorder are alternatives selected once at admission. Dashed edges carry control or observations. With encoded pass-through, split before decoding. With approved raw recording, fork before any display scaling, late-frame discard or overlay. A shared decode fault can affect both users of raw frames. An independent encoded branch may continue through a display decoder fault only when its input integrity can still be proved. No hidden change of mode mid-file.

## Module layout

Use the proposed tree incrementally. Directories describe responsibility. Create files and targets with a runnable consumer. The current checkout, module identifiers and includes stay valid.

| Location or proposed extension | Responsibility and public boundary |
| --- | --- |
| `src/domain/media` | Pure C++ descriptors, checked timestamp math, limits, stream and recording state values. Extend `gcs_domain`. |
| `src/contracts/include/gcs/contracts/media` | Application-owned ports and results in `gcs_contracts`. This fulfills the proposed `application/interfaces` role without two competing interface trees. |
| `src/application/media` | Extend `gcs_application` with distinct session and recorder decisions, authorized commands, deadlines and snapshot reduction. Share no engine implementation. |
| `src/app` | Retain `gcs` and `gcs_bootstrap`. Select factories by explicit configuration, inject C++ models and connect the output bridge. Only the executable wires concrete adapters. |
| `src/services/multimedia/sources` and `sessions` | Adapt a paced fixture or supplied producer to the input contract. Execute the negotiated session on its owner. No second policy state machine. |
| `src/services/multimedia/backends/{gstreamer,qt}` | Optional leaf targets. Own discovery, codec and clock mapping, branch setup, native handles, bus and teardown. Expose capabilities and factories. |
| `src/services/multimedia/presentation` | Output adapter, frame lease, conversion or texture transfer and detach fence. Engine-specific code stays in private adapters. Only a narrow Qt Quick visual endpoint reaches the shell. |
| `src/services/multimedia/{recording,diagnostics}` | Recorder branch, mux and drain protocol. Independent stage counters and timing histograms. |
| `src/services/{storage,media_library,logging,diagnostics,settings}` | Admission and quota policy, catalog use cases, bounded logs, aggregate health, validated preferences. Use existing shared policy where possible. |
| `src/infrastructure/{platform,filesystem,persistence}` | Device capabilities, clocks, local volume identity, file operations, durability and SQLite. Each adapter implements its application port. |
| `src/presentation/viewmodels` | Extend `gcs_presentation` with GUI-affine media, recorder, library and metrics projections. Keep `SessionModel` responsible for telemetry. |
| `ui/screens/{LiveView,MediaLibrary,Engineering}`, `ui/components/{video,recording,overlays}` and `ui/themes` | Proposed organization as screens arrive. Reuse `src/shell`, `Arkabotics.Shell` and one theme. Add QML via `qt_add_qml_module` and stable resource aliases. Any later move must preserve imports and deployment tests. |
| `tests/{unit,integration,multimedia,fault_injection,ui}` | New tests by layer alongside existing CTest entries. Keep the original test fixtures and QML import setup. |
| `benchmarks/{media_samples,workloads,scripts,results}` | Versioned generators, provenance and hashes, schedules, tools and compact reports. Keep licensed clips, large artifacts and machine-local traces outside Git. |

### Dependency direction

Arrows mean permitted imports or links. Proposed targets are illustrative. The existing core-only configuration must continue to build without Qt or a media SDK. Build optional targets **after** that boundary.

```mermaid
flowchart TD
    Root[gcs composition] --> Boot[Bootstrap and shell]
    Boot --> VM[Presentation models]
    Boot --> App[Application policies]
    Root --> Service[Session and storage services]
    Root --> Output[Qt Quick output bridge]
    Root --> Backend[Selected engine adapter]
    Root --> Infra[File and catalog adapters]
    App --> API[Application contracts]
    VM --> API
    Service --> API
    Infra --> API
    Output --> API
    Backend --> API
    API --> Domain[Domain values]
    Backend --> SDK[Private engine SDK]
    Output --> Quick[Public Qt Quick]
    Infra --> Platform[OS and SQLite]
```

A runtime injection connects matching producer and output endpoints. A shared native handle or private interop type belongs inside a single adapter target if required. Never tunnel pointers through a domain value. Backend-free tests substitute the entire endpoint. No QML import of a particular sink plugin in the shared shell. An adapter needing a public plugin item must instantiate and own that integration behind the visual endpoint and prove packaging and affinity. Reject a path requiring Qt private headers, QRhi internals or undocumented texture access.

## Lifecycle

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Opening : admit open
    Opening --> Priming : negotiated
    Priming --> Running : first valid sample
    Running --> Stalled : input silent
    Stalled --> Running : valid continuous input
    Running --> Priming : accepted format change
    Stalled --> Priming : resync required
    Opening --> Failed : rejected or timeout
    Priming --> Failed : no usable input
    Running --> Failed : fatal engine fault
    Stalled --> Failed : deadline
    Opening --> Stopping : cancel
    Priming --> Stopping : cancel
    Running --> Stopping : stop or end
    Stalled --> Stopping : stop
    Failed --> Stopping : release
    Stopping --> Idle : all owners released
```

- Open settles at first valid accepted sample. A separate **display** state tracks Detached, Waiting, Visible, Stale or Unavailable. Successful input cannot by itself establish a visible picture. A live end triggers a controlled stop and an interrupted-recording outcome. Expected file end follows replay policy.
- Proposed monotonic watchdogs use a 5 s open deadline, 500 ms without input for Stalled and 5 s without progress for failure. Independently, a bound surface without a fresh frame for 500 ms suppresses the previous image and labels the cause. A 5 s decoder stall revokes that output and offers retry. Page absence suspends only the display watchdog. A timer firing late cannot extend a deadline.
- On discontinuity, revoke old-format delivery, close the affected recording as interrupted, invalidate the binding, flush obsolete decoder state and renegotiate within 5 s. Resume only at an independently decodable boundary. Reject unsupported changes visibly. A fatal error latches its cause through cleanup. Retry opens a new identity after release.
- The [recorder](RECORDING_ARCHITECTURE.md#recording-state) has a separate state machine. A display-only discard leaves it untouched. A gap before the split invalidates the recording. If the decoder alone loses data, end any raw recording that depends on it. Start only in Running with proven capability. Leaving View detaches only the surface. Avoid stopping shared decode while a raw writer consumes it. A telemetry seek or pause never operates on live input.
- In paired replay, use [signed offset and seek rules](../ARCHITECTURE.md#video-synchronization). Suppress old frames until a matching timestamp is verified. Standalone clip review uses its media timeline. A user must stop recording before replacing a live session with a clip.

## Ownership and threads

| Owner | Lives there | Allowed cross-thread handoff and end of life |
| --- | --- | --- |
| Root and GUI thread | Controllers, command IDs, immutable state revisions, view models, QML engine and visual hosts | Queue short intents and consume bounded completions. Close admission before teardown. C++ objects outlive borrowed QML references. No codec, file, SQL or thread waits. |
| Session execution context | Input adapter and engine control objects per open | Construct, transition and destroy on one owning event loop. A GStreamer adapter owns a serviced GLib context and bus watch. Qt objects use their affinity event loop. Any operation constrained to the GUI needs measured bounded dispatch. |
| Provider and engine streaming threads | Short-lived sample references and per-stage counters | Validate, try a bounded handoff, then return. No file writes, graph changes, blocking sends or model access. Queue graph changes to control. Disconnect callbacks and wait for in-flight leases on owners. |
| Qt Quick GUI and render contexts | Host item on GUI, scene-graph resources on render context | Bind by token. Consume latest eligible frame via supported APIs. Schedule render resources for destruction in the correct context on invalidation, including context loss. Signal fence completion asynchronously. |
| Recording worker | Own mux, encoder when approved, output handle, byte counts and closing sequence | Separate bounded ingress. Stop admitting first, then drain and close on owner. A blocked recorder cannot retain the display pool. |
| Storage and catalog workers | Volume checks, file publication and reconciliation, single-writer SQLite connection | Queue bounded operations. Do not share the file handle across concurrent writers. Open and remove database connection on its owner. Slow indexing must not serialize recording writes. |
| Diagnostics collector | Fixed counters and periodic summaries | No per-frame allocation or synchronous logging. Sample aggregates at 1 Hz. Keep critical events independent of periodic summaries. |

Use move-only leases or bounded immutable shared ownership. Prefer a single producer and consumer per handoff. Synchronize publication and consumption with a short guarded exchange or acquire/release semantics. Never call out under a lock. A stop token and reserved completion slot remain available at saturation. Shutdown drains control completions even after GUI subscriptions are revoked. Global registries inside an SDK must have a documented owner, initialization order and teardown test.

## Presentation and operations

- A GUI-owned media model publishes source kind, phase, display state, supported actions and safe reason. A separate recorder model publishes availability, pending or active state, elapsed time, remaining capacity estimate when known and last outcome. A paged library model publishes item IDs and safe fields. The engineering model publishes snapshots. Commands go through C++ admission, including after a disabled control becomes stale.
- Keep the six destinations and [M04 controls](DESIGN_SYSTEM.md). Place the video surface behind instrumentation in View. Retain the recording indicator and stop affordance in the persistent header. Preserve [touch and scale gates](../PRODUCT_REQUIREMENTS.md#quality-and-resource-requirements). No QML timer for elapsed time, source decisions, writer lifecycle or error recovery.
- Prioritize imminent storage loss or output failure, then stale video, then degraded diagnostics. Use text and an icon with semantic color. Coalesce repeats by key, keep concurrent faults available in details and never clear recording state on dismiss. In a media-free build keep the existing labeled demo and explicitly identify unavailable media operations.
- Load a versioned immutable configuration with backend preference, approved source and volume IDs, allowlisted profiles, bounds and diagnostic level. Validate before use. Apply engine, format or volume changes only on the next idle open. Use the [settings transaction](../ARCHITECTURE.md#configuration-persistence-and-observability). Persist no live handles, pipeline text, raw paths or automatic recording intent. Missing storage config disables recording only.
- Separate counters for offered, rejected, decoded, replaced, submitted, confirmed presented if observable, written, lost and late arrivals. Report queue high water, pool usage, errors, write latency, remaining bytes and active backend, plugin, render and memory path. Use the [error envelope](MEDIA_INTERFACE_CONTRACT.md#errors-and-recovery) and bounded redacted logging. A sink callback cannot confirm scanout.

## Shutdown

1. On close, suspend or explicit session stop, reject new starts, cancel pending open, signal stop out of band and keep a visible progress state while the GUI loop runs. A repeated request joins the existing stop.
2. Fence new sample delivery and seal the recorder at its last accepted sequence. Invalidate the surface binding. Keep the retiring session, leases and recorder completion route alive. Cancel telemetry and page work independently on application close.
3. Drain the recorder and publish or classify output. Detach the display and retire outstanding render resources concurrently where independent. Release source and engine resources after dependent branches and callbacks acknowledge quiescence. Remove watches before disposing their contexts.
4. Settle operations, persist or defer metadata explicitly, close storage, flush diagnostics within bounds and observe worker exit asynchronously. Destroy the QML engine before its injected models. Exit only after all owners acknowledge. On resume re-probe and require explicit start.
5. On a missed deadline show the overdue owner, preserve incomplete output and fail the gate. Never join indefinitely on GUI, forcibly destroy a live thread or mark a blocked writer released. An uninterruptible third-party call is a process-wide risk. Require a different adapter or a reviewed process boundary before qualification. A forced OS exit uses [restart recovery](RECORDING_ARCHITECTURE.md#recovery).
