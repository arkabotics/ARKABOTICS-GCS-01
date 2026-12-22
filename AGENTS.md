# ARKABOTICS GCS-01 engineering rules

## Integrity and isolation

- Carry source completeness, accepted frames, verified file publication, indexing and deadline results separately. A playable prefix or a filename never proves success. Retain uncertain files without promotion or deletion rights.
- Reject stale session identities before mutation. Preserve units, monotonic age, missing and invalid fields. A new connection invalidates prior current data.
- Bound verification, callback lifetime, native leases and recovery scans. Keep file work off the GUI thread. Repeat cuts, contention, restart, late-observer and full decode checks with isolated fixtures. Report missed budgets and untested platforms explicitly.

## Desktop and embedded parity

- Follow [desktop development](DESKTOP_DEVELOPMENT_GUIDE.md) and the [compatibility matrix](PLATFORM_COMPATIBILITY.md). Keep window policies opt-in and retain the same QML modules, recording lifetime and performance profiles. Exercise 800×480 through 1920×1080, mouse, touch, keyboard and focus loss. Keep the original SDK-free presets usable.
- Keep native device and storage operations in adapters. Validate each kit, graphics API, plugin set and file publication protocol on its target. Test packages with developer paths removed. Distinguish CI, emulation, desktop previews and physical hardware. Never mark an unbuilt installer as shipped.

## Scope and process

- Build a video-first native touchscreen application for Windows, Linux and future ARM Linux. Prioritize responsive live presentation and independent, user-initiated local recording. Preserve synthetic and CSV telemetry and the existing design system. Exercise input with trusted local fixtures. Only the typed, opt-in RTSP adapter may open remote video. Keep addresses and secrets out of storage, reports and logs. Retire callbacks before retry, clear stale pictures and seal interrupted recordings. Keep wireless link management, upstream encoding and aircraft control outside the application.
- Work only on the assigned milestone. Inspect existing files, tool versions and local changes first. Preserve accepted behavior and unrelated edits.
- Before major changes, propose a plan covering affected modules, dependencies, risks and verification. Obtain approval for major new dependencies or architectural rewrites.
- Favor maintainability, testability and predictable resource use over feature count or visual polish. Document the problem before introducing a new abstraction. Record significant choices and their trade-offs in Architecture Decision Records.

## Design and implementation

