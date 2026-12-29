# NETRA - 1 · 0.16.0-research.2

Linux x86-64 native map research prerelease. The archive was staged and started on Debian 13 x86-64 with an isolated runtime. [GitHub prerelease and source](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/tag/v0.16.0-research.2)

| Package | Platform | Highlights |
| --- | --- | --- |
| [Native map archive](arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz?raw=1) and [SHA-256 checksum](arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz.sha256) | Linux x86-64 | OpenFreeMap Liberty rendering, UDP aircraft position, trail display and offline cache |
| [Desktop SBOM](desktop-stage.cdx.json) | Linux x86-64 verification stage | Observed application, Qt and MapLibre runtime files and hashes |

| Feature | What changed |
| --- | --- |
| Position and history | Validated live position, heading, refreshed trails and date-line handling |
| Offline operation | Persistent cache, cache-only start, partial coverage and retry |
| Map performance | Economy, Balanced and Performance rendering and cache budgets |
| Verification | Unit, native rendering, staged startup, recovery and 180-second combined workload evidence |

Provide a compatible Qt, GStreamer and QMapLibre Core 3.0.0 runtime before starting the application. Check the archive against its SHA-256 sidecar. [Installation and runtime requirements](../../../MAP_07.md)

The combined map and recording workload can end with writer overload. The map fixtures used software OpenGL, and the staged SDK depends on ICU 56. This prerelease has one x86-64 archive. [Release readiness report](../../../MAP_07_READINESS.md)

[All Linux and Ubuntu versions](../README.md)
