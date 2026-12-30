# Linux and Ubuntu · 0.16.0-research.1

| Package | Source | Download |
| --- | --- | --- |
| Ubuntu 24.04 amd64 | `22490ff`, after MAP-01 | [Ubuntu package artifact](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52095325687/artifacts/17971030387) |
| Debian 13 ARM64 | `22490ff`, after MAP-01 | [Debian ARM64 package artifact](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52095325687/artifacts/17970234648) |

Extract the artifact ZIP and follow the [original installation guide](https://github.com/arkabotics/ARKABOTICS-GCS-01/blob/22490fff5023324759150db50837bc3ef4a62f7d/USER_GUIDE.md) with the extracted filenames. For the current installers, see [Getting started](../../../GETTING_STARTED.md). A separately distributed MAP-01 Ubuntu build passed installation and startup in a clean Ubuntu 26.04.1 container. Debian ARM64 startup was checked in emulation. Physical GPU, touchscreen and UNO Q qualification are pending.

| Feature | What shipped in these builds |
| --- | --- |
| Live View | Local clips, test pattern, compatible camera input and anonymous RTSP/H.264 over TCP. [Network video](../../../M17_NETWORK_VIDEO.md) |
| Recording and library | Independent VP8/WebM recording, timeline verification, recovery of uncertain files and a local media library. Long-run publication limits remain. [Recording changes](../../RESEARCH_0.16.0.md) |
| Map and telemetry | Synthetic training map, CSV replay and position trail. MAP-01 introduced an optional native renderer foundation. The MAP-02 Liberty workspace is a later source change. [MAP-01](../../../MAP_01.md) |
| Diagnostics | Performance profiles and engineering readings for video, recording and storage. |

[All Linux versions](../README.md)
