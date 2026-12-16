# ADR 0004 | Use one process with enforceable module boundaries

**Status** · Proposed for M01 review. The product brief specifies a modular monolith.

## Context

The viewer operates offline. Several workspaces share one session clock, a bounded source and local resources. File, storage, graphics and media implementations must remain replaceable without requiring distributed deployment or duplicate copies of session state.

## Decision

Use one executable with a composition root and explicitly directed build targets. The domain owns pure values and rules. The application owns use cases and narrow contracts. Services implement algorithms. Infrastructure adapts Qt, SQLite, local files and the operating system. Presentation depends on the submitted commands and published projections. The root supplies concrete dependencies and connection lifetimes.

Keep a single authority for session transitions. Communicate across worker boundaries with bounded messages carrying operation identity. Use direct in-process calls for inexpensive same-thread work. Create a boundary when a real consumer needs isolation or substitution. Do not build a runtime plugin system.

## Alternatives considered

- A single application target with direct UI-to-adapter calls makes features inexpensive to start but permits dependency cycles and couples tests to platform services.
- Separate services per workspace would introduce failure recovery, versioning and synchronization across processes for data that already shares one owner.
- A general event bus would obscure ownership, admission, ordering and cancellation of critical commands.

## Consequences and review

A single package simplifies offline deployment and source sharing. A decoder crash or blocking native library can still affect the whole process. Modular structure alone provides no fault containment. Test slow consumers, hard teardown, malformed assets and reversed completions. Reconsider a dedicated process for a specific unsafe backend if input trust or measured stability warrants it.

M02 checks allowed targets and public headers. M03 delivered simulation and CSV replay with an injected clock and source. The [M05 revision](0007-media-backend.md) keeps one process and gives live video a lifecycle independent of the telemetry clock. Record any proposed boundary exception before adding the dependency.

See the [architecture](../../ARCHITECTURE.md) and [development order](../../DEVELOPMENT_PLAN.md#development-order).
