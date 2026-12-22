# M17 · Network video implementation

**Development scope.** One explicitly chosen, anonymous RTSP source with interleaved RTP/H.264 over TCP on a trusted network. The Linux host ran a software decoder and a native Qt Quick surface. [Results and limitations](M17_VERIFICATION.md) cover the measured envelope. Prior packages remain unchanged. See [ADR 0020](adr/0020-rtsp-input.md).

## Operator workflow

In a media build open the Live View source menu, choose Network video, enter an endpoint, select buffer and retry settings, then Connect. See the [user guide](../USER_GUIDE.md). The following examples assume a trusted test station serving that address. No automatic connection is made on a default launch.

```bash
cmake --preset media
cmake --build --preset media --parallel 4
build/media/bin/gcs_media_probe --capabilities
build/media/bin/gcs --video-rtsp rtsp://127.0.0.1:8554/main
build/media/bin/gcs_media_probe --rtsp rtsp://127.0.0.1:8554/main --duration-ms 5000
```

Select one startup source. The probe duration starts with first valid delivery. Use the probe’s existing record directory, duration and explicit webm-vp8 format options for recording. In the application, confirm lossy recording and wait for settlement before switching. Opening another workspace never closes the graph.

## Trust and compatibility

- Network is an explicit alternative in [Video.h](../src/domain/include/gcs/domain/media/Video.h). The [validator](../src/domain/media/Video.cpp) requires lowercase rtsp, a nonempty ASCII host with DNS-style labels (including dotted IPv4), optional port 1–65535 and a simple optional path. Limit 512 bytes. Latency 100–500 ms, retries 0–3. Defaults 200 ms and two retries. DNS resolution belongs to the backend. Syntax validation does not establish reachability or trust.
- Reject credentials in authority, escapes, queries, fragments, spaces, alternate schemes and pipeline syntax. IPv6 literals, RTSPS, UDP, multicast, authenticated endpoints, HEVC, audio capture and camera commands are unqualified or unsupported. Never put secrets into paths, CLI, server responses or native traces. The editor clears when closed. Active requests remain in memory for retries. Settings, source labels, events, probe output and diagnostic export use no address. Command arguments can appear in process listings. Native GStreamer debugging may expose endpoints.
- Use only controlled servers, trusted DNS and network isolation. There is no TLS, certificate verification, redirect policy or network egress sandbox here. The adapter does not harden GStreamer's internal protocol parsers against hostile servers. No aircraft or wireless-link integration.
- Same build-time GStreamer core, app and video APIs. Runtime requires rtspsrc, rtpbin, rtpjitterbuffer, rtph264depay, h264parse, capsfilter, queue, openh264dec, videoconvert and appsink with their transitive plugins. Debian-family kits typically need core and the base, good and bad plugin sets including OpenH264. Verify the actual registry. Recording also needs the existing VP8 and WebM factories. No new RTSP server or FFmpeg runtime dependency for the application.
- The SDP offer must include H264 video. Select one such stream and link only an application/x-rtp H264 video pad. The parser must negotiate AU alignment, width 16–1920, height 16–1080 and 5–60 fps. Require progressive output and the existing color, aspect, memory and fixed format checks. The tested format is baseline 720p30 with in-band SPS/PPS and IDR every second. Allowed caps are not a claim of sustained support for all profiles or rates.

## Ownership and data flow

```mermaid
flowchart LR
    UI[Live View] --> VM[LiveModel]
    VM --> C[LiveController]
    C --> S[Session and Lifecycle]
    S --> G[One GStreamer worker]
    G --> R[RTSP and jitter buffer]
    R --> P[RTP continuity and H.264 parser]
    P --> B[Bounded compressed queue]
    B --> D[OpenH264 and BGRx conversion]
    D --> F[Shared FrameReader]
    F --> T[Generation-bound recording tap]
    T --> W[Writer and verified publication]
    F --> I[Latest preview inbox]
    I --> S
    S --> Q[Existing Qt Quick surface]
    S --> VM
```

The GUI serializes operations. A single playback worker owns the graph and native bus. RTSP signals share per-run state and a referenced target pad. The packet probe runs on that pad's serialized data path. The callback context owns no controller or QML pointer. Graph shutdown requests NULL before release. The next worker starts only after the previous future finishes. Failed cleanup inhibits replacement and automatic retry. A stuck native call can still delay shutdown. Never terminate a native worker forcibly.

The decoder and mapped image follow the existing lease model. Recording receives a bounded private copy before inbox replacement. The display consumes the latest immutable image on the GUI thread, and Qt owns scene-graph texture work. The adapter uses no launch strings, external commands, dynamic decoder selection or per-frame QML properties.

## State and time

| Existing lifecycle | Network view and action |
| --- | --- |
| Idle | Disconnected. Explicit selection starts a fresh retry budget. |
| Opening / Reconnecting | Connecting or Reconnecting. A fresh ID and inbox discard prior generation notifications. First-frame deadline 5 s. |
| Running | Live only after a valid current observation. Show negotiated format and decoder. |
| Stalled | Stale at 500 ms since local appsink arrival. Clear the surface and interrupt capture. Fresh input can restore preview only. |
| Interrupted / Unavailable | Feed lost after interruption, or source unavailable during initial admission. No simulation fallback. |
| Unsupported / Failed | Unsupported codec or missing factory, or a failed operation. No automatic retry for unsupported input. |
| Stopping | Intake closed. Retire native tasks. Mark overdue after 3 s. |

A five-second absence causes timeout. Retryable errors after release use delays of 0.5, 1 and 2 seconds up to the configured count. A fresh frame does not reset this budget. Disconnect clears pending retries. Explicit replacement cancels the old generation and allows one pending selection. Stop and replacement never overlap two pipeline owners. Callback generation tests cover a delayed frame during shutdown. The engineering report names the current source, nominal rate, decoder, arrival rate, preview replacement, local arrival age, swaps and errors. RTSP probe traces are capped at 32 changes. Arrival age is based on the receiver's monotonic clock. Sender capture time and camera-to-display latency remain unknown.

## Bounds and recording

Use TCP timeout 2 s, RTSP teardown send allowance 100 ms, jitter drop-on-latency and fast start after two consecutive packets. The sink does not add another clock wait to this paced live source. Inspect sequence continuity including 16-bit wrap, corruption and discontinuity flags after jitter handling. Reject more than 4 MiB between RTP markers. A discontinuity ends the generation. One non-leaky compressed queue has thresholds of six access units, 4 MiB or 200 ms, whichever binds first. A last buffer can cross a byte or time threshold. The appsink allows one buffer, then the replaceable preview inbox holds one. This bounds application queues. Kernel sockets, decoder pools, native jitter internals and total process RSS do not have a proven hard byte cap.

The [M16 transaction](RECORDING_ARCHITECTURE.md) remains authoritative. Require fresh input and explicit consent. A loss callback seals the active generation before potentially slow native teardown. A sealed intentional Stop is not retroactively a source failure. Format changes, observed gaps and loss before Stop interrupt the attempt. A storage or recorder overload error leaves preview independent. The recorder's 32 MiB raw limit, timing policy, full decode, no-replace publication and recovery checks remain intact. Replacement and UI disconnect are locked during capture and settlement. Graceful shutdown commands Stop on a healthy feed and waits for settlement. There is no automatic recording across reconnects. Encoded remux and flight-associated storage are deferred.
