# MAP-07 · Map deployment and release verification

## Scope

NETRA - 1 retains the Arkabotics GCS-01 deployment identifiers. The map is a read-only presentation of the vehicle position and history. Use the [release readiness report](MAP_07_READINESS.md) for evidence and open gates. The Linux native map archive is an opt-in package with separately provisioned dependencies.

## Reproduce the desktop deployment

1. Configure a Release Linux build with `GCS_MAP_MAPLIBRE=ON` and `GCS_MEDIA_GSTREAMER=ON`. Use a matching Qt 6.8+ kit and build QMapLibre Core 3.0.0 from the [pinned source](MAP_01.md) for the deployment OS and architecture.
2. Build, run CTest and run `cpack --config build/map-media/CPackConfig.cmake -B /path/to/output`. Verify the SHA-256 sidecar before extracting the archive. The native archive name ends in `-native-map`. It includes `bin/gcs`, `bin/maps/libgcs_map_native.so` and map documentation. The default archives omit that module.
3. Provide the platform's replay and recording dependencies, Qt platform and GL integration plugins, QML imports, SQLite driver, networking and TLS plugins, GStreamer plugins and MapLibre Core shared library with its native dependencies. Use a supported GL driver and OpenGL 3+ Qt Quick path. The map requires a matching plugin ABI.
4. For a reproducible Linux staging check, expose the installed runtime under `RUNTIME/lib`, `RUNTIME/qt/plugins` and `RUNTIME/qt/qml`. Run `python3 packaging/verify-map-install.py PREFIX RUNTIME sbom.cdx.json` outside the source tree. The verifier checks the stage, native provider metadata, application startup, absence of build-machine search paths, and a file-level dependency inventory. The test uses the software Qt scene graph for startup. Native rendering is tested separately on an OpenGL display. See [runtime licensing](release/MAP_RUNTIME_LICENSES.md).

A production Debian ARM64 package needs an AArch64 binary, a compatible MapLibre Core build and declared runtime dependencies for the package manager. The existing ARM64 installer rejects a map-enabled build until that runtime is integrated into the distribution. The Windows package requires separate native ABI and driver qualification. The existing telemetry fallback remains available for hosts without a compatible native renderer.

## Network and offline behavior

The public Liberty style uses HTTPS, which requires DNS, trusted TLS roots and access to the resources referenced by the style, including vector tiles, sprites and glyphs. Production URLs and provider terms can change. Preserve attribution and respect the provider request limits. This release does not download requested geographic regions. Cache-only mode reuses resources already stored in the selected profile. A live position can remain visible during a map outage. The detector does not infer that cache coverage is complete.

| Setting | Behavior |
| --- | --- |
| `GCS_MAP_STYLE_URL` | Defaults to OpenFreeMap Liberty. Supply an authorized HTTPS style, or loopback HTTP for tests. Restart the app to select another style. |
| `GCS_MAP_OFFLINE=1` | Restricts the map engine to cached resources on startup. |
| `GCS_MAP_STORAGE=cache\|data` | Selects the application's XDG cache or data area. See [cache limits and recovery](MAP_05.md). |
| Performance profile | Use the [profile and cache matrix](MAP_06.md). Economy has a separate cache. |
| `--live-position VEHICLE:PORT` | Enables the read-only local UDP bridge for one vehicle. The publisher, clock discipline and aircraft link are outside map networking. See [bridge protocol](MAP_03.md). |

Start with `gcs --map-backend-info` if the background is missing. Check that the installed map module resolves the pinned runtime. Check the Qt rendering backend and GL driver. For a cache fault, inspect free space and write permissions and close other app instances. Preserve rejected databases for diagnosis. For partial coverage, restore authorized network access and revisit the location. For a missing marker, look first at vehicle ID, freshness and GPS fix. A valid polar fix can be outside the Web Mercator map. For playback discrepancies, confirm the session source and time range.

## Architecture review

The vehicle store, bridge and canonical readings live outside the native provider. The presentation model sends coordinate and history projections to the map workspace. There, the provider factory creates the pinned renderer behind a small Qt runtime interface. A future provider can consume the same position, heading and history without replacing vehicle state or the transport. The RegionalMap contract reserves a boundary for approved offline archives.

Two boundaries require care before adding another renderer. Heading currently assumes a north-referenced, planar camera. A 3D renderer needs an explicit projection, altitude datum and camera orientation contract. QMapLibre network mode is process-wide, so simultaneous providers need ownership and isolation rules before sharing the workspace. An orthophoto or satellite provider also needs its own rights, attribution, request budget and cache policy.

The existing repository boundaries are retained. The geographic math is reusable from the domain layer. No source changes are required in the telemetry store to replace the basemap renderer.
