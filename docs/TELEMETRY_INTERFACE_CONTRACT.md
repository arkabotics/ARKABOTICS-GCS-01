# Telemetry source contract

| Origin | Access and clock |
| --- | --- |
| Simulation | Seeded local timeline. Evaluate at the playback cursor. Repeated rows during a gap age with that cursor. |
| Recording | Validated local CSV. A paused cursor freezes historical age. Seek replaces the request generation. |
| Live | Reserved for [TelemetrySource](../src/contracts/include/gcs/contracts/Telemetry.h). A serialized worker calls next with a stop token. No transport is installed. |

A producer returns one bound Sample or a timestamped Fault. A future adapter must implement a cancellable wait, normalize sequence rollover and clock domains, and enforce bounded admission before handing an immutable result to the application owner. Never substitute aircraft UTC or a playback position for local steady time. Use a new session on ambiguous discontinuities. A source without a trusted capture time cannot advertise fresh aircraft data. The adapter must report this as unavailable. The test feed uses a deterministic local clock.

| Input | Application behavior |
| --- | --- |
| Different aircraft, source or session | Reject before mutation, including delayed faults |
| Negative elapsed ms, capture before open, receipt before capture or after observation | InvalidTime |
| Equal sequence | Duplicate, no timestamp refresh |
| Lower sequence or regressing elapsed, capture or receipt time | OutOfOrder, no rewind |
| Forward gap | Accept the next independent sample without interpolation |
| Age over 500 ms since capture | Stale. Preserve ordering internally. Return no current values. Exactly 500 ms remains fresh. |
| Missing or unsupported field | Missing, no numeric value. A fresh envelope can contain no measurements. |
| Nonfinite or out-of-range measurement | Invalid, no previous value. Retain valid siblings and return InvalidMeasurement. |
| Interruption or failure | Invalidate all current values, retain structured fault and require a new binding |

Reuse RawFields and FlightState. Position is a paired latitude and longitude in degrees, altitude metres MSL, speed metres per second, heading degrees in [0,360), battery percent in [0,100]. Sequence is source-local. Elapsed time is session-relative milliseconds. Reception and capture use steady time points. Source capabilities cover position, motion (altitude, speed, heading) and battery. Wire framing, parsing, time synchronization, units conversion and authentication are adapter concerns outside this release.
