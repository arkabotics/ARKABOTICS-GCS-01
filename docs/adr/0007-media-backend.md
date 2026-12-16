# ADR 0007 | Select the media engine by measured capability

**Status** · [ADR 0011](0011-local-video-prototype.md) adopts the optional preview experiment for M06. Production selection remains open. Revises the engine selection in [ADR 0002](0002-qt-quick-qml.md) if accepted. Qt Quick remains the presentation framework.

## Context

The product must accept supplied live video and record locally while keeping the touchscreen responsive. The previous local-player assumption leaves compressed-stream access, independent recording, memory sharing, hardware support and recovery unproven. The [local evidence](../MEDIA_COMPATIBILITY.md) supports a Qt API probe and GStreamer discovery only.

## Decision

Maintain a backend-free base build. Qualify native GStreamer first for producer-paced preview and recording. Compare a public Qt Multimedia path for playback and supported supplied frames. Keep both experiments explicitly optional. Admit a backend only for combinations it demonstrates on the target platform. Inject it at the composition root and expose no backend types in common contracts or QML. Reject paths requiring private Qt interfaces.

## Alternatives and consequences

- A Qt-only strategy simplifies packaging and may suit paired replay. It lacks a demonstrated general encoded branch for remux and precise overload behavior.
- Mandatory GStreamer gives direct pipeline control but introduces additional plugin packaging, license review, GLib execution and graphics compatibility risks before qualification.
- Supporting two full production engines increases maintenance and the test matrix. The comparison does not commit the product to shipping both.

M06 must report public API feasibility, actual copies and timings, plugin inventory and licenses, capability and failure matrices, bounded shutdown and desktop packaging. Any production dependency selection or process isolation requires a separate reviewed decision. Unsupported hardware or platforms stay unqualified.
