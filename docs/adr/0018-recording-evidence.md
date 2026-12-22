# ADR 0018 · File evidence, uncertain publication and bounded verification

**Implemented for the M16 research candidate.** Extends ADR 0012 and the catalog design. The [baseline](../M16_BASELINE_AUDIT.md) reproduced four shortened input saves, overload, indeterminate post-rename state and a missed deadline.

## Decision

Keep one writer and one local video-only VP8/WebM file. Require bounded input extent checks and separate source, writer, validation, publication and index results. A user Stop seals the intentionally selected interval. Once sealed, a downstream fault still invalidates it. An overdue valid file remains late even if the observer wakes after completion.

Use the exclusive stage, final path and existing catalog transaction as durable evidence. Add a bounded SQLite observation table for artifacts requiring review. A second on-volume journal would introduce another crash boundary and a source of potentially misleading ownership. Reconstruct a conservative inventory after restart, retain ambiguous media and never automatically promote or delete it. A matching committed publication record is the only persistent deletion authority. A crash before that commit can therefore forfeit automated deletion.

Read the complete finalized file once. On qualifying longer workloads distribute complete VP8 keyframe groups to a maximum of three decoder branches. Preserve the original order of each group, validate timestamps against the original accepted sequence and require EOS, exact total count and successful graph retirement. Each queue is bounded. Short clips and small CPU sets use one decoder. The desktop pilot showed little improvement from varying decoder threads alone. Set encoder workers once, before admission. Use one worker up to 1280 × 720 at 30 fps. In the five-second alternating trials pinned to two CPUs under competing load, the prior two-worker setting exhausted all nine raw slots in four of four runs. One worker finished all four. Keep the previous two-worker limit for faster or taller narrow streams and four for wider streams, capped by Qt's available CPU count. No queue, bitrate, speed or frame-policy changes. Encoded bytes can differ. These short trials do not qualify larger workloads or prove equal visual quality.

## Consequences

Full verification still scales with duration. More decoder pools and bounded compressed queues consume additional memory during finalization. This does not license higher resolution or weaker checks. Queue deadlines remain unchanged. Hardware qualification and the P10 deadline remain open. There is no transport, new database service, runtime SDK or automatic file repair.
