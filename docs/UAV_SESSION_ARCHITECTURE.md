# Aircraft and flight sessions

The new [application owner](../src/application/FlightSession.cpp) is a portable, independently tested contract for a future feed. The shipping application still composes the seekable simulation or CSV session and the local video session independently. No aircraft connection, command path, decoder selection or new QML screen is enabled.

```mermaid
flowchart TD
  A[Aircraft and connection identity] --> S[FlightSession]
  T[TelemetrySource contract] -->|sample or fault| S
  S -->|snapshot at observation time| P[Application presentation boundary]
  L[Simulation or CSV] --> R[Local playback Session]
  R --> P
  V[Local video source] --> M[Media session]
  M --> D[Latest preview]
  M --> W[Independent recording]
  W --> F[Verified file and recovery inventory]
  D --> Q[Qt Quick]
  P --> Q
```

A future composition root allocates nonzero opaque aircraft and source tokens and a strictly increasing session token. Use one serialized owner for the entire stream of opens, including reconnects. Scope numeric tokens to the lifetime of that owner. Never substitute IDs from the video session or a database row. Create a new owner at exhaustion only after quiescing all producers. The descriptor defines capability groups and origin. The state carries the binding, monotonic open and change times, optional UTC correlation, failure code and a time-qualified value.

```mermaid
stateDiagram-v2
  [*] --> Disconnected
  Disconnected --> Connecting : begin
  Connecting --> Available : matching ready
  Connecting --> Failed : source fault
  Connecting --> Interrupted : source lost
  Available --> Interrupted : source lost
  Available --> Failed : terminal fault
  Available --> Disconnected : close
  Connecting --> Disconnected : cancel
  Interrupted --> Connecting : newer binding
  Failed --> Connecting : newer binding
  Interrupted --> Disconnected : close
  Failed --> Disconnected : close
```

A mismatch cannot connect, replace a reading or terminate a different session. Close requires the matching binding and a timestamp at least as recent as the last transition and accepted receipt. A duplicate close is rejected. Close or fault clears the current sample immediately. A newer session enters Connecting empty. Same-session retry is rejected. The caller serializes close and new admission, requests stop, waits asynchronously for source retirement and discards queued replies for the former binding. Only a fresh snapshot may reach current instruments. Store historical records with their original identity. Observe expiry at the next requested update or a single deadline. The contract starts no polling loop, background thread or history buffer.

For local replay the existing Session continues to use request ID, session ID and seek generation. A seek invalidates displayed data while preserving the file. A live descriptor is invalid on this random-access path. See [telemetry](TELEMETRY_INTERFACE_CONTRACT.md).
