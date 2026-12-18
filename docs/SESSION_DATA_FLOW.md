# Milestone 03 | Session data flow

The [M04 shell](DESIGN_SYSTEM.md) binds to the M03 session through an injected C++ model. Start simulation requests a new default source from the composition root. Start without options to remain idle. A scenario or recording explicitly selected on the command line starts at zero and plays at 1×. The [build guide](../BUILD_GUIDE.md) includes example launches.

## M12 indexed review

The opening worker may return a `Timeline` of pure indexed reads. The CSV implementation shares immutable validated rows. The simulation captures scenario and seed. No source pointer crosses into QML. SessionRunner clears the handle at failure or retirement. Map and Logs create short-lived HistoryModel projections. Only telemetry rows from the current session can request a review seek. Event history has no seek capability. See the [workspace limits](WORKSPACES.md).

## Boundaries

| Target | Owns | Direct dependencies of interest |
| --- | --- | --- |
| `gcs_domain` | Flight state, typed elapsed time and validity, application status, system health, transient input and historical event values | C++20 standard library |
| `gcs_contracts` | Source interface, errors, metadata, observations and snapshots | Domain |
| `gcs_application` | Admission, clock anchors, state transitions, timeouts and request identity | Contracts |
| `gcs_services` | Indexed generator and format-independent replay | Contracts |
| `gcs_files` | Local file checks, bounded reads and CSV v1 validation | Contracts and Qt Core |
| `gcs_presentation` | Read-only GUI projection, formatted readings and intent signals | Contracts, Qt Core and Qt QML |
| `gcs_bootstrap` and `gcs` | Worker dispatch, provider selection, application and engine lifetime | Application, presentation, shell, Qt Concurrent, concrete providers at the executable root |

The simulation never imports QML. An injected recording reader supplies a complete timeline to the playback service. The service checks sequence and time ordering before using binary search. No provider knows the UI, and the session does not know its provider. There is no device communication, global session, persistent history, system metrics collector or input capture in this slice.

## From cursor to view

```mermaid
flowchart TB
    Timer[GUI timer or command] --> Session[Session and monotonic clock]
    Session -->|one request| Runner[SessionRunner]
    Runner -->|move exclusive source| Work[Qt Concurrent worker]
    Work --> Sim[Seed and sample index]
    Work --> CSV[Indexed playback]
    Local[Local file and CSV adapter] -->|validated rows| CSV
    Sim --> Reply[Observation or failure]
    CSV --> Reply
    Reply -->|watcher on GUI thread| Gate[Match request and generation]
    Gate -->|current| View[SessionModel snapshot]
    Gate -->|obsolete| Drop[Count and discard]
    View --> Window[Main.session]
```

1. The composition root creates the GUI application, then the session runner and its model, then the QML engine. The engine borrows the C++ model. The engine owns the window. A page has no source lifetime responsibilities.
2. Open is legal only in Idle. It moves the new source to a worker and enters Loading. The first successful observation enters Paused. CLI autoplay then calls play. A single-row timeline ends immediately on play. Errors enter Failed with no visible observation.
3. A 50 ms precise GUI timer schedules work while loading, playing or seeking. It is a scheduling hint. Session time comes from elapsed monotonic time since the most recent play anchor. Ticks while a job is busy have no backlog. The next request uses the current time. No advancing timer runs while paused or ended.
4. Pause freezes the exact requested cursor and resolves it through the seek path. Seek clears the previous observation and increments the generation. Ordinary seeks preserve playback intent. Map and Logs use `ReviewPaused` to inspect a position in a single seek. Repeated seeks replace the target. The next available worker reads only the newest target. End holds the final sample. Play from Ended requests zero and resumes.
5. The completion callback runs on the GUI thread. It returns source ownership, checks identity, rejects future observations and publishes a coherent copy. The model ignores duplicate or older revisions. Normal sampling targets 20 Hz. State changes and explicit user commands can notify immediately.
6. Stop requests cooperative cancellation, invalidates pending data and remains in Stopping until an outstanding job acknowledges completion. Repeated stop is safe. After release a new session can open. Closing the last window keeps the event loop active until Idle. The fallback destructor requests cancellation. Jobs own their input and capture no UI objects.

## Time and failure semantics

