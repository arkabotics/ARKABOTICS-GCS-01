# Performance and graphics configuration

**M05.2 · Implemented in the native shell.** Open **Setup → Performance & graphics**. The device pane shows the current renderer, resource readings and the reason for the recommendation. **Active** identifies the committed profile, including the preset chosen by Auto. Gold identifies the draft. Switching tabs or leaving Setup preserves the draft in memory. Closing the application drops unapplied edits.

Device sampling also applies to [Health](docs/WORKSPACES.md). The window subscribes while Health or Setup is active. Pausing Health probes leaves Setup, Engineering and media capture intact. About reads static application and runtime information. The Health pause switch lasts for the current window. Trail visibility and event collection are independent controls. They do not change the stored graphics profile.

## Operator controls

1. Choose a profile. To start from a preset, select it and change an option. The first edit copies that preset into Custom. Selecting Custom directly retrieves the last custom values, initially Balanced. Applying another preset keeps the custom values for later.
2. Review **Rendering** and **Resources**. Power saving locks four resource choices to their effective limits. Turning it off restores the requested values. An unavailable backend is identified and cannot be newly selected.
3. **Apply changes** validates and saves one snapshot. Only a successful save updates the running policy. **Discard** restores the active selection. **Restore defaults** stages Auto and resets Custom. Confirm with Apply.
4. A backend change leaves the current renderer running. The restart notice describes the selection in the editor. After Apply, restart at a safe time and check **Device → Renderer**. The program never restarts itself.

| Profile | Decorative motion, surface and icon detail | Preview after leaving View | Setup after leaving | Hidden window hint | Device readings |
| --- | --- | --- | --- | --- | --- |
| Auto (factory) | One recommended preset for the run | As recommended | As recommended | As recommended | As recommended |
| Efficiency | Instant, opaque, simple | Release | Unload | Release | Manual |
| Balanced | Smooth, translucent, detailed | Keep one | Unload | Retain graphics | Every 5 s |
| High Performance | Same visuals as Balanced | Keep one | Keep after first visit | Retain graphics and scene | Every 5 s |
| Custom | Individual choices | Zero or one | Unload or keep | Any of the three | Manual, 5 s or 1 s |

All presets use Qt Auto for the graphics backend. Efficiency enables power saving. The other presets leave it off. High Performance spends extra memory only on content already visited. The one-image budget covers the fixed bundled illustration. Qt and the driver own physical cache reclamation. No preset starts a new task to fill unused capacity.

## Architecture and ownership

```mermaid
flowchart LR
    FS["JsonSettings / per-user file"] -->|validated snapshot| C["SettingsController · GUI"]
    H["Worker · OS readings"] -->|startup facts| C
    W["QScreen and initialized QQuickWindow"] -->|observed path| C
    C -->|requested values and facts| P["Pure C++ PerformancePolicy"]
    P -->|recommendation and effective limits| C
    C -->|state and device rows| M["SettingsModel"]
    M -->|typed properties| Q["Setup and shell"]
    Q -->|intent via model| C
    C -->|explicit Apply on worker| FS
    C -->|retention hints| W
```

- **Domain and contracts** define `PerformanceProfile`, `PerformanceSettings`, `RenderingConfiguration`, `HardwareCapabilities`, `SettingsRepository` and `HardwareProbe`. No Qt dependencies. `PerformancePolicy` in the application layer owns the recommendation, preset expansion and resolution rules.
- **Infrastructure** implements the worker ports in `gcs_files`. The composition root owns one `SettingsController` in `gcs_bootstrap` and injects the ports. It starts a single asynchronous load and probe before creating the first window. The GUI event loop stays available. A slow platform read can delay first presentation. The session runner has no settings dependency.
- **Presentation** uses one controller-owned `SettingsModel`. The QML engine borrows it and is destroyed first. A single draft lives outside the lazy Setup page. Separate signals cover device rows, editor state and effective rendering changes. Identical formatted readings do not invalidate bindings.
- **Runtime** uses the existing Qt Concurrent pool, owned input copies and GUI-thread watcher completions. At most one probe and one save can be outstanding. A single-shot timer rearms after completion, only in visible, active Setup. Manual refreshes during a probe are coalesced. Shutdown stops scheduling and waits for an accepted save and session cleanup. An in-flight read owns its inputs and never dereferences a destroyed model.
- **New consumers** take a copy of `SettingsController::effective()` when created and on `configurationChanged`, via the composition root. Cross a thread boundary by value. Keep this path out of the frame loop. New fields need validation, migration, an actual consumer, cost measurements and rollback tests. No separate preference service, board-name branch or QML-side preset expansion.

