# Local video recording

## M17 · Network recording

[Network acquisition](M17_NETWORK_VIDEO.md) supplies the same fixed-format raw tap. Generation, PTS, arrival freshness and observable RTP continuity are separate checks. Interrupt before reconnect, never append a new generation to the same file. Stop before loss intentionally seals the accepted interval. Late writer faults still invalidate it. The existing reserve, no-replace publication, recovery and independent full readback rules are unchanged. A verified clip covers admitted frames only. It cannot prove upstream camera completeness.

## M16 transaction and recovery

1. Checking creates an exclusive UUID.partial on the writer worker. Active follows first admission. Stop before admission cancels. Later Stop seals the accepted interval. An input error before seal, writer failure during drain, or any failed check suppresses publication. The first failure is retained. VP8 uses one worker up to 1280 × 720 at 30 fps. Above this envelope limit workers to the smaller of available CPU count and two (four for widths above 1280). Pressure distinguishes private slots, allocation, aged queue, push and output credit without increasing capacity.
2. Draining displays Finalizing through file sync and reopen. Verifying requires the complete readback and remains pending through publication. An overdue flag is latched on the worker even if the GUI is busy. Saved requires a nonzero size and publication revision. Failed has no accepted frames. Incomplete may have salvageable bytes. Cancellation never authorizes deleting a nonempty file.
3. The worker reads one stream of compressed buffers. At 300 or more accepted frames and at least four logical CPUs reported by Qt, a tee distributes complete keyframe groups round-robin to three single-thread VP8 decoders. Otherwise use one. Each queue has 64-buffer and 4 MiB thresholds, with possible last-buffer overshoot. Each branch holds two timestamp arrays of at most 18,000 entries each. Validate count, geometry, corruption flags, order and PTS within 1 ms, EOS and graph retirement. Native pools add memory. This is a concurrency cap, not hardware qualification.
4. The file and SQLite cannot commit atomically together. Use an exclusive stage, no-replace publication and a separate ownership transaction. A startup Recover job and idle refresh inventory canonical UUID partials, staged removals and unowned or changed UUID WebM files in the existing 30 MiB database. Rebuild the directory-scoped recovery rows in one transaction under the 10,000-file scan bound. Preserve originals. A recovery candidate means possible salvage only. Neither discovery nor successful playback republishes a file or authorizes deletion. [Recovery instructions](FAILURE_RECOVERY_GUIDE.md) cover uncertain outcomes.
5. The streaming callbacks hold leases on a detachable writer gate. Successful NULL quiesces the graph before retirement. A late callback after detachment cannot reach the writer. Driver hangs and failed native retirement remain qualification risks. See [ADR 0018](adr/0018-recording-evidence.md).

