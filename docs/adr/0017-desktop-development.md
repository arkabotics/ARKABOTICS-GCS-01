# ADR 0017 · Shared desktop and controller application

Implemented on Linux for 0.15.1. Windows qualification is open.

## Context

A developer needs to inspect small landscape layouts without repeatedly transferring a build to ARM64. Duplicating the presentation stack would hide problems in sizing, ownership and navigation. Windows also has a different device API, handle lifetime and filesystem behavior.

## Decision

Keep a single C++ composition root and Qt Quick window. Select desktop behavior explicitly through the launch options. A fixed logical preview applies equal minimum and maximum client sizes before the first show. It suppresses fullscreen actions while preserving native Qt input routing and the host DPI policy. Emit one structured observation after the first swap. Only desktop launches default to a simulated telemetry source. A local CSV always remains an explicit choice.

Retain the optional GStreamer graph and its sole recording owner. Select the platform camera element inside the backend. Keep Windows handle admission, exclusive creation, synchronization, validation and no-replace publication behind the file and output adapters. The supported Windows SDK configuration uses the same shared release CRT in the executable and file-descriptor plugins. The debug development preset retains symbols and disables optimizations. Linux filesystem decisions do not change.

Distribute Qt privately on Ubuntu 24.04 because the system Qt predates the required 6.8 APIs. Use distribution GStreamer dependencies there. Keep the Debian ARM64 package on the platform Qt and GStreamer. Use windeployqt and a selected MSVC GStreamer runtime on Windows.

## Consequences

The SDK-free presets remain available. An installed camera factory or a graphics API cannot prove acceleration. A logical preview cannot validate touch hardware or a frame deadline. The Windows adapter needs native fault-injection and ABI tests before qualification. Keep export and deletion unavailable there until file identity and race handling are validated. See the [platform matrix](../../PLATFORM_COMPATIBILITY.md).

Run paced integration tests without competing CTest jobs. A resource failure is still a test failure. Record it separately from any subsequent run. Do not relax the recorder's queue limit, validation or success criteria to make tests pass.
