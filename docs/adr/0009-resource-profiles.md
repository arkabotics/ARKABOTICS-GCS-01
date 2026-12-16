# ADR 0009 | One application with explicit resource profiles

**Status** · Implemented for the shell in M05.1. [ADR 0010](0010-performance-configuration.md) supersedes launch-only selection in M05.2. Device budgets and future media policies remain provisional.

## Context

A handheld can have less available memory, storage bandwidth and cooling than a desktop. The same ARM64 processor can run under different display backends and power conditions. Hardware names cannot reliably determine the available budget. A shared mutable policy service or separate UI trees would add complexity before the project has consumers for them.

## Decision

Use a small C++ launch profile in the composition root. Pass an animation preference into the existing per-window theme and set public Qt Quick retention hints before first exposure. Balanced preserves the visible M04 animations. Embedded Efficiency retains immediate feedback. High Performance requests additional retention. Keep one window hierarchy, one set of controllers and one set of quality and integrity requirements. Keep capability reporting separate from user preference.

## Consequences

Re-exposing a window may require rebuilding its scene graph. Qt can ignore retention requests. Verify hide and restore and measure actual resident and graphics memory on each kit. A restart is required to change profile today. Review runtime preferences only when a consumer can apply them safely. Firmware control, mandatory media dependencies and device-specific branches remain outside this change.

The [guide](../../EMBEDDED_OPTIMIZATION_GUIDE.md) tracks later optional limits. [Embedded gates](../../PERFORMANCE_BUDGET.md#embedded-gates) and their measurement rules apply before any hardware claim.
