# Media interface contract

## Current acquisition policy

[SourcePolicy](../src/domain/include/gcs/domain/media/SourcePolicy.h) separates intrinsic source behavior from Backend::inspect plugin availability and negotiated Format. Only local clips seek or end normally. A camera or test producer ending without cancellation interrupts the session. The only URL input is [Network](M17_NETWORK_VIDEO.md), a validated RTSP endpoint with bounded latency and retry count. Encoded recording remains reserved. A future provider must offer an opaque source ID, live or finite semantics, representation, codec, dimensions, time base, discontinuities, release rules and recording compatibility before opening. Adapt it behind Backend::run and Submit. Do not transfer its sockets, native handles or buffers into presentation models.

Use the media session ID for all deliveries. Replace a pending display frame only after recorder admission. A fresh sample requires Running, monotonic age in [0,500 ms) and a current identity. Stalls at 500 ms invalidate display and block new capture. Five seconds without data initiates teardown. Shutdown must interrupt waits, retire callbacks and release leases before a new open. A future source must propagate terminal failures through Failure with stage and retryability. Current recording requires explicit raw transcode consent.

The current finalized-clip subset requires a finite WebM Segment immediately following the EBML header, or up to 4,096 explicit-size top-level MP4 boxes including moov and mdat. Unknown lengths, streaming containers and ambiguous layouts fail closed. These checks cannot detect every internally rewritten, concealed or multi-track loss.

