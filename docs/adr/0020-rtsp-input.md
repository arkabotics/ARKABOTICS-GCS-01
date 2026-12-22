# ADR 0020 · A bounded RTSP adapter in the existing media session

**Implemented for M17 research evaluation.** See [measurements](../M17_VERIFICATION.md).

## Decision

The existing GStreamer adapter already maps CPU frames, renders through the Qt scene graph and feeds a verified recorder. Add a single explicit RTSP request type, a fixed interleaved TCP acquisition path and continuity checks before the existing H.264 decoder. Retain the same Session, Lifecycle, writer and library. Restrict source grammar and refuse credential-bearing addresses. No saved endpoints, new player process, telemetry, network discovery or autoplugging.

The initial experiment filled the jitter buffer at startup. Fast start and removing a duplicate sink clock wait helped. Two further ordinary trials interrupted under variable scheduling. Isolate decode with a small non-leaky compressed queue. Keep loss observable, including jitter eviction that creates a sequence gap. Account for the additional native streaming task and queue memory.

## Consequences

A retry waits for completed shutdown, receives a different generation and consumes a finite budget. Application display and capture have independent recovery. A fresh preview never resumes an interrupted capture. Restrict the demonstrated scope to local, anonymous H.264. Secure transport, target hardware, adverse networks, large streams and long-duration performance require additional evidence. No reduction in output validation or video quality is authorized.
