# M17 · Network video verification

**CONDITIONAL.** The local 720p30 RTSP/H.264 path reached the existing Qt surface, recorded a verified file, and interrupted safely on detected loss. A 1080p30 concurrent recording failed from writer pressure. The larger workload, adverse networks, long-running operation and physical deployment remain unqualified. Keep the [M16 hold](MILESTONE_16_VALIDATION_REPORT.md), including P10. No 0.17.0 release, version bump, tag, deployment, push or M18 work.

## Baseline and method

Started on the existing work branch at 87bbfbf84a3fb5418e63b3f029d7737b50237522 with the uncommitted 0.16.0-research.1 source tree (358 source and documentation paths in the pre-edit manifest). Preserve those changes and the packaged baseline. Refer to the [implementation report](M17_NETWORK_VIDEO.md), [ADR 0020](adr/0020-rtsp-input.md) and [raw observations and commands](../benchmarks/results/m17-linux/README.md).

Debian 13.7 x86-64, Linux 6.18.64, AMD EPYC 9V74 virtual host, five logical CPUs, cgroup quota four CPUs and 32 GiB, GCC 14.2, Qt 6.8.2, GStreamer 1.26.2, FFmpeg 7.1.5, CMake 3.31.6, Ninja 1.12.1. Existing media Release preset. Offscreen Qt software scene graph, Efficiency profile. No DRM render node or camera. The registry had the required RTSP, OpenH264 and VP8 factories and reported zero hardware decoder factories. The observed decoder was openh264dec in software. No verified GPU acceleration, physical pixels, power, thermals or network delivery performance.

The fixture generated one second of moving testsrc2 video before measurement and served repeated baseline H.264 over loopback. Sender CPU is excluded from receiver accounting but shares the host. The native app smoke requires a Live View texture. The instrumented probe uses the same C++ session, surface and recording ports. The 20 s receiver timer starts on first valid frame. The 17 s recording timer starts on observed Active. Independent FFprobe readback runs after exit. Timing-sensitive trials ran serially. All measurements are single trials unless otherwise stated.

## Measurements

| Input and operation | Inbox / delivered / textures | First sink ms | Largest delivery gap ms | CPU % | Peak RSS MiB | RSS change MiB | Peak threads / FDs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 720p30 preview | 601 / 601 / 596 | 67.20 | 99.58 | 25.75 | 61.92 | +3.76 | 12 / 13 |
| 720p30 plus recording | 601 / 600 / 589 | 56.68 | 123.97 | 63.98 | 108.13 | +1.86 | 15 / 20 |
| 1080p30 preview | 601 / 600 / 599 | 73.45 | 192.43 | 36.79 | 88.70 | +8.08 | 12 / 13 |
| 1080p30 failed recording trial | 601 / 601 / 601 | 69.87 | 178.47 | 37.20 | 90.78 | +8.25 | 14 / 13 |

CPU is whole receiver process time, one core = 100%. RSS change compares last and first three samples at 500 ms intervals. Short peaks may be missed. The failed trial was mostly preview, so its mean CPU cannot represent concurrent operation. First sink measures session open through decoded frame observation. Delivery gaps are between delivered observation timestamps. Delivery was about 30 fps in the four rows. Texture submissions do not prove completed display. Receiver-local age is independent of unavailable sender capture age.

- **720p30.** 513 accepted and independently decoded VP8 frames. One 12,892,605-byte WebM, one notice and no partial. Private raw peak 14,745,600 bytes. Stop to verified publication 436.59 ms. This short recording does not close the M16 two-minute completion failure or establish a percentile.
- **1080p30.** Four admissions exhausted the private raw capacity at 33,177,600 bytes. No file was published. The probe and larger benchmark exited 1. Preview continued. Keep this recording workload outside the qualified set. No changes to the quality policy, timing tolerances or memory limit.
- **Deliberate cuts.** Close TCP at frame 45. Both workloads reported incomplete after 44 admissions and zero published files. The probe exited 1 by design. The benchmark requires that failure and a fresh generation. Interrupted to Running took 549 ms at 720p and 506 ms at 1080p including backoff. The 720p trace observed the first Running at 43 ms, Interrupted at 1,533 ms, Reconnecting at 2,059 ms and fresh Running at 2,082 ms. The duration is measured from application recognition of loss, excluding the unknown upstream latency.

## Failures, investigation and regression coverage

