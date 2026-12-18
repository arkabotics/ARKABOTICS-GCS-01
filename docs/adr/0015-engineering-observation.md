# ADR 0015 · Observe the running media path

## Context

The separate engineering probe exercises a different window. Counting its frame deliveries or every Qt swap cannot establish how often Live View shows a fresh picture. A second player or a pixel readback would change the workload and the recorder's resource needs.

## Decision

Implement opt-in observation in the optional media build. Keep the existing source, preview inbox, renderer and writer. The GUI samples existing lifecycle counters and observes delivery to the surface. A direct scene graph callback observes swaps against a shared atomic texture count. Count at most one new video texture per swap. Measure the interval between all swaps separately.

Keep timing windows in memory for the current session. Sample OS and volume counters off-thread. Copy bounded summaries and lifecycle edges into a user-exportable JSON document. Qt profiling and native GStreamer traces remain separate, short developer experiments. Neither is a runtime dependency for the workspace.

## Consequences

Presentation and response are proxies. The compositor, panel, touch controller and upstream camera remain outside the observation boundary. Missed callbacks and unsupported data are visible. The [measurement contract](../DIAGNOSTICS.md) defines the limits. Physical validation still requires synchronized external instrumentation.

A user can observe full Live View after leaving the engineering page. The extra work ends on Stop run or shutdown. A frozen export survives navigation in memory until a new run or exit. This does not implement a durable event store, automatic telemetry upload or crash recovery.
