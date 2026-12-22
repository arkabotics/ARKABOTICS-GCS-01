# ADR 0019 · Separate playback cursors and live sample age

**Implemented as contracts and local tests.** The seekable simulation and CSV service can legally return an older sample during rewind. A live observation arriving late must never rewind a current instrument.

Reuse validated, unit-bearing FlightState values. Keep the random-access Source interface and add a narrow cancellable telemetry reader with a full binding and steady-clock metadata. A serialized flight-session owner checks binding, connection, sequence, time and capabilities before emitting a current snapshot. Media maintains independent session IDs, admission and shutdown. The source policy describes acquisition semantics without registering a network source.

The additional state is constant size. No new worker is started. A future adapter must supply clock correlation, binding issuance, bounded delivery, cancellation and explicit protocol errors. Its integration requires separate approval and measurement.