1. The first throwaway fixture used mismatched bytes/text header keys. It failed before delivering RTSP. A subsequent adapter check assumed the final RTP pad structure name during SDP selection and rejected valid offers. Selection now checks media and encoding at offer time and the actual RTP type at dynamic pad link.
2. GStreamer jitter logs showed packet drops at the initial latency boundary. Fast-start after two packets and removal of a second sink scheduling delay permitted startup. Two later ordinary recording tests interrupted after 38 and 26 frames. Both withheld publication. Scheduling gaps were present, though the precise origin of each loss was not independently established. The compressed queue was added to separate RTP admission and decode. Both the focused and full loopback suites then passed. Short runs cannot rule out recurrence.
3. **media.rtsp** uses a local reserved non-listening port, an empty plugin registry, H.265-only offer, valid H.264, TCP cut, skipped RTP sequence and 1.2 s producer pause. The complete Release suite observed three unavailable attempts, one unsupported attempt for each of the missing-plugin and H.265 cases, 87 verified frames on normal Stop, two recoveries into generation two, and Stalled → Running on the pause. All three interrupted recordings stopped at 44 admissions with no success event. The pause kept the original generation.
4. **media.lifecycle and media.integration** exercise grammar, limits, deadlines, old-frame rejection, cancellation during open and backoff, duplicate replacement, delayed callback and no simultaneous owners. A deterministic worker models cancellation while connecting. Real DNS stalls and stuck native drivers are unqualified. Existing tests cover file cuts, format changes, recording cancellation, pressure, storage, delayed finalization, publication uncertainty and library restart. The full external M16 crash matrix was not repeated.
5. **Live UI** exercises touch and mouse source controls at both scales, invalid credential-bearing input, locked operations, endpoint clearing, failure presentation, disconnect and explicit return to the test source. Separate marker checks rejected authority passwords and query tokens in the app and probe. Captured stdout, stderr and disposable user files contained no generated marker. No authenticated network test was performed. The editor and CLI do not accept authentication.

## Build and test evidence

| Check | Exit | Outcome |
| --- | ---: | --- |
| Qt-free Debug build | 0 | Domain and application built without Qt |
| Debug build and check-qml | 0 | Incremental build and lint |
| Debug CTest | 0 | 27/27 in 14.58 s |
| Release media build and check-qml | 0 | Final incremental build and lint |
| Focused loopback CTest | 0 | 1/1 in 21.99 s |
| Release media CTest | 0 | 42/42 in 95.10 s including network, recording, library restart, QML and scaled UI |
| Python benchmark tests | 0 | 11/11 |
| Clang-Format 19 | 0 | All C++ headers and implementation files under src, tests and benchmarks |
| Clang-Tidy 19 | 0 | Seven selected implementation and test units. No project diagnostic. Compiler shadow and optional-string warnings from intermediate builds were corrected. |
| ASan and UBSan with leak checks | 0 | 7/7 in 26.71 s including fixture setup, lifecycle, integration, recording, library and frame tests |
| 720p control script | 0 | All three expected outcomes in 48.65 s |
| 1080p control script | 1 | Recording overload in 47.75 s matrix |

Run the [benchmark recipe](../benchmarks/results/m17-linux/README.md) in an isolated environment. The evidence ZIP includes command lines, child outcomes, elapsed seconds and XML test results. Early exploratory drivers returned zero even when a child failed. The automated suite checks the child results. No disabled tests were added.

```bash
cmake -S . -B build/core -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGCS_CORE_ONLY=ON -DBUILD_TESTING=OFF
cmake --build build/core -j4
cmake --preset debug
cmake --build --preset debug --parallel 4
cmake --build build/debug --target check-qml -j4
ctest --preset debug -V
cmake --preset media
cmake --build --preset media --parallel 4
cmake --build build/media --target check-qml -j4
ctest --preset media -V
python3 -B benchmarks/scripts/test_benchmarks.py
cmake --preset sanitize -B build/media-asan -DGCS_MEDIA_GSTREAMER=ON
cmake --build build/media-asan --target video_lifecycle_test video_test recording_test library_test video_frame_test gcs_media_probe -j4
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/media-asan -R '^media[.](lifecycle|integration|recording|library|frame)$' -V
```

## Change inventory

