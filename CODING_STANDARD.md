# Coding standard

Follow [AGENTS.md](AGENTS.md) and the [dependency rules](ARCHITECTURE.md#dependency-direction). Keep this guide specific to code that exists.

## C++ and CMake

- Use C++20 with extensions disabled. Prefer value types, explicit construction, const observations and scoped ownership. Use a non-owning pointer for a nullable borrowed object and document its owner. Mark failure-bearing return values `[[nodiscard]]` when ignoring them is unsafe.
- Use PascalCase for types, lower camel case for functions and locals, and the `gcs` namespace for project APIs. Include the declaring header first. Headers must compile without relying on transitive includes.
- Use explicit units in field names and typed durations for time. Keep validity separate from a field's value and freshness. Distinguish session time, monotonic capture time and UTC. Never encode missing data as a numeric sentinel.
- Use one owner per Qt object. Keep the GUI application alive through engine destruction. Use a receiver context for lambdas and queue callbacks that may originate on the render thread. Never mutate a window from a render-thread callback.
- Define a CMake target with its first consumer. Use the `gcs_` prefix for project libraries, file sets for exported headers and private links by default. Update the direct dependency check for reviewed changes. Never expose an entire source tree through include paths.
- Apply `gcs_options` to handwritten C++ targets. Use the project's warning flags and resolve actionable diagnostics. Keep generated Qt and third-party files outside formatting changes.

## Qt Quick

Keep QML in a declared module. Pass dependencies explicitly through required typed properties. Use a root ID for bindings that cross item scopes. Keep visual state and layout in QML and lifecycle, validation and orchestration in C++. Avoid context globals and filesystem-relative imports.

Use [shared design tokens](docs/DESIGN_SYSTEM.md) for dimensions, typography, colors and feedback. Keep hit regions at least 48 logical pixels square. Give icon buttons an accessible name. Use Qt Quick Controls semantics for mouse, touch and keyboard activation. Pass formatted readings and intent signals across the presentation boundary. Verify both themes and a missing-data state with each new component.

## Checks

After building Debug, run from the repository root with the selected Qt kit active.

```sh
find src tests -type f \( -name '*.h' -o -name '*.cpp' \) -print0 |
  xargs -0 clang-format-19 --dry-run --Werror
clang-tidy-19 -p build/debug src/*/*.cpp tests/*.cpp src/domain/media/*.cpp src/application/media/*.cpp tests/multimedia/LifecycleTest.cpp
cmake --build --preset debug --target check-qml
```

After building the [optional harness](docs/MEDIA_FOUNDATION.md) with compile commands exported, also check its adapter, root and tests.

```sh
find src/services/multimedia src/services/media_library src/app/media src/app/live -name '*.cpp' -print0 |
  xargs -0 clang-tidy-19 -p build/media tests/multimedia/VideoTest.cpp tests/multimedia/FrameTest.cpp tests/multimedia/RecordingTest.cpp tests/multimedia/LiveUiTest.cpp tests/multimedia/LibraryTest.cpp
```

The C++ checks read [.clang-format](.clang-format) and [.clang-tidy](.clang-tidy). Clang-Tidy requires generated headers and the compilation database. It treats selected diagnostics in project code as errors. Check QML with the configured kit's `qmllint` and zero warning allowance. Extend check inputs when adding source directories or QML files. Format changed C++ files with `clang-format-19 -i` and QML with the kit's `qmlformat -i`, then review the diff.

Add a failing case for each new failure path and regression tests for fixed defects. Keep platform requirements and unrun tests visible in milestone reports.

## Hot-path instrumentation

Keep direct render callbacks independent of the GUI owner. Count rejected observations, hold locks only for bounded state changes and snapshot before sorting. Use [defined timing boundaries](docs/DIAGNOSTICS.md#measurement-boundaries), explicit units and monotonic clocks. Export missing counters as null and test the difference between absent and measured zero. Keep identifying paths and raw input out of reports.