- Use C++20, Qt 6 Quick/QML, CMake and Ninja. Use public Qt APIs. Keep the base build independent of multimedia SDKs. The optional Linux [media preset](BUILD_GUIDE.md#live-view) enables GStreamer in Live View and the separate engineering probe. Keep media SDKs and fixtures out of the default executable. Evaluate Qt Multimedia separately. Production backend selection requires target evidence. Use SQLite where structured persistence is needed. Verify the available toolchain before selecting or raising version requirements.
- Keep a modular monolith with presentation, application, domain, services and infrastructure boundaries. Keep domain logic independent of QML and platform details. Use QML for presentation and C++ for computation, validation and orchestration.
- Compose dependencies at a composition root. Depend on narrow, replaceable interfaces for simulation, playback, media, diagnostics, persistence and platform services as each becomes necessary. Keep dependencies acyclic.
- Keep media engine types, pipeline setup, pixels and per-frame events out of QML, view models and core contracts. Bind output separately. Keep [Live View](docs/adr/0013-live-view-binding.md) status tied to the active source, accepted duration and real storage readings. A disappearing view must never stop a recording. Keep stop and failure feedback reachable during navigation. Preserve preview on storage failure and never label unfinalized output as saved.
- Route recording through [application commands](src/contracts/include/gcs/contracts/VideoRecording.h). Require explicit transcode consent. Bound admission before preview replacement, check storage off the GUI thread and complete [validation and no-replace publication](docs/RECORDING_ARCHITECTURE.md#implemented-path) before one library notification. Wait asynchronously for both owners and [library jobs](docs/MEDIA_LIBRARY.md) during shutdown. Preserve the separation of publication, indexing and deletion authority. Never infer ownership from a name. Keep scanning, thumbnail creation, database work and file operations off the GUI thread.
- Make ownership, lifetimes and thread affinity explicit. Use RAII, composition, const-correctness and meaningful names. Keep public interfaces documented and classes and files focused. Avoid mutable globals and unnecessary singletons.
- Handle failures explicitly. Never hide errors, simulate successful behavior for unfinished features or leave undocumented shortcuts. Identify incomplete features and platform limitations.

## Embedded resource rules for every milestone

- Design for sustained battery-powered ARM64 use and retain x86-64 portability. Treat the UNO Q 4 GB as a reference. Detect capabilities through public APIs and report unknowns. Never infer acceleration, power or cooling from a board name.
- Use the [central performance configuration](PERFORMANCE_CONFIGURATION.md) for every new subsystem. Consume typed effective snapshots through the composition root. Keep recommendations stable, requested settings recoverable and restart requirements visible. Test all profiles and missing capabilities. Defer disruptive changes during recording or finalization. Never create separate profile logic in QML.
- Keep idle work event-driven. Justify every timer, worker, copy and cache. Suspend unused work, release large inactive resources and preserve cancellation. Use one implementation across profiles. Never silently change video quality, recording integrity, fault visibility or touch access.
- Keep [engineering collection](docs/DIAGNOSTICS.md) opt-in, bounded and removable. Use monotonic clocks, document every timing boundary and count observation loss. Distinguish negotiated values, direct counters, estimates and unavailable data. Never record input contents or infer physical display or hardware decode from a callback or factory.
- Keep Qt Quick bindings cheap and optional effects modest. Verify the active renderer. Check the deployed footprint, external storage behavior, memory growth and sustained thermals where applicable. Keep development tools, test media and long traces out of production packages.
- Apply the [embedded guide](EMBEDDED_OPTIMIZATION_GUIDE.md) and [resource gates](PERFORMANCE_BUDGET.md#embedded-gates) to each change. Compare relevant measurements with a matched baseline, explain regressions and list unmeasured target checks. Profile before adding complexity.

## Responsiveness

- Keep blocking work off the GUI thread. When using workers, define cancellation, shutdown and safe delivery of results. Bound queues, caches and history and specify what happens at capacity.
- Avoid redundant allocations, copies, UI notifications and expensive QML bindings. Measure before complex optimization. Report the platform, build and workload with measurements. Never assert unverified real-time or hardware performance.

## Verification and handoff

- Include relevant tests, build verification and documentation updates in each milestone. Use Qt Test for C++ behavior, Qt Quick Test for QML and CTest to run them. Use Clang-Format and Clang-Tidy, and automate repeatable checks in GitHub Actions as build targets are introduced.
- Run applicable checks and inspect the results. Never disable tests to pass a build. Distinguish failures, skips, unavailable checks and checks that passed. Report only observed results.
- Keep these documents current as their subjects evolve: `PRODUCT_REQUIREMENTS.md`, `ARCHITECTURE.md`, `DEVELOPMENT_PLAN.md`, `PERFORMANCE_BUDGET.md`, `CODING_STANDARD.md`, `TEST_STRATEGY.md`, `BUILD_GUIDE.md`, `DEBUGGING_GUIDE.md` and `PERFORMANCE_CONFIGURATION.md`.
- For media changes maintain [architecture](docs/MEDIA_ARCHITECTURE.md), [contracts](docs/MEDIA_INTERFACE_CONTRACT.md), [recording](docs/RECORDING_ARCHITECTURE.md) and [measurement gates](docs/PERFORMANCE_BUDGET.md). Separate observed capabilities, assumptions and qualification evidence.
- End each milestone with changes, affected files and modules, architectural decisions, build and test commands, actual results, measurements if available, known defects and limitations, and the suggested next milestone.
