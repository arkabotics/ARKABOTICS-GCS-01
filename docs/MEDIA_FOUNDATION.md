# Local video engine and engineering harness

**M06–M09 · Linux compatibility prototype.** The opt-in `gcs_media_probe` executable exercises one local stream on a public Qt Quick surface. The same build also provides [Live View](../BUILD_GUIDE.md#live-view) in `gcs`. It uses the same session and writer with a separate [window controller](adr/0013-live-view-binding.md). Telemetry, CSV and the original static illustration remain available. Audio, transport and hardware management are outside this slice.

## Reproduce the prototype

Use the same Qt 6.8+ kit and compiler as the [base build](../BUILD_GUIDE.md). On Debian or Ubuntu, the optional build additionally uses pkg-config, GStreamer core, app and video development packages and matching plugins. The tested kit used GStreamer 1.26.2. The optional desktop target also requires Qt SQL and QSQLITE for the [persistent library](MEDIA_LIBRARY.md). The CMake floor of 1.22 is a compatibility assumption. The development fixtures require FFmpeg with libvpx and libx264. No FFmpeg CLI or SDK is linked by the harness.

```sh
sudo apt-get install pkg-config libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev \
    gstreamer1.0-tools gstreamer1.0-plugins-base gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad ffmpeg libqt6sql6-sqlite

cmake -S . -B build/media -G Ninja -DGCS_MEDIA_GSTREAMER=ON \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/media --parallel 3
ctest --test-dir build/media --output-on-failure --no-tests=error
```

For this cloud workspace only, the equivalent kit is already staged. Source `/workspace/.gcs-tools/activate.sh` and then `/workspace/.gcs-tools/gst-1.26.2/activate.sh` in Bash before configuring. The second script adds tools and pkg-config metadata for matching Debian headers and existing runtime libraries. No system package or checkout change is needed to activate these local kits. Outside this workspace use your own kit paths.

To build just the executable, pass `-DBUILD_TESTING=OFF` and build target `gcs_media_probe`. The executable is a developer tool and has no install rule. A missing requested SDK stops configuration. A missing runtime plugin fails the affected source. The default presets and Qt-free build do not discover GStreamer.

## Running

From the repository root after the tests have generated local clips, use a desktop display or set `QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software` in the environment for a headless run.

```sh
build/media/bin/gcs_media_probe --capabilities
build/media/bin/gcs_media_probe --duration-ms 10000 --profile efficiency
build/media/bin/gcs_media_probe --file build/media/tests/multimedia/fixture.webm
build/media/bin/gcs_media_probe --file build/media/tests/multimedia/fixture.mp4
```

With explicit local permission and a suitable Linux V4L2 raw camera, run `build/media/bin/gcs_media_probe --camera 0 --duration-ms 5000`. A numeric index selects the corresponding video node. No device opens during discovery. The camera may activate its indicator. Unsupported combinations and missing devices return a structured failure. No automatic change of source or engine occurs.

- Default input is a paced 1280 × 720, 30 fps live test pattern. Close the window to stop. A positive duration starts after the first delivered frame. Files end on decoder EOS. The title shows current state. The CLI accepts one source per invocation. Source switching is exercised in-process by the session API tests.
- Standard output contains one JSON result. Exit 0 requires a usable texture and clean completion for playback, or successful backend initialization for inventory. Exit 1 signals runtime failure, missing display evidence or overdue release. Invalid source requests return 2. The command-line parser handles malformed syntax separately.
- Inventory fields report registry presence. A camera factory cannot prove that a device exists or negotiates. GPU and codec acceleration stay unverified. The renderer field comes from the initialized Qt window. See [observations](MEDIA_COMPATIBILITY.md#m06-prototype).
- A run reports session ID, source kind, phase, stable error, stage, whether retry may help, cleanup result, dimensions, frame rate as a rational, aspect ratio, mapped stride, decoder, output layout, output color metadata and the last PTS in nanoseconds when available. PTS zero is valid. Color fidelity remains unqualified.
- `received` counts mapped samples entering the inbox, `replaced` counts overwritten pending samples, `delivered` counts accepted session observations, and `textures` counts Qt texture creations. Cancellation or render coalescing can leave different totals. No counter measures upstream loss or physical scanout. First sample and maximum gap use local monotonic arrivals of accepted observations, independent of PTS.

## Record a local clip

On Linux, confirm `webmRecordingFactories` in the inventory. Use a dedicated trusted local directory with more than 580 MiB available, no links or nested entries and adequate write access. 720p30 is the initial development workload. Treat 1080p30 as a stress test because only four full raw frames fit the queue. Use the existing SDK instructions above. The writer requires appsrc, videoconvert, vp8enc, webmmux and fdsink. Verification needs fdsrc, matroskademux, vp8dec and appsink. No additional link dependency is required.

```sh
probe=build/media/bin/gcs_media_probe
clips=$(mktemp -d)
"$probe" --duration-ms 5000 --record-dir "$clips" --record-format webm-vp8 --record-ms 3000
"$probe" --file "$clips"/*.webm
ffprobe -v error -count_frames -show_entries stream=codec_name,width,height,nb_read_frames:format=duration "$clips"/*.webm
python3 benchmarks/scripts/measure_media.py "$probe" --compare-recording --seconds 10
```

- Supply both `--record-dir` and `--record-format webm-vp8` to request the lossy video-only profile. Omit both for preview alone. The same options work with the supported file inputs. A local camera requires permission and the target device remains untested.
- Start is requested once on Running. Recording begins with the next accepted frame after preflight. No pre-roll is implied. `--record-ms` requests a wall-clock stop after the first Active progress update. The timer is independent of the presentation limit. Omit it to close on normal EOS, window close, session stop or frame limit. Progress sampling and frame cadence can extend the requested recording interval. Use reported media time for duration.
- The title shows state, elapsed media ms and recording error. JSON includes separate display, session and recording outcomes, file ID, media properties, queue occupancy, warnings and number of library notifications. Resolve a Saved ID as `<id>.webm` under the selected directory. A requested capture requires Saved, one notification and no overdue cleanup for exit 0. A recording fault leaves preview running until the normal stop. A harness failure can occur alongside a valid saved clip. Consult each result separately.
- The benchmark creates temporary fixtures and removes them after collecting JSON. It retains per-run failure fields and exits unsuccessfully if a workload fails. See [results](PERFORMANCE_BUDGET.md#m07-concurrent-recording) and [isolation and storage limits](RECORDING_ARCHITECTURE.md#implemented-path).

## Implemented path

```mermaid
flowchart TB
    Root["C++ probe and settings"] --> Session["GUI session owner"]
    Session --> Policy["Qt-free lifecycle"]
    Session -->|one run and stop token| Graph["GStreamer worker and bus"]
    File["Checked local descriptor"] --> Demux["Explicit demux and decode"]
    Demux --> Raw["Raw negotiation"]
    Pattern["Live pattern"] --> Raw
    Camera["Optional raw V4L2"] --> Raw
    Raw --> Convert["BGRx when needed"]
    Convert --> Sink["Clocked appsink"]
    Sink -->|read-only mapped lease| Inbox["Latest image and one wakeup"]
    Sink -->|optional bounded copy before replacement| Ring["Private recorder queue"]
    Ring --> Writer["Worker and separate VP8 WebM graph"]
    Writer --> Stage["Exclusive partial file"]
    Stage --> Verify["Sync, reopen and decode"]
    Verify -->|verified only| Library["Publish and notify"]
    Inbox --> Session
    Session --> Surface["Qt Quick item"]
    Surface --> Texture["Scene graph texture"]
    Graph -->|terminal result| Session
```

- **Values and policy.** `src/domain/media` and `src/application/media` define local requests, observations, phases and deadlines without Qt. The typed request selects a pattern, a local filename or a camera index. No arbitrary pipeline, URL, QML source object or native handle crosses the policy boundary.
- **Ownership.** `src/app/media` composes the backend, controller and borrowed window endpoint. The [existing settings controller](../PERFORMANCE_CONFIGURATION.md) applies the launch override or saved profile, including restart-only renderer preference and retention hints. Its renderer observation and recommendation remain shared. No profile changes negotiated video resolution, rate or decoder. The multimedia capability result belongs to this process. The main shell has no active engine.
- **Execution.** `gcs_video` owns one GUI-thread session and a replaceable worker-only backend port. `gcs_gstreamer` implements it with fixed factories. Each open uses one Qt Concurrent task for admission, construction, a private GLib context and bus watch, state changes, shutdown and file release. Streaming threads retrieve samples. A stop token wakes the blocking worker context. No GUI file I/O, decoder call, thread join or synchronous state transition into GStreamer. Process-wide GStreamer initialization belongs to the runtime and stays valid across runs and outstanding buffers.
- **Input.** Linux opens an existing regular file on an allowlisted local filesystem. The descriptor is checked via `/proc/self/fd` and held through shutdown. A prefix read chooses Matroska/VP8 or ISO BMFF/H.264. The demuxer links a matching video pad to a known decoder. No recursive playlist or URI handler is constructed. Size and modification time are rechecked on release. These checks are for trusted, controlled, self-contained fixtures. They do not make an untrusted parser safe or detect every form of truncation. Reject files larger than 16 GiB and unapproved or unknown volumes.
- **Delivery.** Use one clocked appsink slot and disable automatic last-sample retention. One mapped sample may wait in the inbox. A newer sample displaces it outside the mutex. Queue one GUI wakeup per nonempty interval. A separate surface consumes the latest accepted image during Qt scene graph synchronization. Qt owns drawing and can coalesce updates. No per-frame view-model signals or QML calls.
- **Memory.** The selected little-endian CPU path needs one contiguous accessible BGRx memory block, validated offset and stride, at most 16 MiB, progressive SDR and visible size up to 1920 × 1080. The raw filter for files and cameras accepts 5–60 fps. Crop metadata, unsupported transfer functions, reported rotation and format changes fail the compatibility path. Require known upright SDR fixtures. Initial demux caps are checked before linking. Decoder pools, malformed headers and pre-conversion surfaces are outside the application admission guarantee.
- **Copies.** The pattern negotiates BGRx directly. Decoded YUV requires one GStreamer color conversion for this public Qt software path. The preview-only mapped-buffer test has no application-side full-frame pixel copy. Recording spends one private copy per accepted sample to avoid pinning a decoder pool. The QImage uses the const data overload. Its final alias unmaps and unreferences the buffer once. Native callbacks retain independent callback data. Qt may allocate, copy or upload when creating a texture, and the compositor can retain other buffers. Texture replacement happens on the scene graph context. No end-to-end zero-copy claim.

## State and recovery

A valid selection enters Opening with a fresh session ID and inbox. A usable frame transitions to Running. The first sample must arrive within 5 s. At 500 ms of silence the display is cleared and Stalled becomes visible. A continuous frame can recover before 5 s without progress. After that deadline the session requests stop and reports interruption. Deadlines are checked again on arrival. A terminal failure latches through cleanup. An unavailable device during open differs from an interruption after usable video.

While the writer is busy, source changes are refused. Otherwise a selection while running reserves one replacement. Further selects during Stopping are rejected. Stop cancels any queued replacement, revokes output and wakes the owner. A new open cannot start until the previous task has destroyed its graph. Old wakeups are fenced by session ID. A normal file end produces Ended, explicit stop produces Idle, unexpected live EOS produces Interrupted, and admission or decoder faults report Unavailable or Failed. An explicit selection after cleanup retries with a fresh identity. No automatic retry loop.

A 3 s stop deadline marks cleanup overdue without detaching the worker. A failed transition to NULL blocks reuse. Native driver calls cannot be forcibly interrupted safely. A hung plugin can still prevent process exit. This is an engineering limitation and a target qualification blocker. The window uses one binding. Session tests detach and restore the output independently. Full binding generations, operation IDs, timeline seeks, discontinuity recovery and mute remain future work.

## Verification and next gate

See [test strategy](../TEST_STRATEGY.md#local-video-checks), [measurements](PERFORMANCE_BUDGET.md#m06-short-runs) and [ADR 0011](adr/0011-local-video-prototype.md). Before approving a production path, test physical camera removal, target graphics and color, sustained load, packaged plugin availability, protected buffer credits, independent recording isolation and teardown under a wedged native call. The remaining [interface contract](MEDIA_INTERFACE_CONTRACT.md) is a design target.
