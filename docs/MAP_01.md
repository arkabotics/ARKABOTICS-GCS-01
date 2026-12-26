# MAP-01 · Native map subsystem and qualification

## Repository and implementation boundary

Audited work branch at 675d191. C++20, Qt Quick/QML with a Qt 6.8 minimum, CMake 3.25+, Ninja. The core-only build returns before Qt discovery. The composition root builds the shell and optional multimedia stack independently. Desktop presets cover Linux and Windows, and CI exercises Qt Quick on Ubuntu 24.04 and Windows Server 2022. The media preset separately enables GStreamer. Consult the [existing platform evidence](../PLATFORM_COMPATIBILITY.md) for each baseline.

Main.qml creates MapPage through workspaceLoader. Its HistoryModel consumes SessionModel snapshots and a timeline accessor. The training sheet projects a small WGS84 rectangle using a fixed linear scale. It supports panning, two zoom steps, recenter, trail and review. History refresh is throttled at 150 ms during forward playback. Paths inspect at most 2,000 rows over 120 seconds. Missing positions, gaps and discontinuities split the trail. Snapshot validity and stale handling belong to the session. The training sheet's pixel coordinates cannot be reused as Web Mercator coordinates.

MAP-01 implements SDK discovery, a loadable provider configuration and an explicit diagnostic entry point. The regular Map tab still renders the synthetic sheet. The host compatibility test renders a local style in an offscreen framebuffer. Operator-facing tile rendering, field downloads and geospatial package distribution are subsequent work.

## Ownership and data flow

| Responsibility | Owner and contract |
| --- | --- |
| MapProvider | services/maps/NativeProvider.cpp owns QMapLibre settings. A fixed Liberty style URL, native client identifier and provisional 32 MiB cache setting are available through the module. Runtime drawing will require style JSON, vector tiles, glyphs and sprites as a consistent set. |
| MapRenderer | Future scene-graph adapter in the optional module owns render-thread GL resources. After synchronization it consumes an immutable camera and overlay snapshot. Handle resize/DPR, context loss and sceneGraphInvalidated on the owning thread. Release the renderer before destroying its context. Use the SDK projection for points and trails, including longitude wrap and polar coverage limits. |
| MapController | Extend the existing shell/bootstrap boundary when there is a visible renderer. Page activation requests a provider, generation and viewport. Opening, ready, offline, unavailable and failed states drive the UI. Cancellation invalidates queued responses. Deactivation stops rendering and cancels outstanding map requests. No extra always-on service. |
| MapViewModel and VehiclePositionModel | Extend HistoryModel's visible-page projection of SessionModel. Pass typed latitude/longitude in degrees, availability, session identity and sample age. Keep bounds and discontinuities prior to projection. Clear the current marker on a stale sample or session change. Recorded playback and synthetic data retain their source labels. Reuse existing scrub and recenter actions. |
| MapCacheManager | Give the future provider a private per-user cache separate from recordings and event SQL. Enforce byte, request and area limits, apply back-pressure, check space before downloads, and evict only owned cache entries. Preserve recording reserve. Handle full/read-only media and interrupted transfers in a worker. SQLite cache size settings alone cannot bound WAL, in-flight data, glyph textures, GPU storage or RSS. |
| MapDiagnostics | Current app option reports disabled, loaded or unavailable. Loaded means the SDK settings API succeeded. Extend the existing renderer observation and bounded diagnostics with style readiness, HTTP failures, cache usage, visible frame times, attribution and generation. Avoid logging coordinates or tile URLs. |

The existing video path uses a GStreamer worker, latest-frame inbox, independent recording tap and Surface::updatePaintNode texture creation. SettingsController observes graphicsApi after scene graph initialization. Navigation never owns the media session. A map integration must preserve render-thread scheduling and storage headroom while the recording continues across workspace switches. Keep map requests event-driven, discard stale completions, use one active map and avoid timers on inactive pages.

## Compatibility matrix

| Platform or kit | Dependency and graphics requirements | Evidence or outstanding gate |
| --- | --- | --- |
| Debian 13 x86-64 development | Qt 6.8.2, GCC 14.2, CMake 3.31.6, Ninja 1.12.1. Stable SDK's Qt 6.7.3 amd64 archive requires libicuuc.so.56. Qt uses ICU 76 on this host. | Compiled and loaded the real core from Qt 6.8.2. Rendered a 96×64 local background, checked center RGB and projected a WGS84 point under X11/llvmpipe. No physical GPU measured. |
| UNO Q 4 GB / Debian ARM64 | Native ARM64 SDK and Qt ABI, EGL/GLES-capable driver, usable compositor or EGLFS, writable bounded storage. Shared GPU memory and eMMC compete with video. | Board pending. Verify EGL configuration, ES version and extensions, shader compilation, framebuffer completeness and rendered output. Record actual SoC, driver and Qt RHI. |
| Generic Debian ARM64 | Match distro, glibc, Qt kit, ICU, GL/GLES headers and driver. Same ISA does not imply the same graphics stack. | Repeat on each supported image and board. QEMU package checks cannot establish GPU behavior. |
| Ubuntu x86-64 | Supply matching Qt 6.8 and SDK. Test X11/Wayland and deployment without developer paths. | Debian host results do not qualify Ubuntu 24.04 or newer releases for maps. |
| Windows x64 | MSVC-compatible SDK, CRT and Qt DLLs. D3D11/12 Qt Quick cannot directly consume the v3 GL framebuffer. | Keep normal backend selection and fallback UI. Qualify a separately chosen GL session with multimedia regression tests before enabling a native map there. |
| Existing base, software and core-only builds | Map option defaults OFF. No dependency lookup in these configurations. Explicit core-only plus native maps is invalid. | CPU-only training map works with the existing QML tests. Software Qt Quick and llvmpipe-backed OpenGL are distinct configurations. |

