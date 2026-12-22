# Release verification · 0.15.0-research.1

**Disposition · Limited local research use.** The automated suites passed. A separate 1080p recording stress trial failed. [All eight probe runs](../../benchmarks/results/m15-linux/README.md) are retained, including the failure. The [audit](../M13_RELIABILITY_AUDIT.md) remains open.

## Build and automated checks

A fresh source copy included tracked and pending non-ignored files, without Git metadata or previous build outputs. The Qt-free libraries, Debug desktop and Release multimedia configurations used separate empty build directories. Packaging was refreshed after updating the recording warning. The extracted executable stayed byte-identical. No multimedia implementation, queue policy or quality setting changed for M15.

The host used Debian 13.7 x86-64, GCC 14.2, CMake 3.31.6, Ninja 1.12.1, Qt 6.8.2, GStreamer 1.26.2, FFmpeg/FFprobe 7.1.5 and LLVM tools 19. Set up the [matching kit and plugins](../../BUILD_GUIDE.md) before starting. From the clean source root run these commands with Bash and writable temporary space.

```bash
set -eo pipefail
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
cmake -S . -B build/core -G Ninja -DGCS_CORE_ONLY=ON -DBUILD_TESTING=OFF
cmake --build build/core --parallel 3
cmake --preset debug
cmake --build --preset debug --parallel 2
cmake --preset media
cmake --build --preset media --parallel 4
cmake --build --preset media --target check-qml
for preset in media debug; do
    ctest --preset "$preset" --output-on-failure --output-junit "$PWD/build/$preset.xml"
done
python3 -B benchmarks/scripts/test_benchmarks.py
find src tests benchmarks -type f \( -name '*.h' -o -name '*.cpp' \) -print0 |
    xargs -0 clang-format-19 --dry-run --Werror
clang-tidy-19 -p build/media src/app/main.cpp src/presentation/SettingsModel.cpp \
    src/app/media/main.cpp benchmarks/ShellBench.cpp
cpack --config build/media/CPackConfig.cmake -B build/packages
sh cmake/verify-linux-package.sh build/packages/*.tar.gz 0.15.0-research.1
```

| Check | Observed on this host |
| --- | --- |
| Qt-free core | Compiled and linked, tests off in this configuration |
| Debug desktop | 19/19 CTest cases passed in 9.32 s |
| Release with GStreamer | 33/33 CTest cases passed in 57.60 s, including the base tests |
| Inventory | [JUnit-derived cases](tests.json) checked with the workflow inventory, no skipped CTest cases |
| Lab tests | 11/11 Python tests passed |
| Source checks | Project C++ formatting and QML lint passed. Targeted Clang-Tidy produced no project diagnostics. Non-user warnings were suppressed by the tool. |
| Linux package | SHA-256, extracted contents, exact CLI version, fullscreen pattern startup, video texture and shutdown passed with the host kit. Linked libraries resolved. |
| Additional UI checks | Local playback, recording with navigation, Engineering, diagnostic export and workspace navigation passed with offscreen Qt Quick. |

The GitHub workflow now checks the Linux package on the media job. This local verification did not run hosted Actions, the full sanitizer and build matrix, a Windows build, an ARM target or a fresh OS installation.

## Independent file check

The Linux TGZ is 3,533,887 bytes. Its SHA-256 is `5527714e8129fd0a53860346d6c57913dcbaf73ab5ed2a146168f6b89193d0f1`. The stripped executable is 5,711,176 bytes. Host dependencies and demo files are separate. Rebuilds may differ in timestamps and other metadata.

Set APP to the absolute path of the unpacked bin/gcs and DEMO to the absolute path of the demo folder. Run the following from the matching source root.

```sh
python3 -B cmake/check-demo.py "$APP" "$DEMO"
```

[Results](demo-check.json) combine full independent FFprobe decoding with separate packaged application startup checks. FFprobe matched 360 VP8 frames for Alpine, 240 H.264 frames for Motion and 183 VP8 frames for Recorded. Each timestamp was within 1.1 ms of the expected 30 fps timeline. The recording matched the probe's 4,620,330 bytes, 1280 × 720 geometry and 6,100 ms accepted duration. One publication notification was reported. A negative control changing the expected size by one byte was rejected. The app opened all three files, including Alpine with telemetry. Its smoke check only requires startup, texture delivery and clean shutdown. FFprobe checks file structure and decoded timeline, without proving pixel fidelity or source completeness.

The supplied recording was made with the same engine through its engineering client. Repeat with a fresh output directory. Start and stop scheduling can change the frame count. Preserve the supplied examples and compare any new output against its own report.

```sh
trial="$(mktemp -d)"
build/media/bin/gcs_media_probe --file "$DEMO/Alpine.webm" --profile efficiency \
    --record-dir "$trial" --record-format webm-vp8 --record-ms 6000
ffprobe -v error -select_streams v:0 -count_frames \
    -show_entries stream=codec_name,width,height,nb_read_frames "$trial"/*.webm
```

## Screenshots and measurement boundaries

The [portfolio](PORTFOLIO.md) uses Qt window captures from the actual test clients. Live View and recording used Alpine. The diagnostics run looped that fixture three times using FFmpeg stream copy. The offline map shows separate simulated telemetry. These are independent runs from the benchmark table. The host clock, test storage and software rendering apply only to those captures.

The [benchmark method and raw results](../../benchmarks/results/m15-linux/README.md) cover process CPU and memory, application delivery, textures and independent recording checks. The [diagnostics guide](../DIAGNOSTICS.md) defines each interval. Physical display timing, GPU utilization, decoder acceleration, local camera, real touch, power and thermal qualification remain unverified. No external video delivery path or end-to-end latency was tested. This is a reproducible self-test with an independent decoder check. No outside laboratory validated the device.