## Recommendation and observation

One decision uses startup CPU and memory plus the first initialized Qt scene graph. Auto starts conservatively before that observation. The first matching rule wins. Limits are provisional and independent of board name.

1. Unavailable or inconsistent CPU/memory readings select Efficiency.
2. At most 4,096 MiB total, less than 1,536 MiB available, or at most four effective logical CPUs select Efficiency.
3. A software or null renderer, known unsupported acceleration or missing renderer selects Efficiency.
4. At least eight effective CPUs, 16,384 MiB total, 8,192 MiB available **and positive graphics acceleration evidence** allow High Performance.
5. Otherwise use Balanced. An identified graphics API alone can qualify for Balanced. The current generic probe cannot positively certify a hardware GPU, so automatic High Performance is covered with an injected capability fixture. Manual High Performance remains available.

A manual profile takes precedence. The recommendation stays visible and stable while memory, storage, temperature and screen readings change. Reconsider at next launch. These rules manage discretionary UI work only. They cannot establish video throughput or hardware suitability.

| Reading | Evidence and limits |
| --- | --- |
| CPU | Qt host architecture and ideal thread count, which can reflect affinity. A visible Linux cgroup v2 root quota can lower the effective count. Fractional quotas round down with a floor of one. |
| RAM | Linux `MemTotal` and `MemAvailable`, capped by visible cgroup v2 root `memory.max` and remaining headroom, or Windows `GlobalMemoryStatusEx`. Nested limits and other platforms need individual verification. |
| Display | Qt screen geometry × device pixel ratio and reported refresh rate, including screen changes. Offscreen tests describe a virtual display. Refresh is nominal, independent of measured frame pacing. |
| Graphics | Public `QSGRendererInterface` after initialization. Software and null paths cannot provide GPU acceleration. Other APIs may use a software driver and remain unverified. An explicit deployment override via `QT_QUICK_BACKEND` other than software prevents a software request. |
| Space and temperature | Free space available to the user on the home volume. Linux checks up to 32 thermal zones, displays the first readable plausible value and its reported type if available. This may be a different sensor from the CPU. No fan, governor or shutdown policy. |
| Media | Setup reports media acceleration as unverified. Live View reads session state and writer availability independently. The [probe](docs/MEDIA_FOUNDATION.md) reports runtime factories. Require decoder, encoder and concurrent path evidence separately. |

Unavailable means there is no usable reading. Unverified means acceleration lacks positive evidence. Unsupported applies only to a path known to lack that capability. Never interpret missing measurements as zero.

## When settings take effect

| Class | Supported behavior |
| --- | --- |
| Immediate after commit | Motion, instrument surface opacity, decorative metric icons, power saving, device sampling and Qt retention hints. The image and Setup policies govern inactive resources. Power saving requests release of both, manual sampling and release of hidden graphics. It preserves text, faults, touch targets and session timing. |
| Resource recreation | A released page or static image is reloaded on demand. Qt may recreate the scene on exposure. The optional Live View retains its single session and suspends texture submission in other workspaces. Both Linux entry points apply launch policy before opening video. Future media changes must be negotiated at a safe boundary and deferred while recording or finalizing. |
| Application restart | Combined acceleration and backend preference. Qt Auto permits Qt's platform choice including fallback. Software requests the CPU adaptation before the first window. No forced GPU mode, private device APIs or runtime backend switch. A launch mismatch raises a warning. |
| Pending consumers | UI refresh follows the platform. There is no portable frame cap on this shell. Historical graphs, adjustable thumbnail budgets, general job scheduling, display brightness, codec selection and media acceleration controls remain deferred. No inert switches. Background work today is limited by the device sampling, inactive page, graphics and preview choices. |