## Reproduce the dependency and test result

CMake requires QMapLibre **3.0.0 EXACT**, Core only. Tag v3.0.0 resolves to d929c783737120787b43417d9ef05da88da75dfd with native submodule 0a4e5a4474b54a36ffbe331a0f058124b5a4783a. Upstream published Linux desktop SDKs through Qt 6.7.3 for this release. For distributable kits, build from the pinned source against the target Qt, compiler and maintained system ICU. Qualify each resulting binary. Keep the official older binary and ICU 56 confined to reproducing this offline compatibility check.

From the project root, activate the normal Qt/media kit as in BUILD_GUIDE.md. The following Linux commands reproduce the qualification inputs in a fresh directory. Only the last GL test needs a usable GL display. For CI use an isolated X server with GLX and Mesa software rendering.

```bash
mapkit=$(mktemp -d)
sdk=maplibre-native-qt_v3.0.0_Qt6.7.3_Linux
curl -fL "https://github.com/maplibre/maplibre-native-qt/releases/download/v3.0.0/$sdk.tar.bz2" -o "$mapkit/sdk.tar.bz2"
curl -fL https://github.com/unicode-org/icu/releases/download/release-56-1/icu4c-56_1-RHEL6-x64.tgz -o "$mapkit/icu.tgz"
(cd "$mapkit" && echo 'aeeae35e0c79d2490f1598cdc230acbcf660b9c101add978159d149359fc8956  sdk.tar.bz2' | sha256sum -c - &&
 echo 'c3f9f1d85d0f0d5e6416f28bf5bee833a01e48521b16a5f65760c025a4d4e18e  icu.tgz' | sha256sum -c - &&
 tar -xjf sdk.tar.bz2 && mkdir icu && tar -xzf icu.tgz -C icu)
export LD_LIBRARY_PATH="$mapkit/icu/usr/local/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
cmake --preset media -B build/map-media -DGCS_MAP_MAPLIBRE=ON -DQMapLibre_DIR="$mapkit/$sdk/lib64/cmake/QMapLibre"
cmake --build build/map-media --parallel 4
QT_QPA_PLATFORM=offscreen build/map-media/bin/gcs --map-backend-info
QT_QPA_PLATFORM=xcb LIBGL_ALWAYS_SOFTWARE=1 ctest --test-dir build/map-media --output-on-failure
```

For a target source SDK, start in a fresh external directory with the target kit active.

```bash
git clone https://github.com/maplibre/maplibre-native-qt.git
git -C maplibre-native-qt checkout --detach d929c783737120787b43417d9ef05da88da75dfd
git -C maplibre-native-qt submodule update --init --recursive
qt-cmake -S maplibre-native-qt -B map-sdk-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DMLN_QT_WITH_LOCATION=OFF -DMLN_QT_WITH_WIDGETS=OFF -DCMAKE_INSTALL_PREFIX="$PWD/map-sdk"
cmake --build map-sdk-build --parallel 2
cmake --install map-sdk-build
```

Pass the directory containing the installed QMapLibreConfig.cmake via QMapLibre_DIR. Check the upstream tag's [build guide](https://github.com/maplibre/maplibre-native-qt/blob/v3.0.0/docs/Building.md) for system requirements. The source recipe is a target qualification path. This host test used the hash-checked upstream Linux binary. Build and install the optional module next to gcs in bin/maps. Its QMapLibre runtime and transitive libraries need to resolve via the platform loader. Map-enabled deployment bundles are pending.

## Licensing, service terms and attribution

