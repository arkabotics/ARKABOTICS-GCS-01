# ADR 0002 | Use Qt 6 Quick and QML for presentation

**Status** · Proposed for M01 review. The product brief specifies Qt Quick and QML.

> M05 review. [ADR 0007](0007-media-backend.md) proposes replacing only the Qt Multimedia selection below. Qt Quick, QML, C++ model ownership and the test stack stand. No production backend has been selected.

## Context

A touch-first interface needs scalable layout, responsive gestures, local video and a native C++ integration path across desktop and embedded Linux. Media and graphics behavior depend on drivers, plugins and distribution terms.

## Decision

Use Qt Quick and QML for layout, controls, visual transitions and accessibility semantics. Bind typed, GUI-owned C++ presentation models using explicit dependencies. Send user intents to application use cases. Keep validation, historical queries, time and service coordination in C++. Use Qt Multimedia behind a replaceable media contract, with the video surface connected at the UI boundary. Use Qt Test and Qt Quick Test for their respective layers.

## Alternatives considered

- Qt Widgets provides mature desktop controls. Custom touch gestures, animated scenes and video composition would demand more bespoke work for this interface.
- An embedded browser would add a separate rendering runtime and a messaging boundary to the C++ application. The product does not require a web distribution channel.
- Drawing every control in a custom native renderer would move layout, text input and accessibility work into this project.

## Consequences and review

QML bindings and model notifications can consume GUI time. Qt object ownership, scene-graph threading and asynchronous media callbacks require explicit lifetime rules. Keep large data and video frames out of model properties. Verify QML imports and platform plugins in packaged builds.

In M02 check both desktop deployment paths, supported Qt versions and licensing. In M06 qualify actual codecs, sink timestamps and seek behavior. A successful headless import cannot qualify physical touch or displayed frames. Revisit the media adapter if the backend cannot meet the [video gates](../../PERFORMANCE_BUDGET.md#gates).

See [runtime data flow](../../ARCHITECTURE.md#runtime-data-flow) and [ADR 0001](0001-cpp20.md).
