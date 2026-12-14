# ADR 0005 | Indexed observations and a single outstanding source read

**Status** · Implemented for M03, pending review.

## Context

Simulation and local playback must agree after seeking, pausing or missing a timer tick. Reading and validating a recording can block the event loop. Emitting one queued event per sample would let an overloaded GUI fall arbitrarily far behind.

## Decision

Keep the clock and transition policy in a Qt-free session. Ask the active source for the observation at an absolute elapsed time. A simulation derives the sample directly from the seed and index. A recording validates a bounded candidate timeline and uses predecessor lookup. A failed import never replaces the visible timeline with a prefix.

Use Qt Concurrent from the existing Qt kit to execute one job per requested observation, at most one outstanding per session. Transfer the source into the job by unique ownership. Move it back on completion. This is a logical source worker with serialized access. The pool can use different physical threads on successive calls. A provider may own plain C++ data across calls. It must acquire and close thread-affine resources within one job or use a dedicated adapter.

Retain only the newest requested seek. Match session ID, generation and request ID before applying results. A request that has been superseded still completes and releases its resources. A stop token allows cooperative cancellation during import. A completed snapshot reaches the Qt model on the GUI thread.

## Alternatives and consequences

- Generating one event per source interval would make backlog and skipped updates depend on scheduling. Indexed selection keeps playback deterministic.
- A fixed worker thread would suit a long-lived thread-affine backend. This milestone has no such backend. Revisit that choice for media or a measured dispatch bottleneck.
- Whole-file indexing consumes bounded transient memory during validation. Larger recordings need another indexing strategy. The design deliberately rejects excess data.
- Pool dispatch costs time and allocations. Measure actual UI cadence before optimizing. A deadline detects a blocked provider but cannot forcibly interrupt an OS call. Any replacement provider must demonstrate cancellation and release behavior.

See [M03 data flow](../SESSION_DATA_FLOW.md), [dependency rules](../../ARCHITECTURE.md#dependency-direction) and [test strategy](../../TEST_STRATEGY.md).
