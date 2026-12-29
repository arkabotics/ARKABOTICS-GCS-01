# MAP-06 · Embedded map performance

## Performance settings

Select the existing profile under **Setup → Performance & graphics**. The table shows the map settings used when the workspace opens. Auto uses the resolved app profile. Custom uses Economy with power saving enabled and Balanced otherwise.

| Map workload | App profile | Minimum marker interval | Trail refresh interval | Input samples kept per segment | Native update interval | Maximum map pixel ratio | Native disk cache target |
| --- | --- | ---: | ---: | --- | ---: | ---: | ---: |
| Economy | Efficiency | 125 ms | 500 ms | Every fourth sample plus segment ends | 50 ms | 0.85 | 16 MiB |
| Balanced | Balanced | 66 ms | 250 ms | Every second sample plus segment ends | 33 ms | 1.0 | 32 MiB |
| Performance | High Performance | 33 ms | 120 ms | Every sample | 16 ms | 2.0 | 32 MiB |

The intervals are scheduling targets. Qt and the display determine presentation cadence. Markers and headings use the newest published snapshot at each update. Changes in session, phase, position validity and staleness bypass the interval. The HUD and telemetry store continue publishing at their original cadence. Trail segments preserve gaps and endpoints. The input scan retains the existing bounds of 120 seconds and 2,000 samples. Marker-only updates leave projected trails intact. Camera motion shares the native frame timer so several gestures can lead to one projection.

Economy uses a separate `openfreemap-economy` cache with a 24 MiB monitored allowance. Balanced and Performance share the existing 48 MiB allowance and the resources in `openfreemap`. Expect a cold cache on first use of Economy. The active cache retains the recording space reserve. Each cache can retain one rejected file up to its monitored allowance. See [offline storage behavior](MAP_05.md).

The map workspace releases its native surface when you change workspaces, hide the window or minimize it. That stops active cache monitoring and retires native work through the existing scene graph lifetime. Native resource loading and storage checks use the SDK and Qt worker threads. Camera and overlay projection stay on the GUI thread with bounded work. The profiles do not change OS scheduling, decoder settings or recording policy.

Native drawing requires the pinned QMapLibre 3.0.0 Core OpenGL path and the application's OpenGL 3+ gate. The Qt software scene graph and other graphics APIs use the existing fallback. The GL renderer string is the relevant evidence for driver selection. Qt reporting OpenGL alone does not establish hardware acceleration. The pinned API supports styling by layer ID, but the hosted Liberty style is not versioned here with a verified extrusion-layer inventory. The profiles do not rewrite hosted layers or expose a 3D building toggle.

## Benchmark procedure

Build `map_workspace_test` with the native map and GStreamer enabled. Run the same command for each revision. Use an isolated display and avoid concurrent builds or tests. For physical qualification, run the fixture comparison first, then repeat with the intended camera, recorder destination and power supply.

```bash
python3 -B benchmarks/scripts/map-performance.py build/map-media/bin/map_workspace_test
python3 -B benchmarks/scripts/map-performance.py build/map-media/bin/map_workspace_test \
  --profile efficiency --profile high-performance --workload navigation --workload record
```

The fixture uses local vector tiles, an 800×480 Qt window, a 20 Hz UDP feed, and GStreamer test-pattern video. Each run samples the GUI for six seconds after map load. The baseline runs telemetry, video and recording in View with the native map inactive. The matched recording workload opens Map while the video pipeline and recorder stay active. The video surface is hidden on Map, which matches the application layout. Cache-only runs restart the process after warming the same cache and assert zero requests. The navigation case requests pans at 40 Hz. Requests are counted by the local server.

CPU is process time as a percentage of one core. RSS is peak observed `VmHWM`, and I/O counts kernel-reported storage bytes, which can exclude cached reads. Swap intervals represent event-driven presentation cadence and include idle gaps. The GUI timer measures delay on the event loop. Map load is time to a completed native frame. The UDP metrics cover sender to canonical publication and an approximate overlay observation. New builds also report sender to the next observed Qt swap after marker publication. That is a presentation proxy. Video metrics include received, delivered and replaced frames, time to first frame and longest ingress gap. This fixture cannot measure camera exposure to panel latency or all link-level drops.

The native surface exposes a `diagnostics` property for targeted sampling. It records map load time, native work requested and scheduled, marker and trail projections, selected framebuffer ratio, update interval and cache limit. Counts are for the current surface. They are distinct from completed GPU draws. The benchmark saves these counters relative to the map workloads.

## Qualification status

The [Linux before-and-after report](../benchmarks/results/map06-linux/README.md) records raw workload results, provisional limits for the measured cloud host and the incomplete recording result. The host used software OpenGL. GPU utilization, physical display latency and thermal behavior remain unmeasured.

On each UNO Q or generic ARM64 target, record the board, RAM, kernel, Qt kit, GL renderer, display resolution and recording medium. Repeat the no-map and matched map runs at least three times at the target video format. Use longer samples with `--seconds 300` and repeat under sustained load. Derive board-specific gates from the distribution of the matched baseline runs. Require every combined recording to save and verify, zero map requests when offline, stable memory over repeated workspace changes and continued telemetry during tile failures. Measure temperature against the board's supported limits and use an external instrument for camera-to-display latency. No empirical ARM64 numerical thresholds are available from this workspace.
