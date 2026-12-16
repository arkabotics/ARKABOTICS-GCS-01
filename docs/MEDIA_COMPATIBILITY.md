# Media compatibility review

**M05 · Local evidence on 2026-12-15.** Repository baseline `2c7d23e`. No package installation, application dependency change, pipeline run or hardware qualification. Observations apply only to this Linux cloud environment with its activated Qt kit. The [decision](adr/0007-media-backend.md) remains proposed.

## Observed environment

| Probe | Observed result | Interpretation |
| --- | --- | --- |
| OS and resources | Debian 13 x86-64, cgroup CPU quota 400000/100000 µs, memory limit 32 GiB | Shared development environment with a four-CPU quota. No reference hardware inference. |
| Toolchain | GCC/G++ 14.2.0, CMake 3.31.6, Ninja 1.12.1, Clang-Format and Clang-Tidy 19.1.7. No `clang++` or `aarch64-linux-gnu-g++` on PATH | Native C++20 probes possible. No Windows or ARM build evidence. |
| Qt | Qt 6.8.2, Quick and Concurrent in the current targets. Multimedia CMake package, QML import, FFmpeg plugin and SQLite driver present. SQLite pkg-config 3.46.1 | Separate CMake probe linked `Qt6::Quick` and `Qt6::Multimedia`. No SQLite adapter in GCS. |
| Qt media probe | FFmpeg 7.1.5 loaded. `QMediaCaptureSession` accepted `QVideoFrameInput`, `QVideoSink` and `QMediaRecorder`. `QMediaFormat` reported 13 file formats and 11 video codecs in each direction. No HW frameworks listed. | API and discovery only. No samples sent, no encoding, decoding, timestamp, quality, mux or concurrency evidence. Counts do not establish any particular working combination. |
| Graphics | Mesa DRI 25.0.7. Qt xcb, EGLFS, linuxfb and offscreen platform plugins present. Forced offscreen software Quick smoke succeeded. Offscreen `QOpenGLContext::create()` returned false. No `/dev/dri`, `/dev/video*` or system Vulkan ICD directory observed | Development headers and platform plugins do not establish usable accelerated rendering. GL, Vulkan, direct import and physical scanout unverified. |
| GStreamer | Runtime 1.26.2. Debian base, good and bad packages 1.26.2 and ugly 1.26.3. `gst_init_check` succeeded via the installed shared library | Discovery possible without compiling an engine. |
| Present factories | `appsrc`, `appsink`, `tee`, `queue`, `videotestsrc`, `videoconvert`, `playbin`, `decodebin`, `h264parse`, `openh264dec`, `vp8dec`, `x264enc`, `vp8enc`, `matroskamux`, `mp4mux` and `splitmuxsink` | Registry entries only. A factory can fail to load, link or negotiate. No codec or redistribution approval inferred. |
| Missing factories | `glupload`, `qml6glsink`, `qmlglsink`, `avdec_h264`, `vah264dec` and `vaapih264dec` | Cannot claim the Qt 6 GL sink path or these decoders. Qt's FFmpeg backend does not supply GStreamer factories. |
| Missing development tools | GStreamer headers absent from system and kit includes. pkg-config could not resolve `gstreamer-1.0`, `gstreamer-app-1.0`, `gstreamer-video-1.0` or `gstreamer-gl-1.0`. No `gst-inspect-1.0` or `gst-launch-1.0` | Native GStreamer build and GL integration blocked in this kit. Base GCS unaffected. |

### Rechecking

Activate the Qt kit per the [build guide](../BUILD_GUIDE.md). Verify the intended prefix before concluding a package is missing. These inventory commands are read-only.

```sh
c++ --version
cmake --version
ninja --version
qmake6 -v
ffprobe -version
for package in gstreamer-1.0 gstreamer-app-1.0 gstreamer-video-1.0 gstreamer-gl-1.0 sqlite3
do
    pkg-config --modversion "$package" || printf 'Unavailable %s\n' "$package"
done
QSG_INFO=1 QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software build/release/bin/gcs --smoke-test
```

For the local Qt check an isolated C++20 executable used `find_package(Qt6 6.8 REQUIRED COMPONENTS Quick Multimedia)`, created a `QGuiApplication`, attached the three public objects above, queried supported file formats and video codecs for Encode and Decode and tried an offscreen context. It ran with `QT_MEDIA_BACKEND=ffmpeg`, `QT_QPA_PLATFORM=offscreen` and `QT_QUICK_BACKEND=software`. For GStreamer an isolated registry and a temporary Python ctypes probe loaded `libgstreamer-1.0.so.0`, called `gst_init_check` and `gst_version_string`, looked up each named factory via `gst_element_factory_find` and released each reference. Repeat with `gst-inspect-1.0` on equipped hosts. These probes are outside the source tree.

## Candidate comparison

