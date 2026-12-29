# MAP-07 · Release readiness

**Hold native map production deployment.** The desktop fixture can exercise rendering, telemetry, failure recovery and an installed native provider. Release qualification also requires dependable concurrent recording, a target-built runtime and hardware evidence. The operational procedure and architecture review are in [MAP-07](MAP_07.md).

## Coverage and boundaries

| Area | Executed evidence | Boundary |
| --- | --- | --- |
| Coordinates and geographic math | `map.geo-unit`, `flight.position`, `map.verification`, `map.native-render` | Checked wire scaling, nearest world copies in both directions, Web Mercator limits, valid zero coordinates and heading display at 359.99°. Wire headings outside [0, 360) are rejected. |
| Position, time and identity | `flight.position` and `map.verification` | Checked future and expired timestamps, freshness expiry, foreign IDs, duplicate and regressing sequences, no fix, invalid coordinates, loss and recovery on a new boot ID. The test covers 2D degraded and invalid uncertainty. A valid positive accuracy value is carried as metadata. No mission-specific horizontal accuracy threshold has been defined. |
| UDP, aircraft marker and trail | `map.verification` and workspace projection tests | Actual loopback UDP passes through PositionBridge and the canonical vehicle model to QML and MapLibre. Date-line neighbors stay together on screen. A pending trail refresh now publishes even if the final packet arrives during coalescing. Playback history and session-limited trails remain distinct from a persistent flight log. |
| Style replacement | `map.native-render` | Replaced a known style and checked the new framebuffer pixel, layer and camera. Selecting a different provider style in the application currently requires a restart. |
| Gestures and overlays | Workspace test cases | Pan, zoom, rotation, north-up, recenter and marker interaction are exercised in the Qt workspace. Physical touch hardware remains unverified. |
| Resource failure and timeouts | Workspace recovery and timeout fixtures | The fixture rejects styles or withholds tile responses. This simulates provider failure. Physical interface loss and WAN reconnection remain open. |
| Offline and restart | `map.offline` and the workspace camera restart | Uses separate processes. Warm cache-only rendering and partial coverage have zero new requests. |
| Storage and graphics failures | `map.geo-unit`, `map.offline`, `map.verification` | Low-space admission is injected at its numeric boundary. The suite also checks corrupt and oversized databases and Qt software fallback. Filling a physical target disk and forcing a driver or FBO failure remain open. |
| Security and trust | Protocol and packaging review | The SBC gateway and clocks must be trusted locally. The map does not establish link authenticity, geofencing or flight authority. |
| Future rendering | Architecture review | Telemetry and basemap remain separate. A second renderer would need explicit projection, camera orientation, data rights and network isolation. |

## Deployment

| Target | Evidence | Disposition |
| --- | --- | --- |
| Debian x86-64 development host | Native map archive built and checksum validated. The extracted application resolved the staged external runtime, reported QMapLibre 3.0.0 and started without build-tree search paths. | Development fixture. The historical SDK needs ICU 56. Rebuild the pinned SDK on the target distribution before release. |
| Debian ARM64 and Arduino UNO Q | Package architecture guard and cross-build configuration reviewed. | Blocked. No AArch64 SDK, compiler, emulator or board was available in this session. Verify on physical ARM64 and exercise native graphics, storage and recording under thermal load. |
| Ubuntu desktop | Linux archive and runtime verification procedure prepared. | No separate Ubuntu clean host was available. The existing Ubuntu package builder directs map-enabled builds to the separate native archive. |
| Windows desktop | Existing telemetry fallback and opt-in native plugin boundary reviewed. | No Windows host or matched native SDK was tested. |

The SDK and distro dependencies are external to the native project archive. The staged desktop SBOM inventories the app, map module, required Qt files and resolved shared libraries. Treat it as an observed inventory rather than a complete production SBOM for plugin and vendored SDK internals. See the [license register](release/MAP_RUNTIME_LICENSES.md).

## Hardware-verified capabilities

The evaluation ran on an x86-64 Linux cloud host with Qt 6.8.2, GStreamer 1.26.2, Mesa llvmpipe and a two-core quota. OpenGL rendering was exercised through software GL. Aircraft, flight radios, embedded GPU acceleration, actual camera latency and target thermal limits were unavailable. The test traffic came from local UDP, HTTP and RTSP fixtures. The map has no flight certification.

## Public service

An HTTPS HEAD request to the Liberty style returned a proxy tunnel HTTP 403 from this workspace, including an approved retry. Public CDN reachability and the current hosted style were unavailable for independent verification here. The renderer, recovery and offline claims use the local fixtures.

## Extended runtime and recording

The Economy fixture ran for 180 seconds with a moving map, active UDP telemetry, a 720p test-pattern video source and diagnostics. It completed 35 workspace switches, published 3,149 canonical samples, delivered 5,231 of 5,400 received preview frames and retained 60 diagnostic samples. UDP send to canonical publication p95 was 54.3 ms. The next-swap proxy while moving the map was 132.1 ms.

Recording started during the combined workload and sealed as incomplete after 21 frames with `writer-overloaded`. The rest of the run exercised video, map, telemetry and diagnostic continuity after that failure. It cannot establish sustained recording. Peak RSS was 244.9 MiB. Median resident memory rose from 230.4 MiB at 30–60 seconds to 236.5 MiB at 150–180 seconds. This short run shows the observed growth but does not identify its cause or establish leak freedom.

Run `python3 -B benchmarks/scripts/map-performance.py build/map-media/bin/map_workspace_test --profile efficiency --workload soak --seconds 180` on an OpenGL display. The [raw soak data](../benchmarks/results/map07-linux/soak.jsonl) contains the memory samples and capture outcome.

## Regression outcomes

The inherited run passed 42 of 47 CTest cases. The failures were `map.workspace`, `media.live_ui`, `media.live_ui_scaled`, `media.recording` and `media.rtsp`. The MAP-07 build passed 47 of 49 cases in a serial run. `map.workspace` lost its recording during the combined interaction. `media.live_ui_scaled` failed its recording and timer expectations. RTSP and the unscaled Live View passed that run, which does not erase their earlier failures. The recorder's storage fault tests passed. The added unit, native style, UDP integration and software fallback checks passed.

The independent map-only suite still runs the gesture, restart and recovery scenarios when an unrelated recording failure prevents the combined test from reaching them. Its result does not replace the combined test result.

## Leak check

A preload LeakSanitizer run of the native UDP integration passed its functional assertions and failed at process exit with 108,641 bytes in 486 allocations. Mesa GLX accounted for 108,124 bytes in 481 allocations. The same Mesa stack signatures and counts appeared in a separate OpenGL application smoke run that never opened the map. The remaining 517 bytes in the map run had GLib allocation stacks without enough caller information to attribute ownership. The no-map run also reported allocations in a separate media process. No suppressions were used. A symbolized target run and a longer soak are required for leak qualification.

A second deployment probe removed the test executable's build-tree search path and loaded the exact archived map module against the isolated runtime on Xvfb. The native UDP marker and the software fallback both passed. The probe is an engineering tool and is outside the application archive.

The independent `map.gestures-and-faults` suite passed all seven scenarios in 78.12 seconds. It checked camera restore at restart, live marker projection, style rejection and retry, tile timeout, cancellation and cache faults. After 5, 10, 15 and 20 workspace closures, resident memory was 185,924, 185,492, 186,868 and 189,296 KiB. Each fixture reported zero outstanding requests on shutdown.