The [M09 media library](docs/MEDIA_LIBRARY.md) follows the effective preview retention policy. It always holds at most 12 posters and releases them on closing the library under the release policy. Uncached previews defer during recording.

The [M07 recording worker](docs/RECORDING_ARCHITECTURE.md#implemented-path) uses the same session under every launch profile. The selected media format and fixed safety limits own encoder settings and admission. There is no profile-dependent downgrade or runtime reconfiguration. The harness consumes settings at startup. Live View follows the window theme for overlays and preserves the same source and capture policy through validation.

A cosmetic preference must never change source resolution, cadence, color, bitrate, recording mode, integrity counters or stop and finalize paths. No media session is started, stopped or reconfigured by this subsystem.

## Persistence and recovery

`QStandardPaths::AppConfigLocation/performance.json` is per user. On Linux the default is `~/.config/ARKABOTICS/ARKABOTICS GCS-01/performance.json` unless XDG configuration redirects it. Absence is normal. Opening Setup makes no file. Startup precedence is one valid `--profile` override, the saved profile, then Auto. A launch override is temporary unless explicitly applied. `embedded-efficiency` remains a CLI and migration alias for `efficiency`. Unknown and duplicate flags fail before opening the shell.

Schema 2 represents the factory document as follows.

```json
{
  "version": 2,
  "profile": "auto",
  "custom": {
    "animations": true, "translucent": true, "detailed": true,
    "keepPreview": true, "keepSetup": false, "powerSaving": false,
    "retention": 1, "sampling": 1, "backend": 0
  }
}
```

Canonical profile keys are `auto`, `efficiency`, `balanced`, `high-performance` and `custom`. Retention values 0/1/2 mean release/graphics/full scene. Sampling 0/1/2 means manual/5 s/1 s. Backend 0/1 means Qt Auto/software. The six switches are JSON booleans. Validate counts, types and integer ranges before narrowing. Persist requested settings, never detection results, transient overrides from power saving or device identifiers.

- Schema 1 accepts exactly `version` and a non-custom `profile`. M05.1 only shipped CLI profiles. This is a compatibility input, with default custom values. Migration stays in memory until Apply.
- Read at most 64 KiB plus one overflow byte. A damaged file uses safe defaults and restricts editing to explicit recovery. Restore defaults and Apply first preserve the exact bytes in `performance.json.invalid`. A different existing backup blocks replacement. Move that backup to a safe location before retrying. Oversized, unreadable, symlinked and newer files remain untouched and read-only.
- Serialize cooperating writers with a nonblocking lock, compare the loaded SHA-256 revision, skip identical writes and commit through `QSaveFile` with direct-write fallback disabled. A conflict requires reloading by restart. A failed commit leaves the prior policy active and the draft available for retry. Atomic replacement alone cannot guarantee survival of arbitrary power loss or prevent edits by programs ignoring the lock.

See [verification](TEST_STRATEGY.md#embedded-regression-checks), [measurements](PERFORMANCE_BUDGET.md#embedded-gates) and [ADR 0010](docs/adr/0010-performance-configuration.md).

## Engineering sampling

[Engineering](docs/DIAGNOSTICS.md) starts disabled on every launch. The composition root forwards the effective sampling policy on startup and subsequent changes. Manual takes an initial baseline and allows explicit samples. FiveSeconds and OneSecond schedule probes only during a run. Automatic requests never queue behind a pending probe. Stopping disconnects frame observation even when the workspace is open. The separate Setup hardware panel preserves its existing visibility policy. No stored schema changes.

The [native map cache](docs/MAP_05.md) applies the same recording reserve, disk admission and five-second active-map check in all profiles. Choosing a profile never initiates an area download.

Map workload and cache settings for each profile are documented in [MAP-06](docs/MAP_06.md).
