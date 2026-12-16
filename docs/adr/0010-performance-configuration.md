# ADR 0010 | Resolve performance preferences once per session and on user commit

**Status** · Adopted for M05.2. Extends [ADR 0009](0009-resource-profiles.md) and replaces its launch-only selection and default.

## Context

The display backend is known only after Qt initializes the scene graph. Its selection must occur before the first window. The Settings page may be unloaded while a user has a draft. Changing memory pressure during a session should not cause visible profile switches or persistent writes.

## Decision

Use the [centralized configuration](../../PERFORMANCE_CONFIGURATION.md) in the existing targets. Start with a conservative Auto selection. Freeze the recommendation at the first renderer observation. Keep explicit profile selection independent from the recommendation. Persist requested choices in a versioned JSON document through the existing preferences boundary, with bounded input, an expected revision and atomic replacement. Keep GUI-thread state and worker jobs separate. Apply safe changes after commit and stage renderer selection for the next launch.

## Consequences

One portable pure policy supports hardware fixtures without Qt. Runtime facts never become stored user choices. The UI distinguishes a draft from committed and observed behavior. Explicit Apply avoids write amplification. A new startup read and a worker-pool task add cost. Measure this cost on the actual target. Runtime adaptation to resource pressure, positive hardware certification and media negotiation need separate evidence. Continuous polling, a second settings store and hardware-specific UI variants would increase work and make a decision harder to reproduce.
