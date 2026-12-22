# Arkabotics GCS-01
### A native touchscreen prototype for local video and recording

![Live View playing synthetic mountain footage](screenshots/live.png)

The central engineering question was whether a user could leave the video screen, inspect another workspace and finish a local recording without losing the session. The Linux prototype demonstrates that workflow with a native C++20 application, a Qt Quick interface and a GStreamer adapter. Automated tests start a capture, navigate away, stop from another workspace and open the published clip in the media library.

![Recording while the preview stays active](screenshots/recording.png)

## One source, two lifetimes

The preview displays the latest available frame. Recording has its own bounded queue, storage checks, VP8 encoder and file validation. The controller owns the session across screen changes. The library indexes the resulting file separately in SQLite. A failed writer can leave the preview available and report an incomplete capture without adding a library entry.

## What the measurements revealed

On a shared x86-64 Linux host using Qt software rendering, the probe delivered all 360 frames of a 12-second 720p30 VP8 input in both modes. CPU rose from 17.74% to 107.89% of one core with concurrent recording. Peak sampled process memory rose from 51.23 to 91.20 MiB. FFprobe decoded all 359 frames admitted after recording began.

The 1080p30 test exposed the cost of software transcoding. One of three attempts overloaded the writer after 82 frames. Both retries published 239 frames each. This makes input completeness, overload handling and finalization time the next engineering priorities.

![Engineering workspace during a separate recording trial](screenshots/engineering.png)

The Engineering workspace separates UI swap intervals from multimedia handoff timing and reports unavailable device counters explicitly. The screenshot shows a separate run with the same procedural source. Its swap intervals describe application behavior on a virtual display.

![Offline position review using simulated telemetry](screenshots/map.png)

The offline map and historical trail use synthetic telemetry. They are independent of the demonstration video. Physical ARM64 deployment, hardware decode, camera-to-screen latency and sustained field operation remain unverified.

[Experiments and raw data](../../benchmarks/results/m15-linux/README.md) · [Release verification](VERIFICATION.md) · [Architecture and scope](../../RELEASE.md)
