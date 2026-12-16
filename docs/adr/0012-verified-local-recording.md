# ADR 0012 | Bounded local VP8 recording and verified publication

**Status** · Implemented for the optional Linux engineering path in M07. Extends [ADR 0008](0008-recording-isolation.md) and [ADR 0011](0011-local-video-prototype.md). Production selection stays open.

## Problem

The M06 backend delivers decoded BGRx samples. A preview may replace pending frames, a disappearing surface can release its texture and an output volume may stall. None of these can be allowed to silently change the writer timeline. A file extension and a successful return from the encoder provide insufficient evidence of a playable recording.

## Decision

Expose [RecordingControl](../../src/contracts/include/gcs/contracts/VideoRecording.h) on the session. Admit a single explicit VP8 transcode upstream of preview discard. Spend one bounded, measured full-frame copy per accepted unit to release the shared source promptly. The source callback never waits for encoder demand, file writes or publication. A dedicated worker and separate appsrc graph own the writer until its own EOS and teardown. Preserve geometry, presentation times and order. Require an explicit format choice because the conversion is lossy.

Use a dedicated existing local directory, exclusive stage, filesystem checks, branch error latch, file synchronization and read-only reopen. Check index location and finalized length, then decode the entire accepted sequence. Require same-directory no-replace publication, directory synchronization and identity checks before a single metadata event. Keep an unverified nonempty artifact for inspection. Never promote it on retry.

## Alternatives and consequences

- Screen capture couples the file to overlays, visibility and skipped preview frames. A blocking tee can stall capture and a leaky queue can hide frame loss. The isolated writer costs memory bandwidth and software encoding time.
- Compatible encoded remux is preferred for future compressed inputs. M06 exposes no encoded samples and the live pattern is raw. Changing the input engine to support remux would need explicit codec, random access and timestamp contracts.
- Full decode adds stop latency proportional to clip length, with a bounded timeline of 18,000 entries. It checks decodability and timing, without proving pixel identity or eliminating filesystem risk. A faster validation method must retain the same failure evidence.
- Storage and codec support are explicitly limited. See [the implemented path](../RECORDING_ARCHITECTURE.md#implemented-path) and [measurements](../PERFORMANCE_BUDGET.md#m07-concurrent-recording). Retain the default build without a media SDK.