- Flight timestamps are signed elapsed milliseconds. The first sample is at zero and sequence numbers start at zero. A monotonic capture time is local to the running process. UTC is reserved for historical correlation. These three clocks are never subtracted from one another.
- Field validity is independent of age. Missing and invalid values have no numeric payload. A valid zero remains present. Coordinates are an atomic pair. A sample remains fresh through age 500 ms and becomes stale at 501 ms of session time. A frozen cursor cannot become stale from wall time alone.
- The source health becomes degraded on an invalid or stale sample or a playing read pending for at least 1 s. A playing or seeking request fails at 5 s and initial load at 10 s. These deadlines refer to an outstanding operation, not elapsed time between rows. Cancellation is cooperative. A blocking OS call can still delay release.
- A simulated diagnostics outage is separate from source health. It leaves telemetry available. Provider exceptions become a typed source failure. The interactive shell retains a terminal error until the operator clears it. Smoke runs report it and exit unsuccessfully. In-process clients can stop a failed session and explicitly open a new one.
- The model exposes `phase`, `cursorMs`, `stale`, `flight`, `status` and `errorText`. Flight includes sequence, sample time, age, coordinates, altitude MSL in metres, speed in m/s, heading in degrees and battery percent. Inspect the validity keys before displaying values. Identifiers and sequence numbers use strings at the QML boundary to preserve 64-bit precision. Status includes source kind, duration, version, optional scenario and seed, generation, revision, discarded replies, health and any failure line.

## Deterministic scenarios

Version 1 uses 2,400 nominal samples at 50 ms intervals. The final sample is at 119,950 ms. A 32-bit unsigned seed and the zero-based index define every field. Selection never consumes a shared random stream. The generated path is only a visualization fixture.

| CLI scenario | Behavior in elapsed session time |
| --- | --- |
| `normal` | Valid position and changing numeric fields throughout |
| `delayed` | From 2,000 through 2,999 ms, use data up to 250 ms late without moving behind the last pre-delay sample |
| `missing` | Hold the 1,950 ms sample until 3,000 ms. Omit both coordinates from 3,000 through 3,999 ms. |
| `invalid` | Mark position, speed and battery invalid from 2,000 through 2,999 ms. Other fields remain usable. |
| `interrupted` | Return an interruption error for any read at or after 5,000 ms |
| `subsystem-failure` | Flag a simulated diagnostics failure from 2,000 through 2,999 ms and recover automatically |

## Recording v1

Use trusted, regular local files on a supported volume. The CLI adapter rejects URL syntax, network-share syntax, final symlinks and unsupported storage types. The initial Linux allowlist covers ext3, ext4, XFS, Btrfs, overlay, tmpfs and ZFS. Windows uses fixed drives. These checks do not secure hostile paths or prevent concurrent file replacement. Do not rely on them to sandbox untrusted inputs.

The exact header is `t_ms,lat_deg,lon_deg,alt_m,speed_mps,heading_deg,battery_pct`. Use unquoted ASCII numeric fields with decimal points, LF or CRLF, and no BOM. A final newline is optional. Rows use strictly increasing integer times. Empty measurements are missing. An incomplete coordinate pair, nonfinite number, range violation, malformed field or bad timestamp rejects the entire recording. Line numbers are one-based including the header.

Limit the file to 16 MiB, 100,000 data rows, 1 KiB per line, one hour elapsed and 16 MiB of decoded rows. Read in chunks of at most 64 KiB. Raw bytes and the candidate index temporarily coexist. Select the last row at or before the target by binary search. There is no interpolation. The two small [fixtures](../tests/fixtures/flight.csv) and [corrupt case](../tests/fixtures/corrupt.csv) are synthetic records written for this project. The corrupt case repeats the preceding timestamp on line 4.

The fixtures contain synthetic WGS 84 coordinates. The hashes below use the original LF bytes. The parser also accepts CRLF checkouts.

| File | Expected observation | SHA-256 |
| --- | --- | --- |
| `flight.csv` | Times 0, 1,000, 1,050 and 2,100 ms. At 1,025 ms the position is 12.1° N, 77.1° E and speed is 4.25 m/s. At 2,100 ms position and speed are missing. | `3794d092b3ea00087218337ae065c8ea6b3788c2cfc6e1995e9d0ab51fb7ca96` |
| `corrupt.csv` | Times 0, 1,000 and 1,000 ms. Reject the whole timeline with `InvalidTime` at line 4. | `1aa16c9061a890ae6c324164df9faf1b962b18ee88e1ff0aef2ec19f2788ecf6` |

The [execution decision](adr/0005-source-execution.md) explains worker lifetime and the trade-offs of this bounded index.
