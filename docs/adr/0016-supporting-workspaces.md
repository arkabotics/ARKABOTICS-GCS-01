# ADR 0016 · Local review and bounded event history

Accepted for M12.

## Context

The telemetry snapshot can skip rows. Reconstructing a historical trail from screen updates would join unrelated fixes and lose observations while the page is hidden. Keeping a second CSV index, video session or set of hardware probes would duplicate memory and work. Recording needs to continue while these pages come and go.

## Decision

Expose optional immutable indexed reads from the current telemetry source. The source worker transfers the index on successful open. A short-lived HistoryModel reads already validated rows or pure indexed simulation data. It never calls a blocking source. Seek requests return to the existing session coordinator. Use an original vector training sheet to keep projection, clipping and pan independent of file access and map plugins.

Use the existing device probe, profile settings and LiveModel. Observe local inputs through a window event filter owned by the Inputs page. Keep product events separate from the opt-in diagnostic history. The application captures lifecycle edges and queues work through an injected event store. Use optional Qt SQL with a dedicated SQLite database for transactional retention and restart recovery. No change to media session ownership, decoding, admission, verification or publication.

## Consequences

Bounded trail projection and small history pages run on the GUI thread. A new source must supply a cheap immutable index to support historical review. The map has fixed coverage. The event list retains only the newest 256 records. Small bounded pages and filters need no additional database worker while browsing. Reduced installations keep a visible session-only log. Production map sources, longer audit requirements or expensive indexes need a new review. See [operating limits](../WORKSPACES.md).