| Concern | GStreamer native adapter | Qt Multimedia public adapter |
| --- | --- | --- |
| Input and timing | Explicit negotiated caps, app source, buffer timestamps, segments and bus events. Must translate clocks and retain per-generation identity. | Strong local playback baseline via QMediaPlayer and QVideoSink. QVideoFrameInput handles supplied video frames through QMediaCaptureSession with supported backends. No general compressed handoff from QMediaPlayer to QMediaRecorder. |
| Concurrent recording | Can split parser output before decode and remux compatible encoded data. Separate queues alone cannot isolate a blocked sink. Prove branch-only finish, error isolation and bounded credits. | Recorder tied to capture capabilities. A raw-frame path may require conversion and encoding. Check readiness, rejected input, timestamp fidelity and completion. Do not assume remux or lossless recording. |
| Rendering | appsink plus public Qt bridge for a measured copy baseline. qml6glsink needs compatible Qt 6, OpenGL contexts and a shared GL display. Prove initialization order, item lifetime and graph invalidation. | Public QVideoSink and VideoOutput can reduce custom glue. Verify actual backend, memory path, mapping cost, color and timestamp availability. Queued signals can retain frames. |
| Diagnostics | Detailed stage counters and bus errors possible. More work to own GLib dispatch, streaming callbacks and shutdown. | Fewer integration surfaces. Less control over internal queues, hardware selection and precise loss attribution. Mark unobservable stages unknown. |
| Deployment | Ship compatible runtime, plugins, registry policy and dependencies per OS. Validate architecture, runtime linkage, security updates, package size, plugin and codec rights. | Reuse Qt deployment tooling. Verify matching Qt multimedia plugin, FFmpeg libraries, target codecs and licensing. Behavior varies across platforms and builds. |

**Recommendation.** Evaluate GStreamer first for simultaneous preview and encoded recording. Use a public Qt Multimedia probe as the baseline for file playback and supported raw-frame workflows. Choose per qualified capability. Do not load both by default or silently switch active engines. If neither meets mandatory gates, retain the M04 build and return for review.

## Target risks and evidence required

