<p align="center">
  <img src="src/app/arkabotics-gcs.svg" width="88" alt="Arkabotics emblem">
</p>
<h1 align="center">NETRA - 1</h1>
<p align="center"><strong>Video, recording and telemetry in a native touchscreen workspace.</strong></p>
<p align="center">A research application for Linux desktops, Debian ARM64 controllers and Windows.</p>
<p align="center">
  <a href="docs/GETTING_STARTED.md#downloads"><img src="docs/release/install-now.svg" alt="Install now" width="184" height="46"></a>
</p>
<p align="center">
  <a href="docs/GETTING_STARTED.md">Installation guide</a> ·
  <a href="#linux-and-ubuntu-versions">Linux versions</a> ·
  <a href="#features">Features</a> ·
  <a href="#screenshots">Screenshots</a> ·
  <a href="USER_GUIDE.md">User guide</a> ·
  <a href="BUILD_GUIDE.md">Build from source</a>
</p>

![Live View playing a local demonstration video](docs/release/screenshots/live.png)

NETRA - 1 brings video viewing, local recording, a media library and telemetry review into one touch-friendly application. It is built for hands-on UAV ground-station research, with desktop development and compact Linux hardware in mind.

**Research prerelease · 0.16.0-research.2** · [Release notes](docs/release/linux/0.16.0-research.2/README.md)

Both Linux installers include Live View, recording, the media library and telemetry on a training map. For OpenFreeMap Liberty, choose the separate native map archive. Flight commands and mission planning are outside this release.

## Choose your version