See [Windows recording boundaries](../PLATFORM_COMPATIBILITY.md#capability-and-ownership-boundaries) for the experimental NTFS implementation. Linux filesystem guarantees below are platform specific.

**M07 · Optional Linux implementation.** [Run the probe](MEDIA_FOUNDATION.md#record-a-local-clip) with a dedicated directory and an explicit output profile. In the SDK-free shell `--recording` reads telemetry CSV. [ADR 0012](adr/0012-verified-local-recording.md) records the decision.

**M08 window client.** [Live View](DESIGN_SYSTEM.md#live-view) requires a positive confirmation of the lossy profile and destination. The default is the Qt Movies folder plus `Arkabotics`. Only this application-managed path can request creation on the output worker. Explicit `--video-dir` destinations and probe paths must exist. The advisory space reading probes the nearest existing parent for the managed path. It is refreshed on startup, return, manual request, settlement and every three seconds while busy with one query outstanding. Quota, access, reserve and verification remain writer decisions.

All controls address the same owner. Hiding the screen preserves the recording. Shutdown requests graceful completion and waits for the publication job. M09 replaces the session list with a persistent [media index](MEDIA_LIBRARY.md). Index failures are independent of verified file success. Discovery alone never confers deletion authority. Interrupted-file repair remains open.

## Implemented path

1. A GUI-thread client calls `RecordingControl::startRecording` with a destination and `WebmVp8` while the media session is Running. A true return admits checking. Observe the snapshot for progress and final outcome. A duplicate start or source switch is refused through settlement. The camera, player and session outlive any individual display binding.
2. `Recorder` creates a fresh attempt and one worker. This keeps a one-thread preview pool usable. The worker generates a UUID and UTC start-of-attempt timestamp, checks storage and starts a separate graph. Checking and Armed may be brief. Active starts with the first accepted sample, after preflight. Graceful stop before a sample yields Cancelled. The first fault wins.
3. The serialized source callback taps immutable frames before the replaceable preview inbox. An atomic handle and session ID fence retired attempts. A short mutex protects counters, the ring and the stop boundary. Copy pixels outside the lock and discard if stop won the race. Never wait on writer capacity, disk, GUI delivery or a shared decoder lease. A CPU copy still costs time on the source thread. Only the writer branch performs storage I/O, including the credit check in its own sink probe.
4. The worker feeds `appsrc` with the private pixels. One buffer can wait there. A demand callback wakes the worker. The graph converts BGRx to I420, encodes VP8 and muxes seekable WebM to a borrowed descriptor. Stop seals intake, drains accepted frames in order and sends EOS to this graph alone. A normal file end and application close request the same drain. Lost input before seal, invalid format or timing, overload and write failure close recording with an explicit error. Once sealed, later display or source changes cannot invalidate that closed interval.
5. After the writer bus reports EOS and the graph reaches NULL, synchronize and close the descriptor. Reopen the same nonempty inode read-only, verify the finalized segment length and a SeekHead offset to Cues. Decode through a separate bounded GStreamer reader. Require matching dimensions, exactly the accepted count, every relative PTS within 1 ms, no flagged corrupt frame and clean EOS. This deliberately recognizes the tested webmmux layout. Other muxer versions can fail closed.
6. Publish `<uuid>.webm` by Linux `renameat2(RENAME_NOREPLACE)` in the same directory, sync the directory and recheck identity. Only then emit `Recorder::published(Artifact)` once on the GUI thread. The notification carries an opaque key, source session, UTC, source format including rate, output profile, duration in ns, frame count, byte length and frame-limit flag. The harness counts it. The event journal observes file publication independently of the SQLite index. The serial library worker verifies revision and size before committing ownership. Index failure leaves the saved file intact and raises a separate warning.

### Limits and failure handling

- Input must be progressive SDR BGRx with positive pixel aspect, even dimensions from 16 × 16 through 1920 × 1080 and 5–60 fps. A valid format is an admission check. Throughput depends on the machine. Rebase PTS to zero. Reject absent, negative, repeated, reversed or adjacent timestamps separated by more than 1.5 nominal periods. Duration equals the last accepted relative timestamp plus one nominal frame period. It excludes preparation, drain and validation. Source history before arming is excluded.
- Bound the private raw handoff by 32 frames or 32 MiB, charging the copy from allocation through the last native release. This gives nine total slots at 720p and four at 1080p across the ring, worker, appsrc and converter. The high-water mark counts those private raw slots. Native codecs, Qt textures and filesystem cache are additional. Expire queued or pending pushes at 500 ms. Seal cleanly at 18,000 samples (10 minutes at 30 fps), report the limit and retain at most 144,000 bytes of PTS values. No automatic restart.
- Refresh snapshots at 100 ms only during an attempt. Wait up to 2 s for the first sample after arming, 5 s for writer EOS and a 3 s no-progress check and 180 s readback budget. Flag post-stop work overdue after 3 s. The application waits asynchronously for both owners, including validation. A stuck driver or filesystem call can still delay exit indefinitely. Abrupt termination has no success guarantee.
- Require a canonical absolute, dedicated, trusted directory on Linux ext3/ext4, XFS, Btrfs, ZFS, overlay or tmpfs. Reject root, unsupported volumes, symlinks, subdirectories and an unbounded inventory. Lock the directory for cooperating writers. Count direct regular files including partials against 16 GiB. Create a private exclusive `.partial`. Check the free-space floor, quota and process file limit before arming, then before crossing a 4 MiB credit window or on the next write after 1 s. Warn near the reserve. A denied write ends an active attempt as Incomplete. The sink reports the fault directly to the attempt and wakes the worker, even while appsrc is waiting for demand. The checks are advisory under concurrent external writes. No physical preallocation or power-loss guarantee is claimed. Avoid tmpfs on handhelds.
- Display detach or failure during capture releases the binding while recording continues. Storage failure leaves preview running. A genuine shared input failure affects both. Only empty owned stages are deleted. Keep nonempty partials out of the library. If directory sync fails after rename, a final filename can exist with uncertain durability. Treat it as unverified and reconcile manually. Never overwrite it.

The remaining sections describe the production contract from [ADR 0008](adr/0008-recording-isolation.md). Encoded remux, end-to-end frame identity and hard reservations remain future work.

## Recording state

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Checking : explicit start
    Checking --> Armed : reserve and create
    Checking --> Failed : unsupported or no space
    Checking --> Cancelling : stop
    Armed --> Active : independent start accepted
    Armed --> Cancelling : stop before first unit
    Armed --> Failed : deadline or input fault
    Cancelling --> Idle : release empty attempt
    Active --> Draining : user stop or close
    Active --> Draining : fault or lost input
    Draining --> Verifying : branch end and writer closed
    Draining --> Incomplete : write or close failure
    Verifying --> Saved : verified and published
    Verifying --> Incomplete : invalid or interrupted
    Failed --> Idle : cleanup acknowledged
    Incomplete --> Idle : recovery status retained
    Saved --> Idle : outcome retained
```

The controller tracks the current attempt and last outcome separately. No second start until all owners release. Failed means no accepted media. Incomplete means bytes may exist or their integrity is uncertain. Saved requires a verified published file. Catalog status is independent. During active recording show duration from accepted media timestamps, space warnings and a persistent Stop action. Pending and draining remain visible even when leaving View.

1. Admit only an explicit start with a Running session, compatible profile, approved destination and valid reservation. Freeze its configuration and format generation. Stop before the first accepted unit cancels start and releases the reservation. Coalesce repeated Stop and reject duplicate Start.
2. For **encoded remux**, require compatible framing, codec setup data, a proven independently decodable start and valid decode/presentation timing. Validate the maximum segment size, index growth and closing cost before allowing a long run. If an output profile has a duration or size limit, stop cleanly before that bound. Arm until the next suitable unit, proposed maximum 2 s. Never request upstream encoder changes. Preserve timing relationships by subtracting a common origin from PTS and DTS in a supported container time base. Preserve composition offsets including reordering. Reject an unrepresentable timeline.
3. For **raw input**, record only with an explicitly approved encoder, bounded resources and demonstrated sustained throughput. Start with a decodable first output and verified time mapping. A raw conversion or re-encode requires separate capability, power and quality approval. No silent fallback to screen capture or transcoding.
4. Acknowledge Active when the writer accepts the first independent unit. On a racing Stop the owner linearizes at this admission point. Before it, cancel and confirm cleanup. After it, finalize the accepted prefix. A timed-out start fails visibly. Preserve uncertain temporary bytes for inspection.
5. At Stop seal at a sequence boundary, reject newer units, drain already accepted work in order and send end-of-stream to **that branch only**. Flush encoder delay where applicable, finish container metadata, synchronize and close. Keep preview running until independently stopped. Retain the first error and any failed cleanup. A gap, input loss or unexpected format change marks this attempt interrupted even when a playable prefix survives.

## Isolation

An engine can share parsing and, when required, decode. Allocate recorder credits separately and use a bounded, nonblocking handoff to an independently scheduled writer. Count the bytes held through all native queues and references. A recorder that pins a shared decoder pool can stall preview even with independent threads. Reserve display credits and release callbacks. If necessary measure an explicit bounded copy or reject simultaneous recording.

For GStreamer, a tee with an ordinary queue per branch can still block when the recorder queue fills. Demonstrate nonblocking transfer, branch-local error and end handling, independent drain and complete request-pad release. A separate writer pipeline with a bounded bridge is a candidate. Leaky delivery that silently corrupts output fails the contract. Test blocked storage while charting display progress and held buffers. Keep graph mutation and file I/O off all shared source callbacks. In M07 only the isolated writer sink checks storage credit on its own streaming thread.

## Storage admission

Select a local internal or removable volume explicitly. Record stable volume identity and verify filesystem capabilities, effective per-file limits and write throughput before arming. The proposed 16 GiB quota is a ceiling. Set a lower per-volume quota after accounting for the OS, update reserve, flash endurance and other writers. Preserve the larger of the product floor and platform-required free space. Use the effective values as Q and H in the equation below. Never switch drives silently, write into a vacated mount point or reuse a replacement volume on the strength of its path. Confirm the opened directory remains on the selected volume. Reconcile before retry. See [E04 and E09](../PERFORMANCE_BUDGET.md#embedded-gates).

Proposed binary units use MiB = 2²⁰ bytes and GiB = 2³⁰ bytes. These are workload assumptions. Re-evaluate with the selected container, filesystem and board.

| Symbol | Proposed rule |
| --- | --- |
| Q, U | Q = 16 GiB video quota. U includes allocated saved, staged, incomplete and orphan video bytes plus other outstanding video reservations. Count each byte once. No automatic eviction. |
| F, H | F = currently available user bytes on the verified volume after other reservations. H = 512 MiB minimum free-space floor. Respect smaller per-file and filesystem limits. |
| C | 64 MiB closing allowance includes ≤ 32 MiB queued recording work, remaining encoder output, trailer, allocation rounding and filesystem overhead. Prove worst case for each profile or increase the allowance before admission. |
| R | Approved worst-case bytes produced between successive space checks including bursts and in-flight writes outside C. Poll at least once per second and enforce per-write credits. Derive R from the negotiated maximum rate and burst envelope. Reject unknown or unbounded profiles. |
| A | Available headroom = min(Q − U, F − H, remaining file limit). Treat unknown, stale or negative values as unavailable. Include sidecars if used. |

- Require **A > C + R** at start and before granting another write window. Reserve closing allowance and charge each window atomically on the storage owner. When recomputing for this file, exclude its own outstanding reservation from other commitments and reconcile actual usage. Never debit a reservation twice. If using the same volume for other stores, subtract their committed outstanding writes too.
- At **A ≤ C + 2R**, warn if still recording. At **A ≤ C + R**, seal intake and use reserved capacity only to finish the accepted prefix. A stale probe at the next window or earlier exhaustion of credits also seals intake. A clean capacity stop with no loss can be Saved with a prominent limit reason. A failed write or lost unit is Incomplete. The OS can revoke free space at any time.
- Example with R = 4 MiB, ample quota and file limit. At 581 MiB free, A = 69 MiB so a start is possible with a warning. At 580 MiB, A = 68 MiB and admission fails. Test the boundary to the byte. Remaining time is an estimate only when rate information supports it.
- Put the catalog on approved application storage. Limit it to 64 MiB including journal and migration work, provisionally 30 MiB database and 34 MiB transient. Bound pages to 200 items, cap at 10,000 entries and defer indexing on overflow. Keep [non-media stores](../PRODUCT_REQUIREMENTS.md#proposed-capacity-envelope) under their own limit. Disable recording if quota reconciliation is incomplete.

## Publication

```mermaid
sequenceDiagram
    participant A as Recording policy
    participant S as Storage owner
    participant W as Writer
    participant L as Library
    A->>S: Reserve and exclusively create ID.partial
    S-->>W: Scoped writable output
    A->>W: Admit independent start and timed units
    W-->>A: Active
    A->>W: Seal at last accepted sequence
    W->>W: Drain and finalize container
    W-->>S: Return closed synchronized artifact
    S->>S: Verify file and volume identity
    alt Valid complete artifact
        S->>S: Publish without replacement
        S-->>A: Saved with artifact ID
        S->>L: Commit metadata by ID
        L-->>A: Indexed or reconciliation pending
    else Interrupted or uncertain
        S-->>A: Incomplete with safe reason
    end
```

1. Use a unique opaque ID and a private staging name in the final directory on an approved local volume. Refuse links, traversal, redirection, changed volume identity and name collisions. Use exclusive creation and race-safe handle-relative operations where supported. Never truncate an existing artifact. Reject a backend needing unsafe path reopen.
2. Require successful writer drain and end acknowledgment. Flush buffered output, synchronize the file with platform-supported primitives, close and check errors. Verify identity, bytes, expected format, read-back of container index, first independent frame and last accepted timing within one time-base tick. Bound inspection and run it off GUI. Full independent decode belongs to qualification. A file extension or end signal alone is insufficient.
3. Publish by a same-volume atomic operation with **no replacement**. Check publication and synchronize directory metadata where supported. Document weaker platform durability and disallow an unproven durability claim. If an outcome is uncertain retain a recovery record and recheck identity. A partial file never appears as an ordinary saved clip.
4. After publication, submit a short idempotent catalog transaction. A verified file remains usable on database failure. Report **Saved, indexing pending** and preserve its ID. Confirm file and catalog separately because rename and SQL cannot form one atomic transaction.

## Metadata and library

**M09 status.** [Implemented storage policy](MEDIA_LIBRARY.md) and [ADR 0014](adr/0014-media-library.md) cover the versioned SQLite file, directory scope, six-row offset queries and worker ownership. The following schema expansion, keyset pagination and full crash recovery are future qualification goals.

Persist a versioned row keyed by artifact ID with opaque volume and relative file key, created UTC, duration in a declared unit, bytes, representation, codec, container, dimensions, timing precision, recording mode, completeness, end reason and optional explicit telemetry association and signed offset. Keep sensitive source names, frames, precise positions and absolute paths out of logs and preferences. Never infer an offset from wall time.

One SQLite connection owner checks schema version. The filesystem adapter rechecks volume and file identity at open. Use a uniqueness constraint, transactional updates, keyset paging by (UTC, ID), revisioned queries and a bounded queue. Migration, corruption or full index disables updates without deleting media. Rebuild only provable fields, leaving missing provenance unknown. Disable an invalid association. A selected item is revalidated before playback.

## Recovery

| Failure or crash point | User outcome and next action |
| --- | --- |
| Preflight denied, start deadline or empty cancelled attempt | Explain rejection. Release reservations. Remove only a proven empty staging file owned by this attempt. |
| Disk full, write error, blocked sink or device removal | Close admission on the affected branch. Keep preview responsive. Quarantine uncertain output. Never reuse a handle on a replacement volume. Retry explicitly after safe release. |
| Process loss before publication | On next launch enumerate approved directories asynchronously in bounded pages. Identify partial artifacts by ID, count toward quota and offer inspection. No automatic append, deletion, repair or promotion. |
| Publication succeeded before catalog commit | Revalidate the final file and upsert by ID once. If completeness or identity is uncertain show recovery required. Repeat reconciliation safely after interruption. |
| Indexed file absent or changed | Mark missing or changed, disable ordinary playback and retain metadata. Recheck when the same volume returns. Never follow an unrelated replacement file. |
| Stop or shutdown overdue | Display the pending owner. Keep file state uncertain, prevent new attempts and fail qualification. No forced thread termination. See [shutdown](MEDIA_ARCHITECTURE.md#shutdown). |

Use an external process supervisor and disposable test volumes to exercise every boundary. A graceful shutdown test alone provides no evidence of power-loss resilience. Container choice, fragmentation, approved destinations, storage endurance and platform-specific atomicity remain [review decisions](../DEVELOPMENT_PLAN.md#review-decisions).

## Recording diagnostics

The [engineering observer](DIAGNOSTICS.md) consumes published capture state and the worker's private-slot high water mark. Recording duration comes from accepted media timestamps. Only Saved carries a published byte count. Linux process write accounting includes unrelated writes and cannot confirm finalization. Stop run and Export JSON never call the recording commands.
