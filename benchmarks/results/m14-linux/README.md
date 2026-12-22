# M14 · Embedded deployment preparation on the Linux host

**Deployment decision · Await a physical board.** No ARM64 executable was run. These [host controls](../../README.md#fullscreen-device-runs) accompany the [native procedure](../../../docs/EMBEDDED_LINUX.md). A 120 s recording again missed its deadline. Keep the [audit hold](../../../docs/M13_RELIABILITY_AUDIT.md) in place. No target-to-desktop performance ratio is available.

## Environment and reproducibility

The working tree was based on `87bbfbf84a3fb5418e63b3f029d7737b50237522` with the M14 changes. Debian 13 x86-64 VM, kernel 6.18.64, AMD EPYC 9V74, five allowed logical CPUs with four-core quota, 32 GiB cgroup limit and overlayfs. GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, Qt 6.8.2, GStreamer 1.26.2, FFmpeg 7.1.5 and Python 3.12.14. Release media build with `-O3 -DNDEBUG`, QML profiling off. See the [initial build, fixture and workload hashes](matrix/environment.json). The later shell verification used [a rebuilt UI harness](updated/environment.json) with accepted frame counts. The media probe binary was unchanged.

- [Device inventory and write screen](device.json) found no video, input or DRM render nodes and no supported thermal or GPU readings. The separate [camera 0 trial](camera.json) failed admission with `source-unavailable` and zero textures. V4L2 factory presence did not make a camera available. Qt reported Software on offscreen QPA. The X11 display rejected the command session's connection. XCB, EGLFS, Wayland, panel scanout and physical touch remain untested. The graphics kit included XCB and EGLFS plugins. No Wayland QPA plugin was present in that kit.
- Factory inspection reported zero hardware-tagged video decoder factories. Local file runs used `vp8dec` or `openh264dec`. No hardware acceleration evidence. No temperature, GPU, battery or throttling result. The VM's CPU quota is unrelated to board clocks or thermal throttling.
- Ran `cmake --preset debug` and `cmake --preset media`, built each with `cmake --build --preset <preset> --parallel 3`, built the UI and profiling harnesses and `check-qml`, then ran `ctest --preset <preset> --output-on-failure`. [Test inventory](tests.json) includes all 18 Debug and 32 media cases. All passed, including injected touch, simulated navigation, storage errors, live recording and startup with missing, malformed and plugin-unavailable inputs. The 11 benchmark unit tests, desktop entry validation, Clang-Format and targeted Clang-Tidy 19 checks passed. No new GitHub or Windows run is implied.
- Ran `cmake --install build/media --strip --prefix "$stage"`. The stripped x86-64 executable was 5,711,176 bytes (SHA-256 `cd557012e821830c30fc4b76266183bc098442ecce8910791e9f41797b092895`). The staged tree occupied 5,600 KiB including the launcher. This omits system and Qt runtime packages. Linked dependencies resolved with the host kit active. A clean image installation is unverified.
- Used `QT_QPA_PLATFORM=offscreen:configfile=$screen` and `QT_QUICK_BACKEND=software` with the [720p](display-1280.json) and [1080p](display-1920.json) virtual screen descriptions. On each screen the staged `gcs --fullscreen --profile efficiency --media-smoke-test` exited successfully for the pattern and for both CTest fixtures selected via `--video-file`. A missing file produced a nonzero exit. The [probe](display-probe.jsonl) confirmed fullscreen geometry, 24 textures for the one-second 320 × 180 VP8 fixture and 30 for 640 × 360 H.264 at each size. File EOS does not require a duration timer. These checks measure application behavior only.
- A separate 32 MiB temporary-file test on overlayfs averaged 306.72 MiB/s with a worst 4.06 ms write-plus-fdatasync interval. A virtual filesystem and this short run cannot qualify eMMC, a removable disk, sustained writes or power-loss safety.

**Clean runtime-only verification.** Configured a separate empty host tree with `cmake --preset media -B "$runtime" -DBUILD_TESTING=OFF -DGCS_QML_PROFILING=OFF`. Ran `cmake --build "$runtime" --parallel 3 --target gcs` and `cmake --install "$runtime" --prefix "$cleanStage" --strip`. Only the executable and validated desktop entry were installed. This executable (SHA-256 `e2e28e16c4e9850e29267c4f08f36787f20c3ed28f4d1e04b606e9c045eec7bb`) also passed the pattern and two file smoke checks on the 1280 × 720 virtual display. The staged size matched the test-enabled build. The host kit was active in both runs.

## File matrix

The [18 file trials](matrix/media.jsonl) all passed. Three passes per input and mode, paced 10 s video, 1280 × 720 software window and Efficiency profile. CPU covers process startup to exit including internal file verification, with 100% per core. RSS is the largest sampled value at nominal 1 s intervals. The worst delivery gap is measured inside the application. A texture or delivery is not a physical presentation timestamp.

| Input | Median CPU % preview / concurrent | Peak RSS MiB preview / concurrent | Worst gap ms preview / concurrent |
| --- | ---: | ---: | ---: |
| VP8 720p30 | 12.88 / 55.56 | 51.04 / 90.75 | 40.44 / 36.13 |
| H.264 1080p30 | 21.73 / 102.24 | 85.54 / 180.94 | 80.89 / 57.62 |
| H.264 720p60 | 20.97 / 89.05 | 58.07 / 105.24 | 46.12 / 31.57 |

All nine concurrent trials published once and left no partials. Independent VP8 decode counts matched 299 accepted frames for the 30 fps inputs and 599 for 60 fps. Capture starts after delivery begins. The same two H.264 fixture hashes appear in the [M11 matrix](../m11-linux/README.md#recorded-file-baseline). Concurrent CPU was 14.95 and 20.85 percentage points lower respectively on this run. The shared host, scheduling noise and different binaries prevent attributing this difference to the deployment changes. Desktop activation during the last pass is an additional confounder. The regenerated VP8 container hash differed, so no matched VP8 delta is reported.

## Extended run

[Five-minute trial](extended.json) · **Failed deadline**. The live synthetic pattern ran at 1280 × 720, 30 fps. Its 300 s timer expired, the session delivered 9,001 samples, created 8,998 textures and settled idle. Whole-process CPU averaged 26.36% of one core with 88.07 MiB peak sampled RSS. These figures include both preview-only and recording periods.

The writer saved one 90,411,241-byte file with 3,602 accepted frames, one library notification and no partials. FFprobe matched codec, geometry, count and size. The recording reported `overdue=true` and the process exited 1. This trial does not time the individual publication stages or establish a cause. Retain full readback validation. Investigate [H4](../../../docs/M13_RELIABILITY_AUDIT.md) before qualification. A single five-minute process cannot establish long-duration stability.

## Interactive checks

The [first 12 trials](matrix/shell.jsonl) passed the initial checks. After strengthening the UI harness to report recorder-accepted frame counts, we repeated `suite.py --only shell` and ran `workspaces.py` against the rebuilt executable. Preserve the earlier series as pre-change evidence only. The first series cannot establish accepted-count equality. Fixture hashes differ between the two UI series for the regenerated VP8 container. The later series is a functional regression check. Do not infer a performance change from their difference. See [timing definitions](../../README.md#workload-and-sampling-contract).

| Test | Observed result |
| --- | --- |
| [Repeated UI matrix](updated/shell.jsonl) | 12/12 passed. Four 8 s capture and navigation trials each published once, FFprobe decoded 243 of 243 accepted frames and no partials remained. Stop to library notification ranged from 617.49 to 656.98 ms. The slowest injected input to next swap during navigation was 41.18 ms. |
| Diagnostics and library | Both disabled runs collected zero diagnostic points. Each enabled and Engineering run collected nine. Each library run completed ten page visits. Hidden preview intentionally reduces texture counts. |
| [Workspace series](workspaces.jsonl) | 8/8 passed. All six recordings decoded 183 of 183 accepted frames. Both full tours completed 12 transitions and returned to View. Stop remained accessible. |
| [Virtual fullscreen](fullscreen.jsonl) | Both 6 s navigation runs stayed fullscreen, recording 183 of 183 frames each at a 720p30 input. Stop to notification was 455.94 ms on the virtual 720p display and 475.98 ms at 1080p. No hardware or panel claim. |

For the virtual fullscreen extension, use the Linux lab environment above with `TMPDIR` on scratch storage. The configuration files are specific to the host Qt offscreen plugin. Run from the checkout root with the media build and CTest fixtures present.

```sh
PYTHONPATH=benchmarks/scripts python3 -B - <<'PY'
from pathlib import Path
import json, tempfile
from display import environment_for
from suite import shell_trial, passed

base = Path("benchmarks/results/m14-linux").resolve()
for size in (1280, 1920):
    with tempfile.TemporaryDirectory() as folder:
        env = environment_for(folder, None)
        env.update(GCS_BENCH_FULLSCREEN="1",
                   QT_QPA_PLATFORM=f"offscreen:configfile={base}/display-{size}.json")
        row = shell_trial(Path("build/media"), Path(folder), "navigation", 6, env)
        result = row["result"]
        row["passed"] = (passed(row) and result.get("windowWidth") == size
                         and result.get("windowHeight") == size * 9 // 16)
        print(json.dumps(row))
        if not row["passed"] or not row["stopWithin3s"]:
            raise SystemExit("Virtual fullscreen check failed")
PY
```

Virtual display results cover Qt's state and window dimensions. A click-to-swap observation is an application response proxy. The original 3 s Stop maximum still applies, and short clips cannot clear the longer deadline failure.