| Platform | Download | How to run |
| --- | --- | --- |
| **Ubuntu 24.04 · Intel/AMD 64-bit** | [Download .deb](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-ubuntu-24.04-amd64.deb) | [Install and launch on Ubuntu](docs/GETTING_STARTED.md#ubuntu) |
| **Debian 13 · ARM64 / Arduino UNO Q** | [Download .deb](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-debian-13-arm64.deb) | [Install and launch on the board](docs/GETTING_STARTED.md#debian-arm64--arduino-uno-q) |
| **Linux x86-64 · OpenFreeMap** | [Native map .tar.gz](https://raw.githubusercontent.com/arkabotics/ARKABOTICS-GCS-01/0046948d96b052b2797f36c784ef783dc1701e23/docs/release/linux/0.16.0-research.2/arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz) | [Set up the external runtime and launch](docs/GETTING_STARTED.md#native-map-archive) |
| **Windows x64 · Telemetry** | [Download .exe](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-windows-x64-telemetry-setup.exe) | [Installation and first launch](docs/GETTING_STARTED.md#windows) |

[Check your architecture and verify downloads](docs/GETTING_STARTED.md#downloads) before installing. Physical UNO Q validation is pending.

## Linux and Ubuntu versions

| Version | Downloads | Highlights | Version README |
| --- | --- | --- | --- |
| **0.16.0-research.2** | [Ubuntu amd64](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-ubuntu-24.04-amd64.deb) · [Debian ARM64](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-debian-13-arm64.deb) · [Linux x86-64 archive](https://raw.githubusercontent.com/arkabotics/ARKABOTICS-GCS-01/0046948d96b052b2797f36c784ef783dc1701e23/docs/release/linux/0.16.0-research.2/arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz) | Read-only UDP telemetry and trails. The archive adds Liberty, cache-only mode and map performance profiles. | [Install and features](docs/release/linux/0.16.0-research.2/README.md) |
| **0.16.0-research.1** | Ubuntu amd64, Debian 13 ARM64 | RTSP/H.264, recording integrity and recovery, media library, telemetry review | [Install and features](docs/release/linux/0.16.0-research.1/README.md) |
| **0.15.1-research.1** | Ubuntu amd64 | Desktop resize and fullscreen, controller previews, local video and recording | [Package and features](docs/release/linux/0.15.1-research.1/README.md) |
| **0.15.0-research.1** | Linux x86-64, Debian ARM64 | Local video and recording, media library, offline telemetry and diagnostics | [Package and features](docs/release/linux/0.15.0-research.1/README.md) |

[Linux package history and distribution details](docs/release/linux/README.md)

## Features

| Workspace | What you can do |
| --- | --- |
| **Live View** | View supported local video, camera input, test patterns and anonymous RTSP/H.264 streams. Inspect source format, hide overlays and use fullscreen viewing. |
| **Recording** | Start and stop local VP8/WebM recording while viewing video. See duration and storage availability. Recording continues across workspace navigation and validates output before publication. |
| **Media library** | Browse thumbnails, search and sort recordings, inspect metadata, play and seek, export files and confirm deletion of eligible recordings. |
| **Map & telemetry** | Follow [live gateway](docs/MAP_03.md), simulated or recorded positions on the training sheet or the optional Liberty basemap. Pan, zoom, recenter, show the trail and scrub through recorded telemetry. [Cache-only mode](docs/MAP_05.md) reuses available resources without promising regional coverage. |
| **Health, Inputs & Logs** | Inspect available system and service status, visualize local input, and review application events. |
| **Settings** | Select day or night appearance, performance preferences and desktop or fullscreen operation. Use Auto, Efficiency, Balanced, High Performance or Custom profiles. |
| **Engineering** | Inspect available CPU, memory, frame, recording and storage measurements. Export reports and review bounded histories. |

Video, recording, library and multimedia diagnostics require the multimedia edition. Hardware metrics depend on platform support. Network video currently has conditional qualification at 720p30 on the tested Linux host. Recording overload, extended-operation and target-hardware gates remain open. [Network verification](docs/M17_VERIFICATION.md) · [Recording validation](docs/MILESTONE_16_VALIDATION_REPORT.md)

## Screenshots

These captures show the existing research interface using local demonstration media and synthetic data. They were recorded for the M15 documentation.

<table>
  <tr>
    <td width="50%"><img src="docs/release/screenshots/recording.png" alt="Recording controls in Arkabotics Live View"><br><strong>Recording</strong><br>Keep capture visible while working.</td>
    <td width="50%"><img src="docs/release/screenshots/map.png" alt="Synthetic offline map with a recorded position trail"><br><strong>Map &amp; telemetry</strong><br>Review positions and a historical trail.</td>
  </tr>
  <tr>
    <td colspan="2"><img src="docs/release/screenshots/engineering.png" alt="Arkabotics engineering diagnostics workspace"><br><strong>Engineering diagnostics</strong><br>Inspect measurements from the running application.</td>
  </tr>
</table>

## First launch

Open the application and start with the test pattern in the multimedia edition. Use the source menu to select a supported file or network stream. The red recording control opens recording options. The library button opens saved media, and the gear opens Settings.

In the Windows telemetry edition, choose **Start simulation** to explore the workspaces. The [installation guide](docs/GETTING_STARTED.md) provides exact commands for each platform.

## Inside the project

C++20 · Qt 6.8 · Qt Quick/QML · GStreamer · SQLite · CMake · Ninja

The application uses a modular monolith. C++ owns data validation, sessions and services. QML presents state and handles interaction. Platform adapters contain operating-system dependencies.

```text
src/
  domain/          Typed data, validity and session contracts
  contracts/       Service interfaces
  application/     State coordination and policies
  services/        Simulation, multimedia, recording and storage
  infrastructure/  Platform and persistence adapters
  presentation/    C++ models consumed by QML
  shell/           QML workspaces and reusable components
  app/             Bootstrap, composition and desktop entry points
tests/              Unit, integration, multimedia and UI checks
benchmarks/         Workloads, scripts and measured results
packaging/          Linux and Windows distribution tools
scripts/            Platform setup, build and launch helpers
docs/               Architecture, audits, screenshots and decisions
```

## Documentation

| I want to… | Read |
| --- | --- |
| Install and run the app | [Getting started](docs/GETTING_STARTED.md) |
| Learn the controls | [User guide](USER_GUIDE.md) |
| Set up a development machine | [Desktop development](DESKTOP_DEVELOPMENT_GUIDE.md) · [Build guide](BUILD_GUIDE.md) |
| Understand the design | [Architecture](ARCHITECTURE.md) · [Multimedia](docs/MEDIA_ARCHITECTURE.md) · [Recording](docs/RECORDING_ARCHITECTURE.md) |
| Check platform support | [Compatibility matrix](PLATFORM_COMPATIBILITY.md) · [Embedded Linux](docs/EMBEDDED_LINUX.md) |
| Review validation and limitations | [Test strategy](TEST_STRATEGY.md) · [Benchmarks](benchmarks/README.md) · [Performance budgets](PERFORMANCE_BUDGET.md) |
| Follow upcoming work | [Development plan](DEVELOPMENT_PLAN.md) · [Native map foundation](docs/MAP_01.md) |
| Diagnose a problem | [Debugging guide](DEBUGGING_GUIDE.md) · [Recovery guide](docs/FAILURE_RECOVERY_GUIDE.md) |

### Research history

[Prototype release](RELEASE.md) · [Desktop development](DESKTOP_DEVELOPMENT_GUIDE.md) · [M16 hardening](docs/release/RESEARCH_0.16.0.md) · [M17 network video](docs/M17_NETWORK_VIDEO.md) · [MAP-01 compatibility audit](docs/MAP_01.md)

### Third-party software

Dependency and bundled-asset notices are documented in [Third-party notices](docs/release/THIRD_PARTY.md) and the [map license audit](docs/MAP_01.md#licensing-service-terms-and-attribution). A project-wide source license has yet to be selected.
