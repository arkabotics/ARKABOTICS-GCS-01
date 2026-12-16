# ADR 0013 | Bind Live View to a session owned by the application

**Status** · Adopted for the optional M08 Linux build. Builds on [the local preview](0011-local-video-prototype.md) and [verified publication](0012-verified-local-recording.md).

## Problem

The camera workspace must expose real video and capture status while retaining the previous telemetry and settings workflows. Closing a menu, navigating to Setup, or replacing a QML component must never terminate a recording or silently change the selected source.

## Decision

- With `GCS_MEDIA_GSTREAMER=ON` the existing `gcs` executable composes one [LiveController](../../src/app/live/LiveController.cpp). The SDK-free build retains the telemetry workspace. The standalone probe remains usable. No second media session starts for navigation, library inspection or fullscreen.
- The window owns one [native surface](../../src/services/multimedia/presentation/Surface.cpp). The controller sends mapped images directly to it and stops submitting them when the host is hidden. The next visible sample repopulates it. Keep the host and binding for the window lifetime. Scale within the viewport using the negotiated pixel aspect ratio.
- Only a typed [LiveModel](../../src/presentation/include/gcs/presentation/LiveModel.h) enters QML. It projects session and recording state, translates errors and formats the negotiated source rate, accepted recording time and storage reading. The record control requests a start after explicit profile confirmation. All stop controls target the same recorder. Finalization and verification cannot be bypassed by navigating or closing the window.
- A one-thread playback pool isolates the long-lived session from independent settings and storage jobs on devices with a small global pool. Disk probes run asynchronously, one at a time. Refresh at activation, return, user request, recorder release and every three seconds during an attempt. No idle sampling timer. Display the volume reading separately from the recorder's authoritative capacity checks.
- Show up to 32 recent verified publication events in memory. Only the controller resolves a clip key inside the configured folder. Reading an arbitrary directory as a library could present a damaged or unverified file after a failed publication. Persistent trusted metadata and recovery belong to the later library milestone.

## Consequences

A hidden session keeps the source active for continuous recording and quick return. Its decoder still consumes resources. One in-flight native image may remain in Qt until a synchronization pass. A video build can require more CPU and memory than the telemetry shell. Free space is advisory and can change before a write. A reported source rate describes the negotiated format, while the [UI timing checks](../PERFORMANCE_BUDGET.md#m08-live-view) measure a separate path. Physical camera, panel and embedded power evidence remain open.
