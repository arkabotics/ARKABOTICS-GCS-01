# ADR 0006 | Shared controls and a typed session boundary

**Status** · Implemented in M04, pending review.

## Context

Six touch workspaces need the same navigation, error handling and viewing conditions. The existing session owns playback and cancellation. Recreating it on navigation would reset the timeline. A picture behind real readings could be mistaken for recorded imagery.

## Decision

Use the existing Qt 6 kit with Qt Quick Controls Basic, Layouts and Shapes. Supply a per-window theme explicitly. Keep global status, navigation and dialogs in the shell. Keep controls independent of the source and free of fixture data. Label the local artwork as a static preview.

Register the existing C++ model as an uncreatable type in `Arkabotics.Presentation`. The composition root passes a borrowed instance to `Arkabotics.Shell`. Only C++ publishes observations. Playback and stop signals carry intent to the GUI-thread runner. The executable supplies the default simulation factory. No QML component constructs a source, parses a recording or runs a sample timer.

Interactive failures retain the window for inspection and recovery. Smoke runs keep their nonzero failure exit. The in-memory theme choice is independent of the future preference store.

## Consequences

The UI can be tested with offscreen software rendering and injected input. The activated Qt kit must include the additional QML runtime modules. Retaining the overview makes workspace switches cheap but keeps the single decoded illustration resident. Hidden metric cards stop reading the model. The illustration and its label must be replaced together when verified media is available. Run real panel, GPU and font checks before accepting a target device.

See the [design system](../DESIGN_SYSTEM.md) and [session execution decision](0005-source-execution.md).
