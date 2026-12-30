# NETRA - 1 · 0.16.0-research.2

[Download, verify and run](../../../GETTING_STARTED.md#downloads) · [GitHub prerelease](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/tag/v0.16.0-research.2) · [All Linux versions](../README.md)

## Linux downloads

| Target | Package | Checksum | Start after installation |
| --- | --- | --- | --- |
| Ubuntu 24.04 amd64 | [Desktop installer](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-ubuntu-24.04-amd64.deb) | [SHA-256](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-ubuntu-24.04-amd64.deb.sha256) | [`arkabotics-gcs --desktop`](../../../GETTING_STARTED.md#ubuntu) |
| Debian 13 ARM64 / UNO Q | [Board installer](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-debian-13-arm64.deb) | [SHA-256](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-debian-13-arm64.deb.sha256) | [`gcs --fullscreen`](../../../GETTING_STARTED.md#debian-arm64--arduino-uno-q) |
| Linux x86-64 with external Qt, GStreamer and QMapLibre Core 3.0.0 | [Native map archive](https://raw.githubusercontent.com/arkabotics/ARKABOTICS-GCS-01/0046948d96b052b2797f36c784ef783dc1701e23/docs/release/linux/0.16.0-research.2/arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz) | [SHA-256](https://raw.githubusercontent.com/arkabotics/ARKABOTICS-GCS-01/0046948d96b052b2797f36c784ef783dc1701e23/docs/release/linux/0.16.0-research.2/arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz.sha256) | [`./bin/gcs --desktop`](../../../GETTING_STARTED.md#native-map-archive) |

The two installers use the training map. Both support video, recording, media review and the opt-in [local position gateway](../../../MAP_03.md). Choose the archive for the native map features below.

| Feature | What changed |
| --- | --- |
| Position and history | Validated live position, heading, refreshed trails and date-line handling |
| Offline operation | Persistent cache, cache-only start, partial coverage and retry |
| Map performance | Economy, Balanced and Performance rendering and cache budgets |
| Verification | Unit, native rendering, staged startup, recovery and 180-second combined workload evidence |

## Verification and limits

The [tagged build](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52575471203) passed the Ubuntu packaging and ARM64 checks, including extracted-package startup. The Windows jobs failed and the workflow skipped its Ubuntu installation step. A separate clean Ubuntu 24.04 container verified the published checksum, installed the downloaded desktop package with APT and passed `arkabotics-gcs --desktop --media-smoke-test` with offscreen software graphics.

The [installer publication job](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52664973169) checked the artifact hashes, package metadata and original checksums before assigning the download names. The installed package name remains `arkabotics-gcs`.

The native map archive started on Debian 13 x86-64 with a staged runtime and software OpenGL. The historical SDK used ICU 56. The [desktop SBOM](desktop-stage.cdx.json) describes that stage only. Physical UNO Q testing remains open. Concurrent map use and recording can overload the writer. Keep original footage separately. [Release readiness report](../../../MAP_07_READINESS.md)
