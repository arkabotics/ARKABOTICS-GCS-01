# MAP-05 · Offline maps and network resilience

## Operating the map

Select **Cache only** to restrict MapLibre to previously stored resources. The selection follows the workspace until the application exits. Choose **Go online** to resume network use when a route is available. Use **Retry map** after restoring storage or a failed service. On systems with a Qt reachability backend, a reported disconnection switches the map to cache-only automatically. Recovery reopens the map unless the operator selected cache-only. Loopback styles are independent of Internet reachability.

Start without map Internet traffic with `GCS_MAP_OFFLINE=1 gcs`. Use `GCS_MAP_STORAGE=data` to place the cache under Qt AppLocalDataLocation instead of CacheLocation. On Linux these follow `XDG_DATA_HOME` (normally ~/.local/share) and `XDG_CACHE_HOME` (normally ~/.cache), then the organization/application subdirectory and `openfreemap/tiles.sqlite`. Configure these before launch. A different root starts a separate cache. There is no implicit move, scan or archive import. Cached locations and viewport settings can reveal viewed areas.

| Display | What the operator can infer |
| --- | --- |
| ONLINE | A frame completed and the configured style endpoint answered the online attempt's HEAD check successfully. This is a point-in-time check. |
| CACHED | MapLibre completed a frame in cache-only mode. Geographic completeness remains unverified. |
| OFFLINE COVERAGE AVAILABLE | Reserved for an authorized archive proving complete viewport coverage. Never inferred from database size, a timestamp or a rendered frame. |
| PARTIAL COVERAGE | A style is present but resource loading or reachability is incomplete or unconfirmed. Missing cache resources are flagged after 3.5 seconds. |
| MAP UNAVAILABLE | No usable style yet, renderer unavailable, storage refused, or loading failed. Live mode shows a north-up aircraft indicator centered without terrain when the fix is current. |

The aircraft-only display has no scale or geographic context. The simulation and replay fallback retains the labeled synthetic training sheet. A stale or lost aircraft has no current marker. Map status never changes vehicle validity. The address of the style endpoint is checked once after an online frame, without redirects or tile probes, with a four-second transfer timeout. Platforms without link notifications may require explicit retry. A server that rejects HEAD leaves connectivity unconfirmed. Loading failures retain the bounded retry policy from [MAP-02](MAP_02.md).

## Cache policy

- The [pinned Core settings](https://github.com/maplibre/maplibre-native-qt/blob/v3.0.0/src/core/settings.hpp) expose cache path, maximum bytes, client name and version. [Utils](https://github.com/maplibre/maplibre-native-qt/blob/v3.0.0/src/core/utils.hpp) exposes the MapLibre-wide network mode. The [Qt Location engine](https://github.com/maplibre/maplibre-native-qt/blob/v3.0.0/src/location/qt_mapping_engine.cpp) recognizes memory, directory and size parameters. This application uses Core directly. No private plugin parameters are required.
- The native engine manages ambient eviction with a 32 MiB database limit. The app checks free space and the database plus WAL, SHM and rollback journal against a 48 MiB operating limit on admission and every five seconds while active. Leave 580 MiB of recording reserve plus the operating limit free. Checks run on workers and stop when the map closes. Sampling cannot impose a hard filesystem quota between checks. Use an OS quota on shared production volumes.
- On first exclusive admission, Qt SQL opens the pinned cache read-only and runs SQLite quick_check. An unsafe link, missing QSQLITE driver, unknown schema, busy database or inaccessible volume prevents admission. A damaged or over-target database within the operating limit can be moved to one non-overwriting `tiles.sqlite.rejected` file if no sidecars exist. This file can occupy an additional 48 MiB. Further damage with no free quarantine slot, or usage over the operating limit, requires operator review while the app is closed. Never delete unverified files. Ordinary missing cache files are recreated. Cache checks do not authenticate tile contents or detect every malformed payload.
- If supplied by the server and present when the cache is opened, the displayed UTC date is the latest cached tile Last-Modified value. This is neither a geographic freshness guarantee nor a download timestamp. No regions have been downloaded. The native cache exposes no reliable per-resource download time. Future regional archives must supply a download date and attribution.

## Provider boundaries

The [published terms](https://openfreemap.org/tos/) and [quick start](https://openfreemap.org/quick_start/) returned HTTP 403 in this environment. The project's [upstream terms](https://github.com/hyperknot/openfreemap/blob/main/website/content/policies/tos.md) and [MapLibre guide](https://github.com/hyperknot/openfreemap/blob/main/website/content/how_to_use/maplibre.md) were accessible. Recheck the deployed terms before enabling any download feature.

Each offline area requires explicit user initiation, at most 3,000 tiles **and** 50 MB, a unique app User-Agent, and at most four parallel requests or the default built-in MapLibre Native offline downloader. The Qt 3.0.0 public bindings do not expose a region API that can guarantee these limits. **Region downloads are disabled.** No downloader, automatic area splitting, crawler, route prefetch or bulk population runs. Ordinary interactive rendering uses the existing Arkabotics-GCS-01 client identifier and visible attribution. The ambient cache size is unrelated to a per-download transfer limit.

## Verification

Run `ctest --test-dir build/map-media -V -R 'map[.]|flight[.]position'` with the pinned SDK, Qt SQLite plugin and an OpenGL display. The isolated server counts style, tile and HEAD requests across processes. Local tiles prove the native cache path without loading public tiles. See [ADR 0023](adr/0023-offline-map.md). Physical link transitions, provider cache headers, full-device storage exhaustion, flash wear, power-cut durability and ARM thermal behavior still need target testing.

### Linux fixture observations

On x86-64 Linux with Qt 6.8.2, QMapLibre 3.0.0, Xvfb and Mesa llvmpipe, a warm run requested one style, four tiles and one endpoint check. A new cache-only process rendered the fixture colors without increasing any request count. The fixture supplied a Last-Modified date of 2025-01-01. Removing the tiles produced partial coverage with zero new requests. Other fixture cases exercised a corrupt database, an over-target database, a 49 MiB refusal, a symlink, workspace re-entry, a cold cache and explicit reconnection.

A separate 800×480 preview used a temporary local server and a 10 Hz UDP aircraft fixture. Revoking write access to the cache directory changed the map to aircraft-only mode. Heading advanced from 028° to 088° during the failure and to 110° after access was restored and Retry map was selected. These readings demonstrate display continuity with a test sender. They provide no aircraft or physical GPU qualification.

The concurrent recording workspace test reported 251 verified frames, 6,325,979 bytes and 1,130 ms from stop to publication. Process RSS after closing the map at visits 5, 10, 15 and 20 was 242,708, 244,604, 244,928 and 246,832 KiB. This short software-rendered run cannot establish a long-term memory ceiling or power budget.
