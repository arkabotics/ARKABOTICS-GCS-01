# ADR 0024 · Schedule map work independently

## Decision

Apply the existing app performance profile to marker publication, trail detail, native frame requests and framebuffer density. Keep the latest authoritative telemetry available to the HUD and deliver validity changes immediately to the map. Reuse screen geometry until the trail or camera changes. The SDK owns basemap layers and asynchronous resource loading. Workspace lifetime controls background map activity.

Use a separate smaller Economy cache. Reducing the size setting on an existing large MapLibre SQLite database has undefined behavior in the pinned SDK. Keeping the previous cache allows a later return to Balanced or Performance without discarding its data.

## Verification

Use local, repeatable workloads and distinguish Qt frame notifications from physical display observations. Require a separate qualification run for each target driver and board. The cloud host has no exposed embedded GPU or board temperature sensors.