| Component | Required action before redistribution or provider activation |
| --- | --- |
| Qt 6.8 | Retain the project's dynamic Qt notices, applicable LGPL/GPL or commercial terms, relinking rights and source obligations for distributed components. Check the exact module and build. The optional direct core consumes Qt Gui, Network and SQL. Qt Location and WebEngine carry their own module and third-party notices if later shipped. |
| MapLibre Native Qt | Pinned Qt core wrapper uses BSD-2-Clause. Qt/QML bindings have LGPL-3.0 or GPL alternatives. Preserve the appropriate license texts and notices. Inventory the native engine, bundled vendor libraries, ICU and any shipped platform plugins separately. |
| OpenFreeMap | Public hosting is free, as-is, without an availability guarantee. Keep attribution visible on touch layouts, including offline use. Use an identifying client User-Agent and verify it on real requests. Sending geographic tile requests exposes the viewed area to the service/CDN. |
| OpenStreetMap | ODbL 1.0. Credit OpenStreetMap contributors and link to the copyright page. If distributing a regional database, document provenance, access to the license and applicable derivative-database/share-alike obligations. |
| OpenMapTiles | Keep © OpenMapTiles attribution. Schema/design CC BY 4.0 and code BSD-3-Clause have separate notice requirements. OpenFreeMap recommends linked credits for OpenFreeMap, © OpenMapTiles and OpenStreetMap. |
| Styles, glyphs, sprites, fonts | Inventory the exact Liberty style revision and every referenced asset before bundling. Style repository MIT plus upstream design and component notices. Examples in the asset inventory include Noto Sans (OFL 1.1) and Maki icons (CC0). Preserve notices and document changes. A moving hosted style URL is not a pinned offline dataset. This change adds no third-party tile, icon, font or binary to the source tree. |

The upstream ToS source reviewed lists integrator eligibility of 18+, and offline downloads limited per user-started area to **both 3,000 tiles and 50 MB**, up to four parallel requests or MapLibre Native's default offline downloader, and a unique native application User-Agent. Larger areas require individually initiated compliant downloads or agreement with the provider. Avoid automatic area splitting. No bulk downloader is enabled here. Public terms and endpoint contents can change. The published ToS endpoint returned HTTP 403 from the audit environment. Recheck the deployed terms before enabling traffic.

[OpenFreeMap](https://openfreemap.org/) · [Quick start](https://openfreemap.org/quick_start/) · [Published terms](https://openfreemap.org/tos/) · [Upstream terms source](https://github.com/hyperknot/openfreemap/blob/main/website/content/policies/tos.md) · [Attribution](https://github.com/hyperknot/openfreemap#attribution) · [Asset notices](https://github.com/hyperknot/openfreemap-styles/blob/main/LICENSE.md) · [OSM copyright](https://www.openstreetmap.org/copyright) · [MapLibre wrapper licenses](https://github.com/maplibre/maplibre-native-qt/tree/v3.0.0/LICENSES) · [Existing distribution notices](release/THIRD_PARTY.md)

## Gates before operator use

1. Resolve and pin a representative style/tiles/sprites/glyphs set. Check style-spec and expression support in v3, tile attribution, non-Latin labels, antimeridian wrap and projection against known field landmarks. Verify offline navigation after restart and unambiguous partial coverage. Reject invalid data and distinguish network failure from stale telemetry.
2. On the physical board record image, graphics driver, Qt/SDK build, GL vendor/renderer/version, texture limits, storage and display. Test context loss, resize, suspend/resume, touch and repeated workspace changes. Verify loader failure and a missing cache volume leave the existing view usable.
3. Compare the same 720p30 preview and concurrent recording workload with map absent, idle, panning and returning to Live View. Include cold/warm cache, offline and slow-storage runs. Record RSS, CPU/GPU where measurable, queue sizes, frame p95/p99, storage writes and temperature over a sustained run. Use the existing performance budgets and verify frame counts by decoding every successful recording. Keep prior M16/M17 holds visible.
4. Package candidate SDKs for each target, inspect runtime dependencies and notices, install without developer paths, and test fallback. Decide on default enablement only after device measurements and provider review.

[Architecture decision](adr/0021-optional-native-map.md) · [Media regression baseline](M17_VERIFICATION.md) · [Resource budgets](../PERFORMANCE_BUDGET.md)

## Executed verification

| Host check | Observed result |
| --- | --- |
| Qt-free core configure/build | Exit 0 with GCS_CORE_ONLY=ON and BUILD_TESTING=OFF |
| Default desktop Debug configure/build and CTest | 28/28 in 14.19 s including disabled-backend reporting |
| Release media configure/build with GCS_MAP_MAPLIBRE=ON | Exit 0 with Qt 6.8.2 and GStreamer 1.26.2. Native module loaded and reported SDK 3.0.0, Liberty style and 33,554,432-byte cache configuration. No cache was populated. |
| Final Release CTest | 44/44 in 105.79 s, including local GL pixel/projection, both UI scales, lifecycle, recording, library and RTSP. The GL test used a private Xorg dummy display and llvmpipe (LLVM 19.1.7, 256 bits). Existing media tests retain their own software/offscreen settings. |
| Missing module | Ran an isolated copy of gcs without its maps directory. Diagnostic returned unavailable with exit 1. Normal smoke test exited 0. |
| Unresolved module dependency | With ICU 56 removed from the process search path, diagnostics reported the missing soname and exited 1. Main executable has no QMapLibre ELF dependency. |
| Explicit SDK request with CMake package discovery disabled | Configure failed as expected. |
| QML and source checks | check-qml with zero allowed warnings passed. Clang-Format 19 checks on touched C++ and git diff --check passed. |

The full media suite and the standalone framebuffer test establish separate properties. Simultaneous real tile rendering and recording, map CPU/RSS, offline cache growth, power, heat and external service uptime remain unmeasured. The next acceptance workload uses the actual Map workspace on a physical display.
