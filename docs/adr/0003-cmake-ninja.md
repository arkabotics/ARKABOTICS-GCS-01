# ADR 0003 | Use target-based CMake, Ninja and CTest

**Status** · Proposed for M01 review. The product brief specifies this build family.

## Context

The team needs one inspectable dependency graph for native code, QML resources, test binaries and eventually cross-compilation. Local and automated builds must agree about compiler flags, generated Qt sources and test discovery.

## Decision

Use CMake targets with narrowly scoped include paths and explicit public and private links. Use Qt's supported CMake integration for generated sources and QML modules. Use Ninja for normal out-of-source builds and CTest for discovery and execution. Plan shared configure, build and test presets for developers and GitHub Actions. Keep machine-specific Qt paths and SDK locations outside tracked presets. Select minimum versions in M02 after checking Qt macros, preset schema and desktop toolchains.

## Alternatives considered

- qmake has familiar Qt integration but would make the intended target graph, shared presets and CTest workflow harder to express consistently.
- Maintaining separate IDE project files and Linux build scripts risks divergent generated sources, flags and tests.
- Other native build systems would require validating another Qt integration and deployment path without solving a demonstrated gap.

## Consequences and review

Build configuration becomes part of architecture enforcement. Transitive includes can still leak dependencies, so inspect both the graph and public headers. Ninja requires a correctly initialized compiler environment, especially for MSVC. Separate build trees by compiler, configuration and architecture. For cross-builds distinguish host Qt tools from target libraries.

M02 must demonstrate clean configure, build, test and packaged launch on each desktop kit. Fail empty test selections and missing required plugins. Recheck the generator and toolchain file against the selected ARM SDK in M11.

See [verification strategy](../../TEST_STRATEGY.md) and [ADR 0004](0004-modular-monolith.md).
