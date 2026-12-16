# ADR 0008 | Isolate recording from display and metadata

**Status** · Isolation implemented for the engineering writer in [ADR 0012](0012-verified-local-recording.md). Production remux and catalog recovery remain proposed. Extends [ADR 0004](0004-modular-monolith.md) and preserves [ADR 0005](0005-source-execution.md) for telemetry.

## Context

A display favors fresh frames. A recorder must account for every accepted unit and finish a valid container. The view can disappear, the volume can block and the catalog can fail independently. A single consumer queue cannot satisfy all three lifetimes.

## Decision

Keep separate session, display binding and recording identities. Use a replaceable latest-frame display path, bounded recorder credits and a separately scheduled writer. Prefer compatible encoded remux. Qualify raw encoding separately. Seal and finish the recording branch independently. Publish a verified file without replacement before an idempotent metadata transaction. Report incomplete output and deferred indexing explicitly.

## Alternatives and consequences

- Recording the displayed texture would couple storage to view lifetime, include display loss and risk recording overlays.
- A shared blocking pipeline end or unbounded buffering can freeze preview or exhaust memory. Silent recorder drops can destroy evidence. Fail the affected branch visibly when capacity runs out.
- A separate process could contain a hung driver but adds transport, GPU synchronization and crash-recovery complexity. Revisit if a supported backend cannot demonstrate bounded release.

The added costs are explicit quota accounting, a reservation and recovery protocol, and verification of pool isolation. Test blocked storage, surface loss, reversed completion order and process interruption against the [recording design](../RECORDING_ARCHITECTURE.md) and [media gates](../PERFORMANCE_BUDGET.md).
