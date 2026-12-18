# Touchscreen shell and design system

[Main.qml](../src/shell/Main.qml) owns per-window navigation and expansion. The [media preset](../BUILD_GUIDE.md#live-view) opens Live View. The SDK-free shell starts maximized and idle in telemetry. Both start with the night palette.

## Live View

[LiveView.qml](../src/shell/LiveView.qml) uses a persistent native viewport. Fit the full image using source dimensions and pixel aspect ratio. Preserve black bars on mismatched displays. The optional thirds grid stays within this image. The top left identifies the source. A green dot denotes a running session. Only a running camera says Live. Playback and Test pattern are distinct. The lower left shows negotiated resolution and nominal fps. Delivery and panel refresh are separate measurements.

- Tap **ARKABOTICS** for the workspace menu, telemetry, the launch source or a local test pattern. **View** returns to the current video session. The gear opens Setup. The storage readout opens the volume check and output path.
- Tap the record circle to inspect the destination and accept the video-only VP8 transcode. The square requests stop. The progress strip follows the worker through checking, active capture, finalization and verification. Its clock counts accepted media time. It can lag wall time. A failed capture leaves a visible notice.
- Tap the picture or the eye to hide controls. Tap again to restore. During capture a compact timer and stop action remain. In another workspace a shared strip provides Stop and Live View. The corner icon toggles true window fullscreen. Escape closes the open dialog, restores controls or exits fullscreen one step at a time.
- The [library beneath Record](MEDIA_LIBRARY.md) fills the window. Browse six thumbnails per page, search, sort, view volume capacity or open **…** for export and eligible deletion. Top-left Back restores the current input. Selecting a clip opens Live View with a seek slider when duration is available. File actions and source changes are locked during recording and finalization. The library keeps Stop and the recording clock visible.

[VideoHeader](../src/shell/VideoHeader.qml), [VideoFooter](../src/shell/VideoFooter.qml), [CaptureStrip](../src/shell/CaptureStrip.qml), [VideoButton](../src/shell/VideoButton.qml) and [RecordButton](../src/shell/RecordButton.qml) share theme tokens. Original vector paths, text labels for status, accessible control names, pressed feedback and 48-pixel minimum logical targets support touch and pointer input. White text over dark plates keeps video controls consistent across themes. Gold distinguishes selection, green indicates source readiness and red denotes recording or a fault. The opacity preference can replace translucent plates with matte black.

## Using the shell

- **Telemetry** (View in the SDK-free build) presents altitude above mean sea level, speed, heading and battery. Select **Start simulation** for the normal M03 data source. Pause or resume with the header button. Play after the end restarts the timeline. Select the ellipsis for the source, version, scenario and seed when applicable, or to stop. Stopping clears the readings.
- **Setup → Performance & graphics** is a working, lazy-loaded section. Compare the active and recommended profiles, stage profile and option changes, then apply or discard them. The editor survives navigation even when the page is released. Device and option lists scroll independently on smaller screens. Other Settings sections are pending.
- **[Map, Health, Inputs and Logs](WORKSPACES.md)** load on demand and share the shell header, touch controls, workspace titles and typography. The application keeps recording feedback above the header. In test hosts without a settings model, Setup explains the missing dependency.
- **Expand** hides the bottom bar until the same control restores it. Source, state and errors stay visible. The sun or moon switches between day and night immediately. The choice lasts for this window only.
- **Static preview** labels an illustration. This page is separate from the video surface. Only the instrument values come from the selected data source. To play a trusted CSV, use the [command line](../BUILD_GUIDE.md#launch-and-stage). Interactive file selection and seeking are deferred.

## Resource policy

The [effective rendering configuration](../PERFORMANCE_CONFIGURATION.md) supplies motion, surface transparency and metric icon detail to the window theme. Efficiency makes press and dialog feedback immediate. Smooth motion uses M04 timings. Typography, layout, contrast, touch semantics, status priority and source content stay identical. Keep the small placeholder shared while a feature is incomplete. Lazy-load expensive future content and release its heavy resources separately from its navigation state.

## Tokens and sizing

[Theme.qml](../src/shell/Theme.qml) is constructed once per window and passed into components. All dimensions below are logical pixels at the 1280 × 720 baseline. Qt applies the screen device pixel ratio. Additional layout scale uses the smaller of width / 1280 and height / 720, clamped to 1 through 1.5 with rounded dimensions. The scale uses the space actually available to the window. A 1920 × 1080 panel at 150% therefore uses the baseline layout. Below 1120 logical pixels wide, metric gutters contract. The desktop window enforces a compact minimum of 960 × 540.

| Role | Baseline | Convention |
| --- | --- | --- |
| Palette | Carbon canvas, matte surfaces, graphite panels, industrial gray borders | White text and titanium instruments at night. The day palette uses light surfaces and dark text. |
| State | Gold selection, blue focus, green normal, amber warning, red failure | Selection includes an underline. Status includes text and an icon or marker. Use darker foregrounds in daylight for contrast. |
| Typography | 13 caption, 16 body, 20 title, 26 heading, 36 reading | Segoe UI on Windows and Noto Sans on Linux with Qt font fallback. Values and units share a baseline. |
| Spacing and corners | 4, 8, 12, 16 and 24 spacing steps. 6 and 9 corner radii | Use the compact radius for labels, the larger radius for panels and actions. |
| Components | 72 header, 88 navigation, 100 instrument strip, 460 dialog width | The central view takes the remaining space. Every primary target is at least 48 × 48. |
| Icons | 24 × 24 coordinates, 1.75 stroke | [Symbols.qml](../src/shell/Symbols.qml) defines paths. [Glyph.qml](../src/shell/Glyph.qml) renders static Qt Quick Shapes with rounded caps and joins. Filled symbols distinguish the brand and transport actions. |
| Motion | 80 ms press feedback and 110 ms dialog entry | No page transitions, looping animations, effects or custom scene graph code. |

## Component contracts

| Component | Inputs | Output or behavior |
| --- | --- | --- |
| [NavigationBar](../src/shell/NavigationBar.qml) | Labels, paths and selected index | One selected index per activation. Six equal-width targets in this shell. |
| [StatusBar](../src/shell/StatusBar.qml) | Source label, phase, elapsed text and degraded state | Requests transport, clear, theme change or details. Disables playback during a transition. |
| [TouchButton](../src/shell/TouchButton.qml) | Accessible label, optional path and appearance | Qt Quick Controls button semantics, focus, disabled and pressed states. |
| [MetricCard](../src/shell/MetricCard.qml) | Label, symbol, formatted reading, unit and optional divider | Displays a dash for no reading. Horizontal text fitting preserves space for the unit. |
| [InstrumentPanel](../src/shell/InstrumentPanel.qml) | Children and overlay mode | Provides a padded panel with consistent contrast over imagery. |
| [StatusIndicator](../src/shell/StatusIndicator.qml) and [NoticeBar](../src/shell/NoticeBar.qml) | Label or message and severity cues | Status plus a single wrapping warning or error row. No accumulating notifications. |
| [ShellDialog](../src/shell/ShellDialog.qml) | Title, description and optional action | Modal details or rejected command. Close with a visible button, outside press or Escape. |

Only the shell and [Overview](../src/shell/Overview.qml) bind to the injected C++ model. Reusable controls accept display values and emit intents. A new workspace should use the same theme, keep its own view-local state and borrow the session.

## Readings and recovery

[Readouts.cpp](../src/presentation/Readouts.cpp) formats metres and m/s to one decimal, battery to whole percent and heading to three digits with wrap at 360°. Elapsed time is minutes and seconds. A valid zero survives formatting. Missing values show a dash. Invalid values say “Invalid”. Values older than 500 ms of session time are withheld with a stale notice. A paused clock keeps its sample age. Field validity and the original observation remain available through the M03 projection.

The C++ model emits `noticeChanged` only for a new highest-priority condition or changed fault details. Other snapshot consumers retain their normal update stream. An error supersedes stale, invalid, simulated diagnostics and delayed-source notices. Warnings clear automatically with the next healthy observation. A terminal error clears displayed values and stays visible across workspaces. **Clear** releases the failed session and returns to idle. Automation with `--smoke-test` still fails immediately on source errors.

## Asset provenance and review

The original [Alpine Lake illustration](../src/shell/assets/AlpineLake.png) was generated for this project as static preview art. It has no geographic or temporal relationship to the readings. It is a 1942 × 809 PNG embedded in the QML module and loaded asynchronously. SHA-256 is `8b80da62ca5868077736e871b78bb34410a22803cb212d83e4c5eddd46e4b756`. The brand mark and line symbols are original path data for this shell.

See the [decision record](adr/0006-touchscreen-shell.md) and [UI verification instructions](../TEST_STRATEGY.md#milestone-04-shell-checks).

## Engineering workspace

Access the observer through the brand menu. The left rail preserves the original preview and the consent and Stop actions. The right side switches between timings, resource details and observed lifecycle events. Sample positions run left to right. Gold denotes the estimated presentation rate and green denotes CPU usage. A dash identifies missing readings. Scrolling keeps detail rows reachable on smaller displays. See [operation and units](DIAGNOSTICS.md).
