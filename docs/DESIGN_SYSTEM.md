# Touchscreen shell and design system

The six workspace destinations share a persistent status bar, one visible notice and a navigation bar. [Main.qml](../src/shell/Main.qml) owns the selected workspace and temporary expansion state. A session outlives workspace changes. The application starts maximized and idle with the night palette.

## Using the shell

- **View** presents altitude above mean sea level, speed, heading and battery. Select **Start simulation** for the normal M03 data source. Pause or resume with the header button. Play after the end restarts the timeline. Select the ellipsis for the source, version, scenario and seed when applicable, or to stop. Stopping clears the readings.
- **Map, Health, Inputs, Logs and Setup** are navigable and marked “Workspace incomplete”. They correspond to the planned offline map, system health, local input, history and preferences workspaces. Each includes a return action. The shared header remains usable.
- **Expand** hides the bottom bar until the same control restores it. Source, state and errors stay visible. The sun or moon switches between day and night immediately. The choice lasts for this window only.
- **Static preview** labels an illustration. Video display is incomplete. Only the instrument values come from the selected data source. To play a trusted CSV, use the [command line](../BUILD_GUIDE.md#launch-and-stage). Interactive file selection and seeking are deferred.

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

An error supersedes stale, invalid, simulated diagnostics and delayed-source notices. Warnings clear automatically with the next healthy observation. A terminal error clears displayed values and stays visible across workspaces. **Clear** releases the failed session and returns to idle. Automation with `--smoke-test` still fails immediately on source errors.

## Asset provenance and review

The original [Alpine Lake illustration](../src/shell/assets/AlpineLake.png) was generated for this project as static preview art. It has no geographic or temporal relationship to the readings. It is a 1942 × 809 PNG embedded in the QML module and loaded asynchronously. SHA-256 is `8b80da62ca5868077736e871b78bb34410a22803cb212d83e4c5eddd46e4b756`. The brand mark and line symbols are original path data for this shell.

See the [decision record](adr/0006-touchscreen-shell.md) and [UI verification instructions](../TEST_STRATEGY.md#milestone-04-shell-checks).
