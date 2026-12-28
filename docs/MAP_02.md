# MAP-02 · Liberty in the Map workspace

Enable `GCS_MAP_MAPLIBRE` with the exact QMapLibre Core 3.0.0 kit specified in [MAP-01](MAP_01.md). Select **Map** in the existing shell. The default URL is `https://tiles.openfreemap.org/styles/liberty`. Set `GCS_MAP_STYLE_URL` before launch to use a compatible self-hosted style. The provider accepts HTTPS and loopback HTTP. Attribution covers OpenFreeMap, OpenMapTiles and OpenStreetMap. A deployment using different content must review the credits for that content. Hosted requests disclose the viewed area to the provider. See the [MAP-01 license review](MAP_01.md#licensing-service-terms-and-attribution) and [OpenFreeMap terms](https://openfreemap.org/tos/).

The native item opens on demand in an OpenGL scene graph with GL major version 3 or later. Other graphics backends, missing modules and SDK-free kits retain the built-in training sheet. No launcher or package selects a different graphics API for the map. The app can report module availability with `--map-backend-info`.

## Controls and storage

Drag to pan. The wheel and two-finger pinch zoom around the pointer or gesture center. Twist to rotate, select **North up** to restore orientation, or recenter on the current valid telemetry position. The scale bar spans 80 logical pixels at the latitude of the camera center. The header shows the camera center and the footer shows the telemetry position. Trail visibility and the review slider retain their existing session behavior.

MapStorage publishes center, zoom and bearing to `map.json` beside `performance.json` using the shared atomic settings writer. It coalesces camera updates, retains the latest camera between workspace instances and validates stored coordinates and schema on load. Invalid viewport files are preserved. The per-user OpenFreeMap cache is separate from settings, recordings and the library. Its SDK target is 32 MiB. Admission checks the cache volume against the recorder floor, closing reserve, write window and cache budget. SQLite auxiliary files, OS buffers and GPU allocations fall outside that target. This cache provides no guarantee of offline coverage.

## Ownership and failures

The GUI thread owns the camera and validated WGS 84 overlay. Each segment preserves a continuous longitude through the antimeridian. The existing history window limits inspection to 2,000 samples and 120 seconds. The render thread owns the framebuffer and MapLibre renderer. A shared lifetime extends through the final render pass and QObject deletion returns to the owner thread. The surface follows logical size and DPR, and caps DPR at one when the effective detail setting is disabled. Page destruction retires the map and its timers. The video surface and recorder retain their original owners.

A style or resource load failure, or a 12-second incomplete-frame deadline, returns the operator to the labeled training sheet. Two automatic retries use delays of one and two seconds. **Retry map** starts a fresh attempt after exhaustion. The SDK exposes style, frame and map-loading notifications. A fully rendered frame can contain missing or malformed individual tiles that v3.0.0 reports only in its native diagnostic log. Frame completion alone cannot verify geographic coverage. No region downloader or offline coverage indicator is included.

## Reproduce on Linux

With the Qt/media environment active and the pinned SDK and its runtime dependencies available, run from the checkout root.

```sh
cmake --preset media -B build/map-media -DGCS_MAP_MAPLIBRE=ON -DQMapLibre_DIR=/path/to/lib64/cmake/QMapLibre
cmake --build build/map-media --parallel 3
QT_QPA_PLATFORM=xcb ctest --test-dir build/map-media --output-on-failure
cmake --build build/map-media --target check-qml
```

Use a GL-capable display for the native tests. The map workspace regression serves a generated MVT polygon on loopback. It checks decoded geometry against distinct background and fill colors. Set `GCS_CAPTURE_DIR` to an existing directory to save snapshots. This fixture is separate from the Zürich street-data demonstration. Ordinary media tests retain their existing software/offscreen configuration.

## Observed results

Branch `work` started clean at `675d19185e88312b1e6ccbee53f836540dbf60dc`. The tested tree includes the MAP-02 working changes on `22490fff5023324759150db50837bc3ef4a62f7d`, after a fast-forward to the MAP-01 baseline. The host was Debian 13 amd64 with Qt 6.8.2, GStreamer 1.26.2, X11 and OpenGL on Mesa llvmpipe (LLVM 19.1.7). This development run used the hash-checked QMapLibre 3.0.0 Linux binary built for Qt 6.7.3 and its ICU 56 dependency. Production kits still require matching target builds.

| Check | Observation |
| --- | --- |
| Release media preset with native map option enabled | Build succeeded. All 45 CTest cases passed in 156.07 s, including RTSP, frame delivery, recording, library, lifecycle, both Live UI scales, framebuffer output and Map workspace tests. |
| Release preset with the map option disabled | Build succeeded. All 28 tests passed in 12.66 s. |
| Core and static checks | Qt-free core configure and build, zero-warning QML lint, Clang-Format on touched C++ and Clang-Tidy on the provider, surface, storage, module loader and history model all exited 0. |
| Input, history and persistence | Mouse drag and wheel, synthesized two-finger pinch and rotation, north-up, recenter, trail toggle and camera restoration passed. The saved center and scale survived a fresh process. The recording and navigation checks used disposable output directories. |
| Failures | Invalid style and withheld tile responses each exhausted three application attempts, exposed manual retry and recovered when the fixture resumed service. A pending style connection closed when the page was left, before process exit. The cache-path obstruction recovered after storage was restored. Final outstanding loopback requests were zero in all six scenarios. |
| Recording while navigating | The loopback vector test opened and closed the map 20 times with 720p30 recording active. The recorder verified 221 frames, published 5,571,203 bytes in 761 ms after Stop and reopened the clip in the media library. Closed-page RSS at cycles 5, 10, 15 and 20 was 234, 240, 240 and 237 MiB respectively. |
| Liberty street-map run | Opened the production application on a local Zürich dataset, started recording, navigated to Map, panned, zoomed, returned to Live View and stopped. FFprobe counted 195 VP8 frames at 1280×720, 30 fps, 6.5 s and 4,906,356 bytes. Full FFmpeg decode with `-xerror` and playback through `gcs --video-file … --media-smoke-test` both exited 0. |
| Hosted service | The Cloud proxy denied the public Liberty endpoint. The actual application showed the training sheet and retry control after three failed loads. Public availability, deployed terms and the current hosted style/asset combination remain unverified from this environment. |

### Screenshot sources

The application rendered the upstream Liberty style and sprite files at revision `006ea5796803ba2df4330888836cb0a8f17473b4`, with Noto glyphs from the style project's documented MapLibre demotiles source. A loopback server pointed asset URLs at local files and supplied OpenMapTiles Zürich 3.15.0 from the TileServer GL sample MBTiles (SHA-256 `542cc1b48e16a95caa8dfce8128a478c3b53526507e7c0c950dcdcffdfb839f9`). The yellow line is synthetic telemetry replayed from a local CSV. Geography and telemetry have independent sources. [Liberty style and licenses](https://github.com/hyperknot/openfreemap-styles/tree/006ea5796803ba2df4330888836cb0a8f17473b4) · [Glyphs](https://github.com/maplibre/demotiles/tree/601ae60796ceceda2cbd2ed3d2ea92d17a84be4b/font) · [Zürich sample](https://github.com/maptiler/tileserver-gl/releases/tag/v1.3.0)

![Zürich Liberty basemap, synthetic replay trail and active video recording](maps/liberty-zurich-recording.png)

Map style and attribution: [OpenFreeMap](https://openfreemap.org/) · [© OpenMapTiles](https://openmaptiles.org/) · [© OpenStreetMap contributors](https://www.openstreetmap.org/copyright).

![800 by 480 Map workspace after a failed style load, with the training sheet and Retry map control](maps/compact-recovery.png)

### Resource comparison

A paired 800×480 desktop run used the same media binary, test-pattern preview, telemetry CSV with no positions, camera seed, 20 workspace visits and mouse drag sequence. The baseline used a copy of the executable without its optional module. The native run loaded the local Zürich style with a cold private cache. No recording ran during this pair. Process CPU includes the CPU cost of software GL; 100% denotes one core. RSS was sampled 350 ms after returning to Live View.

| Workload | Elapsed | CPU | Closed-page RSS, final ten cycles | Final closed-page RSS | Map database and sidecars |
| --- | ---: | ---: | ---: | ---: | ---: |
| Training sheet | 23.48 s | 26.1% | 172.8–176.5 MiB | 173.0 MiB | 0 |
| Liberty | 23.74 s | 128.0% | 352.9–379.5 MiB | 360.0 MiB | 1,253,376 bytes |

Liberty incurred substantial CPU and resident memory costs on llvmpipe. Closed-page memory rose through warm-up and fluctuated across the final ten visits. The short run cannot establish a sustained memory bound. Physical touch, GPU memory, hardware-accelerated video, storage contention, battery use and sustained thermals remain open on Arka-UNOQ. Windows and Ubuntu native-map packaging and graphics-driver qualification also remain open. Keep the optional build flag until those target gates and direct hosted-service checks pass.

## Changed files

| Area | Files |
| --- | --- |
| Application and module loading | `src/app/MapBackendInfo.cpp`, `src/app/MapBackendInfo.h`, `src/app/main.cpp` |
| Native provider, camera, storage and renderer | `src/services/maps/CMakeLists.txt`, `NativeProvider.cpp`, `MapStorage.cpp`, `MapStorage.h`, `MapSurface.cpp`, `MapSurface.h` in the same directory |
| Settings infrastructure | `src/infrastructure/CMakeLists.txt`, `src/infrastructure/JsonSettings.cpp`, `src/infrastructure/include/gcs/infrastructure/SettingsFile.h` |
| History and shell | `src/presentation/HistoryModel.cpp`, `src/presentation/include/gcs/presentation/HistoryModel.h`, `src/shell/CMakeLists.txt`, `src/shell/Main.qml`, `src/shell/MapPage.qml`, `src/shell/NativeMapOverlay.qml` |
| Regression coverage | `tests/CMakeLists.txt`, `tests/WorkspaceTest.cpp`, `tests/maps/WorkspaceRenderTest.cpp`, `tests/maps/workspace_test.py` |
| Guides and evidence | `README.md`, `BUILD_GUIDE.md`, `DEVELOPMENT_PLAN.md`, `docs/WORKSPACES.md`, `docs/MAP_02.md`, `docs/maps/liberty-zurich-recording.png`, `docs/maps/compact-recovery.png` |
