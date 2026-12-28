# Supporting workspaces

## Using the application

With the media build, select **ARKABOTICS** in Live View and choose a workspace. The base build opens the telemetry overview. The shared header controls telemetry only. **View** returns to the primary workspace. The capture strip exposes Stop and recording faults away from Live View. The source, writer and library remain owned by the existing media controller.

- **Map** uses [OpenFreeMap Liberty](MAP_02.md) in the native OpenGL build. Use the wheel or pinch to zoom, drag to pan, twist to rotate, and select **North up** to clear rotation. The default build displays a built-in, north-up synthetic training sheet. Start the simulation from the header or launch with a trusted local telemetry CSV. Drag to pan after zooming with + or −. Recenter on the current point or sheet center. Turn the trail off to suspend historical position projection. Drag the time slider and release to pause for review. The marker is hidden for missing, invalid, stale and out-of-coverage positions. Reported coordinates remain readable when outside the sheet.
- **Health** separates the computer, telemetry source and application. The device column reuses the hardware probe and its profile cadence. Pause device probes independently of Setup. Manual refresh requires probes to be enabled. The latest device readings remain visible during a pause. A pending probe can finish. Sample age is telemetry cursor time minus observation time. Discarded replies count rejected source completions. A simulated subsystem fault is explicitly labeled. Application status reflects the video source, recorder, recording storage and journal. Unavailable metrics never imply a healthy zero.
- **Inputs** shows window-relative pointer coordinates, pressed mouse buttons, simultaneous touch contacts and held key count. Move or press inside the grid. The cursor tracks the first active touch or the local mouse. The input filter observes the active window only and returns control to Qt. No key text, key identities, button sequences or motion histories are stored. Normal UI controls remain active. This page has no device command output.
- **Logs → Events** shows newest first. Filter by severity or the hour preceding filter selection. UTC is wall time. An optional millisecond offset refers to the telemetry session at that event. Prior event records are informational and never initiate seeks. Pause event collection independently of recording, error notices or Engineering diagnostics. Pause and resume are themselves logged. This toggle resets at launch.
- **Logs → Telemetry** shows indexed rows of the current simulation or CSV. Find a time, page with Previous and Next, then select a row to pause and display that time on Map. This never seeks or pairs a video. The time selector locates a page, while the map slider changes playback. Use the header to resume. The current input is discarded on Stop.
- **Setup** retains the existing [performance preferences](../PERFORMANCE_CONFIGURATION.md) with Apply, Discard and Restore defaults. **About** shows the CMake project version, runtime Qt, kernel, CPU architecture and Qt ABI alongside device and renderer readings. The project version and engineering milestone number are separate.

Example commands after the [media build](../BUILD_GUIDE.md#live-view) follow.

```sh
build/media/bin/gcs --scenario missing
build/media/bin/gcs --scenario subsystem-failure
build/media/bin/gcs --recording "$PWD/tests/fixtures/flight.csv"
```

## Boundaries and resource limits

| Consumer | Work and limits | Inactive behavior |
| --- | --- | --- |
| Map | 1,200 × 720 vector sheet in logical units. 1×, 2× or 4×. Review at most 2,000 source slots from the previous 120 s. Suppress ordinary map refreshes closer than 150 ms of telemetry time. Phase changes and backwards seeks update immediately. | Destroy the page and its projected paths on departure or minimization. With the trail disabled, only the current fix is projected. |
| Host and source health | Existing worker with one hardware request at a time, manual, 5 s or 1 s according to effective settings. Health formats source snapshots on demand, typically twice per second plus transitions and faults. | Host refresh scheduling stops on losing active visibility or leaving Health and Setup. No second probing service. |
| Inputs | Immediate press, release and cancellation. One 50 ms single-shot coalesces motion. No continuous timer. Device destruction, focus loss, cancellation or detachment clears held state. | Detach the window filter and release state. |
| Timeline | 50 rows per page. Indexed lookup by sequence and binary search by time. CSV uses the same validated immutable vector. Simulation regenerates the requested index from its scenario and seed. | No polling or second playback session. Release the page. |
| Events | 20 rows per page. Retain the latest 256 entries in memory and on disk. Serialize at most 64 inserts per worker batch. A one-shot 300 ms delay groups edges. Queue 512 pending with the last 32 reserved for errors. | Page formatting and list delegates stop. Low-rate lifecycle logging continues across navigation unless paused. |
| Setup | One profile-controlled Loader, one shared settings controller. System information uses Qt public APIs. | The existing keep-Setup preference controls retention. No dedicated About timer or worker. |

The offline sheet is equirectangular in WGS 84 degrees. The upper left is 76.982° E, 12.030° N. The lower right is 77.042° E, 11.994° N. The scale is 20,000 logical map units per degree. Break tracks across missing, invalid or uncovered samples, intervals over 500 ms and jumps over 200 map units, including seed wrap. Isolated points do not form lines. The decorative terrain, roads and water are fictional. The map is for local visualization only. No tile server, external map SDK, geographic dataset, location service or aircraft communication is used. Arbitrary raster import and geodetic distance measurement are outside this implementation.

## Storage and failure behavior

The application supplies an event store through a C++ callable. With Qt SQL and its SQLite driver it writes `events.sqlite` under `QStandardPaths::AppLocalDataLocation`, separately from the media index and recordings. The worker creates a unique named connection per batch and closes it on the same thread. Schema version 1 stores UTC milliseconds, category, severity, stable code and optional telemetry offset. The display formats the title locally. No file paths, coordinates, key data, video or free-form error strings enter the database.

Retention deletes older rows inside the insert transaction. The database page limit is 1 MiB. The local volume must report at least 3 MiB available for the database, rollback and working space. The 256-entry cap is intentionally below the product ceiling. The in-memory projection reflects the current process and the history read at startup. Concurrent application instances do not synchronize their visible lists. Event overflow is counted. Persisted history may be incomplete after abrupt power loss, queue exhaustion or a storage error. A failed store preserves the current in-memory view, marks incomplete history and disables further writes for that launch. Inspect the directory and permissions before restarting. No automatic deletion or repair of an incompatible database occurs. Graceful shutdown waits asynchronously for accepted batches after the session owners finish.

See [ADR 0016](adr/0016-supporting-workspaces.md) and the [M12 results](../benchmarks/results/m12-linux/README.md).