| Area | Principal files and effect |
| --- | --- |
| Domain and application | Video.h/.cpp, SourcePolicy.h and Lifecycle.h/.cpp add typed admission and the existing state machine's network transitions |
| Adapter and ownership | Backend.h/.cpp, Rtsp.h/.cpp, Pipeline.h/.cpp, Session.h/.cpp and Recorder.h/.cpp integrate acquisition, serialized retirement, timer cancellation and generation-specific loss |
| Presentation | LiveController.cpp, LiveModel.h/.cpp, DiagnosticsModel.cpp, LiveView.qml, LiveMenu.qml and StreamDialog.qml add controls, status, negotiated format and local age labeling |
| Entry points | src/app/main.cpp and src/app/media/main.cpp add safe validation feedback and probe evidence |
| Tests and build | Multimedia and shell CMake, LifecycleTest, VideoTest, LiveUiTest, rtsp_fixture.py and rtsp_test.py |
| Measurements and documentation | benchmarks/scripts/network.py, results/m17-linux, ADR 0020, project rules, architecture, product, user, build and test documents |

The evidence manifest lists all changed paths relative to the pre-edit working tree. The earlier media, recovery, rendering and performance-profile implementations remain in place. No package or shipping workflow change was made for this development revision.

## Extended preview and sanitizer follow-up

The first 720p30 minute trial had no deliberate fault. The three generations entered Interrupted at 2.203, 5.427 and 8.349 s. The receiver exited 1 after 8.48 s with 130 texture submissions and 81.75 MiB peak RSS. The underlying loss remains unexplained. Host contention is possible. Extending the fixture from 1,800 to 2,100 frames prevents an end-of-test race against a timer started on first delivery. That race cannot explain interruptions this early. The test now reports a missing negotiated format as an assertion failure even if a new generation has no format yet. The production binaries were unchanged. The final focused Release CTest passed 1/1 in 22.15 s.

| 60 s follow-up | Received / delivered / textures | First sink / max gap ms | CPU % | RSS first → last median, peak MiB | Peak threads / FDs |
| --- | ---: | ---: | ---: | ---: | ---: |
| Jitter trace enabled | 1,801 / 1,801 / 1,795 | 52.33 / 131.10 | 20.13 | 57.79 → 61.46, 61.46 | 12 / 14 |
| Trace disabled | 1,802 / 1,801 / 1,797 | 92.75 / 141.28 | 16.70 | 61.23 → 61.35, 61.35 | 12 / 13 |

Both runs used one connection. The ten-sample medians describe short-term memory behavior only. The traced run had no jitter-buffer queue-full messages. A separate diagnostic trial logged a TEARDOWN timeout with the minimal fixture, which sends packets without serving RTSP responses after PLAY. The probe reported successful cleanup. These trials do not establish leak freedom or quantify tracing overhead.

A separate 720p30 test used the Release GUI and instrumented receiver. It is outside the 7/7 sanitizer subset above.

```bash
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  python3 -B tests/multimedia/rtsp_test.py build/media/bin/gcs build/media-asan/bin/gcs_media_probe
```

| Attempt | Exit / elapsed | Evidence |
| --- | --- | --- |
| sanrtsp | 1 / 7.92 s | Unexpected interruption on normal capture after 19 admissions. The initial assertion tried to read absent format data. |
| sanrtsp2 | 1 / 18.64 s | Normal verified 86 frames. Cut interrupted at 42. In the gap case the writer hit raw-slot-limit at 29 before the expected source error. Capture remained incomplete with zero notifications. The strict cause check failed. |
| sanresume | 0 / 23.09 s | Normal verified 87 frames. Cut, gap and pause interrupted after 43, 44 and 43 admissions with no publication. Cut and gap recovered preview in generation two. The pause recovered in generation one. |

These are timing and capacity failures. No sanitizer violation was observed. Passing the last attempt does not erase the two misses. ThreadSanitizer and extended physical-device stress remain pending.

## Exit gate

**CONDITIONAL for controlled development.** Retain the existing version. The native 720p30 path and failure containment were demonstrated on this host. Continuous availability under load remains unproven. Keep 1080p30 recording outside the supported envelope. Before promotion, reproduce the sporadic interruptions with synchronized sender, jitter and scheduler observations, measure writer occupancy on the target, and repeat the fault matrix and a sustained recording without increasing the raw memory allowance or relaxing publication checks. M16 long-recording verification time and native teardown remain open. Windows, ARM64, physical acceleration, real cameras, external networks and camera-to-screen latency were not qualified here. Use only anonymous endpoints on controlled networks under the [documented trust restrictions](M17_NETWORK_VIDEO.md#trust-and-compatibility).