M05.1 adopts the [UNO Q 4 GB as a development reference](../EMBEDDED_OPTIMIZATION_GUIDE.md#reference-and-evidence). No ARM64 board was available for these probes. Confirm header and runtime versions on the actual Debian image, deployment of matching Qt platform and QML plugins, display stack, decoder and encoder access, memory sharing, external storage and sensor visibility. A working x86-64 plugin inventory is insufficient evidence for the target.

| Platform | Critical compatibility work |
| --- | --- |
| Windows 11 x86-64 | Test the intended MSVC/Qt kit with matching GStreamer MSVC SDK and runtime. Qt Quick D3D11 cannot be assumed to share GL textures. Compare an explicit copy path with supported native interop. Verify deployment without development PATH, file locking and safe rename. |
| Linux desktop | Test actual Wayland and X11 sessions, Qt render API, EGL/GL display sharing, plugin discovery, driver and decoder. Validate format modifiers and synchronization before considering DMA-BUF. Confirm storage semantics on approved filesystems. |
| ARM64 Linux | Select board, BSP, sysroot, Qt build, display stack, memory and storage. Verify vendor plugins, decoder pool limits, shared memory bandwidth, thermal throttling, sustained writes and flash endurance. Require target-side soak and measured copies. No zero-copy or frame-rate claim. |

### Proposed dependency policy

M05 adds **no** build flags, links or minimum versions. In M06, after approval, use independent opt-in probe targets, off by default. Discover Qt Multimedia only inside its option. For GStreamer, discover core, app and video with imported pkg-config targets or equivalent supported SDK metadata. Require GL only for the GL probe. Link SDK targets privately, keep implementation headers private and audit transitive link and deployment closure. An explicitly requested missing SDK fails that probe configuration with an actionable error. A missing runtime feature reports unavailable in the application.

Run base-only, Qt probe and GStreamer probe builds separately. Choose minimum versions from results, including API availability on the board. Record all plugin versions, shared libraries, supported controls, fixture rights and license review. Do not assume that newer GStreamer documentation applies to the installed runtime. If a path needs a private Qt API, reject that path.

### Public API references for implementation review

- Qt 6.8 [QMediaPlayer](https://doc.qt.io/qt-6.8/qmediaplayer.html), [QVideoSink](https://doc.qt.io/qt-6.8/qvideosink.html), [QMediaCaptureSession](https://doc.qt.io/qt-6.8/qmediacapturesession.html), [QVideoFrameInput](https://doc.qt.io/qt-6.8/qvideoframeinput.html) and [QMediaRecorder](https://doc.qt.io/qt-6.8/qmediarecorder.html).
- GStreamer [appsrc](https://gstreamer.freedesktop.org/documentation/app/appsrc.html), [appsink](https://gstreamer.freedesktop.org/documentation/app/appsink.html), [tee](https://gstreamer.freedesktop.org/documentation/coreelements/tee.html), [queue](https://gstreamer.freedesktop.org/documentation/coreelements/queue.html), [qml6glsink](https://gstreamer.freedesktop.org/documentation/qml6/qml6glsink.html) and [splitmuxsink](https://gstreamer.freedesktop.org/documentation/multifile/splitmuxsink.html).

## M06 prototype

The earlier M05 inventory is historical. The matching Debian development packages and tools were staged in an isolated workspace prefix. Qt 6.8.2, GCC 14.2.0 and native GStreamer 1.26.2 built and ran the [engineering harness](MEDIA_FOUNDATION.md) on Debian 13 x86-64. The base executable has no GStreamer or Qt Multimedia shared library in its observed `ldd` closure. An explicit SDK request with the prefix removed failed at configuration for the three required pkg-config modules.

| Path | Observed | Qualification limits |
| --- | --- | --- |
| Qt Quick | Initialized offscreen software renderer, 800 × 600 color-bar capture with expected letterboxing and cleared output after failure | No physical scanout, GPU, HDR, rotation, color calibration or GL import evidence |
| Live pattern | `videotestsrc`, paced 1280 × 720 at 30 fps, BGRx output, timed stop and injected live EOS | No camera or provider latency claim |
| Linux file | `fdsrc`, `matroskademux` and `vp8dec` produced 24/24 frames at 320 × 180. `qtdemux`, `h264parse` and `openh264dec` produced 30/30 frames at 640 × 360. Both also passed [longer short samples](PERFORMANCE_BUDGET.md#m06-short-runs). | Trusted video-only fixtures. No general codec compatibility, damaged-tail detection or arbitrary URL support |
| Camera | `v4l2src` factory present. No `/dev/video*` device. Request for index 0 returned `source-unavailable` with zero samples. | Raw V4L2 path implemented, hardware opening, removal, permissions and actual formats unverified |
| Qt Multimedia comparison | An isolated public `QMediaPlayer` and `QVideoSink` check loaded the FFmpeg 7.1.5 plugin. It delivered the same two one-second files as YUV420P, NoHandle, 24 and 30 valid frames respectively. | Sink observation only. This check did not exercise the GStreamer display bridge, branch access or concurrent recording. No Qt Multimedia link was added. |
| Unavailable paths | No `/dev/dri`, `qml6glsink`, `avdec_h264` or `vaapih264dec` on this runner | Acceleration remains unverified. Windows, ARM64, device-specific memory sharing and installed deployment packs require separate work. |

Registry evidence includes LGPL tags on the app, videoconvertscale, video4linux2, vpx, matroska and isomp4 plugins and a BSD tag on the OpenH264 plugin. Check every actual plugin, codec library and distribution term before packaging. The Qt compatibility probe identified a GPL FFmpeg build. The CLI generators and development fixtures are test dependencies. Neither plugin tags nor fixture success constitutes redistribution approval.

The Qt comparison supports a playback option. Retain GStreamer as an optional preview candidate because the fixed graph exposes parser, decoder and bounded sink choices. Production encoding and recording remain unqualified. See [ADR 0011](adr/0011-local-video-prototype.md).

## M07 recording profiles

| Candidate | Compatibility and cost | Disposition |
| --- | --- | --- |
| VP8 in indexed WebM | Works with the installed GStreamer 1.26.2 factories, the existing VP8 reader and FFmpeg. 8-bit I420 conversion and lossy software encoding can change fine color detail, especially for decoded files. WebM device support varies. | Only explicit `webm-vp8` output. Silent video at source geometry and cadence. Target 6 Mbit/s through width 1280 and 10 Mbit/s above, 2 or 4 VP8 threads and `cpu-used` 6 or 12 respectively, keyframe distance up to 30, no encoder frame dropping. Rates are targets. |
| H.264 in MP4 | Broad playback support and possible device acceleration. Codec availability, rights and finalized index behavior vary by deployment. The installed OpenH264 decoder proves only input capability. | H.264/MP4 input can be transcoded. MP4 output is refused. |
| Encoded passthrough into a compatible container | Best source fidelity and lower CPU cost where stream timing, framing and random access permit it. | Preferred future option for compressed input. Requires a new pre-decode handoff. No silent transcode fallback. |
| Raw or lossless capture | Avoids lossy coding but 720p30 BGRx alone consumes about 105 MiB/s before container overhead. | Excluded from this storage and bandwidth envelope. |

The software path uses public GStreamer APIs and no Qt Multimedia or private Qt dependency. Registry presence does not prove throughput, color fidelity or storage capability. See [measured runs](PERFORMANCE_BUDGET.md#m07-concurrent-recording) and [ADR 0012](adr/0012-verified-local-recording.md).