**M06 preview subset.** [Source and lifecycle behavior](MEDIA_FOUNDATION.md#state-and-recovery) implements one open identity, a fresh callback channel for each run, one fixed format and binding, and an explicit stop path. Accepted frames carry output layout, aspect, timing and a local arrival time. Missing PTS stays absent. The private backend delivers immutable CPU images separately from snapshots. A format change fails the run. Full operation settlement, explicit format and binding generations, encoded unit access and native surface contracts are still pending.

**M07 commands and notification.** The Qt-free [RecordingControl](../src/contracts/include/gcs/contracts/VideoRecording.h) accepts start and idempotent stop on the application thread. Read [CaptureState](../src/domain/include/gcs/domain/media/Capture.h) on that owner, copying it across asynchronous boundaries. An immediate refusal reports the cause unless an existing operation is busy, in which case its state wins. Observe `Recorder::changed` for coalesced updates, `published(Artifact)` for the library and `settled` for release. Count one event per verified file, never one per observer or per rendered frame. A controller may hide the surface with `setDisplay({})` without ending the session. `Session::stop` closes both owners and `Session::settled` is the application shutdown fence. [Storage and writer ports](../src/services/multimedia/include/gcs/media/RecordingPorts.h) are service-internal. They must quiesce all disk callbacks before release.

**M08 window contract.** [LiveModel](../src/presentation/include/gcs/presentation/LiveModel.h) exposes formatted source, recording, storage and session-library properties on the GUI thread. Rate is negotiated with the source and unknown rate remains explicit. The timer counts accepted duration. M09 supersedes the recent list. Only a publication receipt grants deletion eligibility. Play resolves a visible row to a revalidated local clip. The controller guards start, stop, retry and selection against session state. A hidden host clears its visual binding content and skips uploads. The session still receives samples. Display failure during recording permits a display retry without switching sources. A failed disk observation leaves recording unavailable until refreshed. It never invents a capacity.

**M10 observer contract.** The adapter supplies optional `Format::hardwareDecodeUsed` only for an identified path. A tagged decoder factory is an inventory entry. The render endpoint shares a read-only atomic texture counter. Application observers receive no pixels. [Engineering summaries](DIAGNOSTICS.md#measurement-boundaries) use nominal automatic rates of at most 1 Hz. Explicit manual samples and lifecycle edges are separate. Export is a local snapshot operation outside the recording store.

**M09 library contract.** [Page and item values](../src/contracts/include/gcs/contracts/Library.h) carry relative names, revision, millisecond times and metadata. The application resolves selection tokens against that page. The worker checks the catalog and file again before acting. Late pages are discarded after closure or supersession. The local input adapter checks the revision on the opened descriptor. A release on the timeline submits one bounded millisecond offset through the existing session replacement path. The displayed position follows decoded PTS at roughly five updates per second. See [storage policy](MEDIA_LIBRARY.md).

**M05 draft · technology-neutral behavior.** These tables are contracts for tests and implementation review. No binary plugin ABI, source transport, wire format or engine type is prescribed. See [ownership](MEDIA_ARCHITECTURE.md#ownership-and-threads) and [storage](RECORDING_ARCHITECTURE.md).

## External input

For providers other than the M17 RTSP adapter, the application starts at an approved **local producer handoff**. The provider supplies a capability offer, complete sample boundaries or an explicitly negotiated parser, timing information, release rules and terminal events. Transport, packet recovery, upstream encoding, connectivity and device control are external. Do not accept a URL, a pipeline expression or an arbitrary device path as a media descriptor. A trusted local file adapter may demultiplex a self-contained fixture internally under the existing [file policy](../ARCHITECTURE.md#platform-boundary).

1. Probe without starting delivery. Exchange a versioned descriptor and supported combinations. Select exactly one compatible representation, clock, memory path and limit set. A capability is a tested combination of input, decoder, rendering API, writer and platform. Mere plugin presence establishes no combination.
2. Validate the selected descriptor and calculate all sizes with checked arithmetic before allocating. Reject unknown required fields, conflicting strides, unsupported memory ownership, unsafe bounds and ambiguous framing. A display-only negotiation can succeed with an explicit reason why recording is unavailable.
3. Bind a revocable consumer and start delivery. The producer is responsible for pacing a live feed. Only an agreed pull source may be slowed. A live producer must tolerate bounded rejection. One adapter serializes concurrent producers or rejects that capability.
4. End with an ordered end, discontinuity or failure event. Cancellation closes admission immediately. The provider must acknowledge no new callbacks and honor outstanding leases until returned. Missing release guarantees disqualify the adapter.

## Domain vocabulary

| Value | Required semantics |
| --- | --- |
| Identity | Opaque media session ID unique per open, increasing format generation, per-attachment binding ID, recording ID per attempt, operation ID per accepted command, revision per published state. Never reuse a live identity. Use separate telemetry IDs. |
| Stream descriptor | Contract version, safe source ID, live or seekable kind, representation, coded and visible size, pixel aspect ratio, orientation, color primaries, transfer, matrix, range, optional nominal rational rate, clock domain, memory capabilities, maximum unit size and outstanding leases. Unknown values are explicit. |
| Encoded variant | Codec and profile identifiers, framing, bounded initialization data, independent-access and dependency information, decode order, time base and permissible reordering. Admit only supported configurations. Container compatibility is a separate recorder check. |
| Raw variant | Pixel layout, bit depth, plane count and offsets, per-plane stride and accessible length, alignment and synchronization requirements. Validate crop, row sizes, subsampling and total addressable bytes. Never assume tightly packed RGB or CPU-readable memory. |
| Sample envelope | Session, generation, increasing arrival sequence, monotonic local ingress ns, optional presentation timestamp (PTS), decode timestamp (DTS), duration and flags for corruption, random access and discontinuity. The payload lease is private to the service path. |
| Lease | Immutable payload with validated byte extent, read permissions, fence and exactly-once release on the designated owner. For native surfaces negotiate importer, memory type, device identity, synchronization and release context. Reject incompatible import or explicitly select a measured copy path. |
| Capability report | Backend and version, combinations for preview, paired seek, encoded remux or raw encode, supported output profiles, limits, cancellation and timing evidence. Include per-operation unavailability reasons. |
| Snapshot | IDs, revision, phase, permitted actions, display freshness, optional recording progress, capability summary and structured error. No frame, Qt object, native pointer, absolute path or backend exception. |

### Timing and validity

- Express media times as signed 64-bit ticks with a positive rational seconds-per-tick. Rescale using checked wide intermediate math, round to nearest ns with ties away from zero and reject overflow. Preserve original ticks for muxing. Use the same monotonic clock for local deadlines and latency. UTC records provenance only.
- Sequence identifies delivery order within a generation. Use a new generation on every reconfiguration, even if the previous format returns. PTS can reorder. Validate DTS in decode order when required. Never sort by PTS before decoding. A duplicate sequence is rejected. A gap increments a counter and invokes dependency recovery. A timestamp reset or clock-domain change starts a new generation. Prevent wrap by ending the generation.
- A missing timestamp is distinct from zero. Permit arrival-paced raw preview only when negotiated and marked timing unknown. An encoded adapter must prove safe ordering. If provider sequence is unavailable, assign local sequence, label its scope and report upstream loss as unknown. Disable time-sensitive recording and verified synchronization if required timing is absent. Never infer upstream latency from unrelated clocks.
- Preserve aspect, orientation and color according to negotiated metadata. Explicitly report an unverified color interpretation, reject unsupported transfer functions when correct display is required and never silently claim HDR support. Do not show a corrupt picture as current.

## Ports and settlement

These are application-owned operations. The service-side sample consumer and visual endpoint are narrow private bindings. Implement only the capabilities used by a slice.

| Port | Request | Successful completion and invariants |
| --- | --- | --- |
| Media source | probe, open with selection, deliver, end, cancel, close | Supply negotiated descriptor and ordered unit or event callbacks. Close confirms callback quiescence. The provider has no access to UI state. |
| Backend | inspect, prepare, start, flush, optional seek, stop, release | Report actual supported paths, ready or typed failure, bounded progress and release. Map native callbacks to the creating context. |
| Session | open, stop, retry, observe | Open completes on first usable input. Stop acknowledges retired resources. Replay-only actions reject live sessions. |
| Display | attach binding, submit eligible frame, invalidate, detach | Attach acknowledges a usable endpoint. First frame and real presentation evidence are separate observations. Detach retires old leases and resource references. |
| Recording | request start with output policy, seal, finish, observe | Active requires a reserved output and first accepted independently decodable unit. Stop settles with the [file outcome](RECORDING_ARCHITECTURE.md#publication). Never wait for a GUI subscriber. |
| Storage | inspect, reserve, create staging, sync, publish without replacement, release | Return a scoped reservation and opaque artifact ID. Revalidate identity and headroom. Release reservation once on every path. |
| Library | upsert verified descriptor, query page, inspect by ID, reconcile | Return a committed revision or deferred-index status. Order by creation UTC then ID. Immutable page of at most 200 entries with continuation. |
| Diagnostics | report fault, accumulate counter, read summary | Bounded totals and high water by stage and identity. Indicate unknown metrics, overflow and snapshot time. |

Commands from any view enter the same GUI-owned reducer. Reject immediately with reason or return an accepted ID. An accepted request settles exactly once as succeeded, cancelled, superseded or failed. A subscription is revocable. A sample is not a command. Its synchronous admission result is consumed, rejected with reason or replaced for display. Transfer ownership only on successful admission. All other paths release on the producer side.

Match every callback to its session and applicable generation, operation, binding and recording IDs. Discard stale payloads and count them. Still deliver a retiring owner's release acknowledgment to that owner. If native callbacks cannot be tagged, bind a fresh receiver per generation or prove a flush fence before reuse. A fabricated current ID on a late callback is invalid.

```mermaid
sequenceDiagram
    participant UI as GUI controller
    participant S as Session owner
    participant V as Display bridge
    participant W as Recorder
    UI->>S: Open A with negotiated profile
    S-->>UI: A running
    UI->>V: Attach A binding 1
    UI->>W: Start R for A
    W-->>UI: R active
    UI->>V: Detach binding 1 on page change
    S-->>V: Late frame for binding 1
    V->>V: Release without display
    UI->>V: Attach A binding 2
    UI->>W: Stop R
    S-->>V: Current frame for binding 2
    W-->>UI: R finalized or explicit fault
    UI->>S: Stop A
    S-->>UI: A released
```

## Bounded delivery

Proposed starting limits for the [reference workload](PERFORMANCE_BUDGET.md). Apply the first bound reached. Include native queues and driver buffers in the reported inventory. A hidden unbounded queue disqualifies a path.

| Channel | Proposed bound | At capacity |
| --- | --- | --- |
| Descriptor and units | Initialization ≤ 64 KiB, encoded unit ≤ 4 MiB, raw frame ≤ 16 MiB, visible area ≤ 1920 × 1080 and coded extent ≤ 1920 × 1088 for the initial landscape profile, allowing vertical codec padding | Reject incompatible offer before allocation. Validate actual lengths again on delivery. A new profile requires a new bound. |
| Ingress to decode | 8 units, 16 MiB or 150 ms queued residence | Drop superseded independent raw samples. On compressed dependency loss reset to a verified random-access point with required headers. Signal discontinuity. Never discard arbitrary dependent units and continue as healthy. |
| Decoded display | One pending latest frame plus one presenting lease, one queued wakeup | Exchange pending handle, retire the displaced lease safely and count replacements. Never overwrite a frame in use. Track extra compositor and decoder pool memory separately. |
| Recording handoff | 32 units, 32 MiB or 500 ms queued residence, whichever comes first. Private credits including in-flight work. | Close branch admission, report overload and attempt incomplete finalization. No silent gaps, unbounded wait or retention of the last display credits. |
| Commands | 16 requests per service including undispatched completions, separate stop slot and cancellation flag | Reject excess before admission. Repeated stop returns the existing operation. Stop takes priority over a racing start. |
| Model delivery | One latest snapshot plus one wakeup per model. Progress ≤ 10 Hz, diagnostics ≤ 1 Hz. Terminal actions use reserved completions. | Replace outdated progress. Count coalescing. Do not lose a fault or completion when a page disappears. |

Enforce residence with monotonic deadlines even when no further sample arrives. Queue limits bound queued work. A blocked native call still needs a separate watchdog. A raw 1080p RGBA frame occupies about 7.91 MiB before padding. The byte cap can therefore engage far earlier than the time limit. Verify each pool's high water under simultaneous pressure.

## Errors and recovery

Each failure carries stage, stable code, severity, relevant IDs, monotonic time, retry classification and safe action. Retain a bounded redacted native diagnostic privately. Preserve the first cause and report cleanup failures separately.

| Condition | Response | Recovery |
| --- | --- | --- |
| Unsupported offer, missing plugin or unavailable render path | Reject affected operation and expose capability reason. Keep telemetry usable. | Re-probe after explicit configuration or platform change. |
| Gap, corrupt sample or invalid time | Reject, count, invalidate dependent display and end compromised recording as interrupted. | Wait for usable independent input under the [watchdogs](MEDIA_ARCHITECTURE.md#lifecycle). |
| Lost surface or invalidated context | Clear binding, release on correct owner. Continue independent recording. | Create a new binding and reveal only confirmed current-generation output. |
| Slow or failed writer, low space or lost device | Refuse or seal only the recording branch. | Follow [file recovery](RECORDING_ARCHITECTURE.md#recovery). Require explicit new start. |
| Catalog, log or metrics unavailable | Retain artifact identity and visible degraded status. | Bounded reconciliation on recovery. Never retry in a tight loop. |
| Stop overdue or leaked lease | Retain ownership and show overdue component. Block replacement. | Await safe release. Fail qualification and review adapter isolation. |
