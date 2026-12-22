# 0.15.1 desktop multimedia spot check

Debian 13 x86-64, four cores of CPU quota, GCC 14.2, Qt 6.8.2 offscreen software rendering, GStreamer 1.26.2, VP8 software decode, efficiency profile, linux-release Ninja preset. The same 12-second M15 Alpine.webm fixture supplied 360 video frames at 1280×720 and 30 fps. See [probe and fixture hashes and results](playback.json).

| Run | Wall seconds | CPU % of one core | Peak sampled RSS MiB | Delivered | Texture submissions | Largest delivery gap ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Playback | 12.17 | 32.75 | 51.15 | 360 | 349 | 210.1 |
| Playback with capture and verification | 14.21 | 96.13 | 94.56 | 360 | 359 | 81.6 |

The second run finalized a silent VP8 WebM with 359 frames, 11,967 ms and 8,989,265 bytes. Admission starts after the first input sample. FFprobe independently decoded 359 frames at 1280×720 and reported 30/1. The application reported one library notification and a peak writer queue of 7,372,800 bytes.

Use the existing benchmarks/scripts/observe.py observe function with the following two command vectors, the same environment, 55-second timeout and 0.25-second period. Use an empty local output directory.

```sh
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
probe=build/linux-release/bin/gcs_media_probe
"$probe" --file "$fixture" --profile efficiency
"$probe" --file "$fixture" --profile efficiency --record-dir "$store" --record-format webm-vp8
ffprobe -v error -count_frames -select_streams v:0 -show_entries stream=width,height,codec_name,nb_read_frames,r_frame_rate -of csv "$store"/*.webm
```

One sample per workload, shared virtual host with concurrent static analysis. CPU is child CPU time over elapsed process lifetime including teardown and validation. RSS sampling can miss peaks. Delivery ends at the application handoff. Texture submissions cannot establish display scanout. This is the media probe, not the cost of every QML screen. Variation, host contention, startup and drain time preclude a throughput guarantee or inference of hardware acceleration. No physical camera, GPU, power or thermal measurements.
