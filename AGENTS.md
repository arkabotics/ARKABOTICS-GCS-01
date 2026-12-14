# ARKABOTICS GCS-01 engineering rules

## Scope and process

- Build a native touchscreen ground station for Windows and Linux. Keep a future ARM Linux target portable. Use synthetic data, recorded telemetry and video, and local input visualization during initial development. Keep live aircraft integration out of scope.
- Work only on the assigned milestone. Inspect existing files, tool versions and local changes first. Preserve accepted behavior and unrelated edits.
- Before major changes, propose a plan covering affected modules, dependencies, risks and verification. Obtain approval for major new dependencies or architectural rewrites.
- Favor maintainability, testability and predictable resource use over feature count or visual polish. Document the problem before introducing a new abstraction. Record significant choices and their trade-offs in Architecture Decision Records.

## Design and implementation

- Use C++20, Qt 6 Quick/QML, CMake and Ninja. Use Qt Multimedia for media and SQLite where structured persistence is needed. Verify the available toolchain before selecting or raising version requirements.
- Keep a modular monolith with presentation, application, domain, services and infrastructure boundaries. Keep domain logic independent of QML and platform details. Use QML for presentation and C++ for computation, validation and orchestration.
- Compose dependencies at a composition root. Depend on narrow, replaceable interfaces for simulation, playback, media, diagnostics, persistence and platform services as each becomes necessary. Keep dependencies acyclic.
- Make ownership, lifetimes and thread affinity explicit. Use RAII, composition, const-correctness and meaningful names. Keep public interfaces documented and classes and files focused. Avoid mutable globals and unnecessary singletons.
- Handle failures explicitly. Never hide errors, simulate successful behavior for unfinished features or leave undocumented shortcuts. Identify incomplete features and platform limitations.

## Responsiveness

- Keep blocking work off the GUI thread. When using workers, define cancellation, shutdown and safe delivery of results. Bound queues, caches and history and specify what happens at capacity.
- Avoid redundant allocations, copies, UI notifications and expensive QML bindings. Measure before complex optimization. Report the platform, build and workload with measurements. Never assert unverified real-time or hardware performance.

## Verification and handoff

- Include relevant tests, build verification and documentation updates in each milestone. Use Qt Test for C++ behavior, Qt Quick Test for QML and CTest to run them. Use Clang-Format and Clang-Tidy, and automate repeatable checks in GitHub Actions as build targets are introduced.
- Run applicable checks and inspect the results. Never disable tests to pass a build. Distinguish failures, skips, unavailable checks and checks that passed. Report only observed results.
- Keep these documents current as their subjects evolve: `PRODUCT_REQUIREMENTS.md`, `ARCHITECTURE.md`, `DEVELOPMENT_PLAN.md`, `PERFORMANCE_BUDGET.md`, `CODING_STANDARD.md`, `TEST_STRATEGY.md`, `BUILD_GUIDE.md` and `DEBUGGING_GUIDE.md`.
- End each milestone with changes, affected files and modules, architectural decisions, build and test commands, actual results, measurements if available, known defects and limitations, and the suggested next milestone.
