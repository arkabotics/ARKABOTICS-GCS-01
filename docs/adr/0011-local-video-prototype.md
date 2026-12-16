# ADR 0011 | Optional GStreamer preview with a public Qt Quick surface

**Status** · Adopted for M06 engineering validation only. Applies [ADR 0007](0007-media-backend.md). Production selection remains open. [ADR 0012](0012-verified-local-recording.md) extends this prototype with local recording.

## Context

The [compatibility check](../MEDIA_COMPATIBILITY.md#m06-prototype) found GStreamer runtime plugins for fixed local sources and public Qt 6.8 APIs for the visual host. The runner has no GPU device or Qt 6 GStreamer GL sink. The product needs bounded display delivery and independent control of future recording.

## Decision

Use one optional native adapter with a fixed, allowlisted graph for self-contained local videos, a live test pattern and explicit Linux camera requests. Keep the adapter and its SDK private to the engineering path. Use a backend-free C++ lifecycle and an asynchronous owner with one pending replacement. Render negotiated BGRx through a read-only QImage lease and Qt Quick texture. Reject changes to a negotiated format until reconfiguration can be validated. Keep the premium shell and all application presets backend-free.

## Alternatives and consequences

Qt Multimedia delivered both short fixtures through its public sink. That result supports continued evaluation as a playback alternative. It does not demonstrate the encoded branch, isolation or clock control needed for a future writer. The native graph makes queue limits and decoder selection observable. It also requires matching GLib and plugin packages. The current software baseline pays YUV conversion and potentially texture copy or upload costs. More complex resource import paths require measurement on the actual target. No mandatory media dependency, encoder, URI handler, private Qt API or permanent media thread is introduced.
