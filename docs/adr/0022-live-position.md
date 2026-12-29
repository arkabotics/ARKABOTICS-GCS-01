# ADR 0022 · Read-only vehicle position

## Context

The existing FlightSession validates aircraft bindings, measurements and time. Simulation and CSV already supply validated local snapshots. The repository has no MAVLink dialect, MCU transport or deployed SBC schema. The map needs current aircraft observations even when the tile provider is down.

## Decision

Use a single live VehicleStateStore behind a versioned [local gateway contract](../MAP_03.md). The gateway terminates the aircraft link and supplies measurements. Qt Network receives datagrams only on IPv4 loopback. Replace the transport adapter when a deployed protocol becomes available. No new aircraft SDK or control channel is introduced.

FlightSession owns current validated readings. A mutex covers session transitions, quality metadata and snapshot copies. The GUI thread publishes one consistent projection through SessionModel to the HUD, health view and map. Only one source can own the displayed session. Simulation and CSV retain their existing elapsed-time clocks. The trail is bounded display history and cannot set the current position.

## Consequences

A local producer is trusted to identify its vehicle and origin accurately. Loopback does not authenticate it. UTC acquisition time rejects old queued packets and requires a synchronized gateway. Steady time governs expiration. Increasing boot identifiers distinguish a reboot from an old transmission. High packet rates can cause packet loss or coalescing. A blocked UI can delay presentation and expiration. This is a monitoring interface with no flight-critical timing guarantees.
