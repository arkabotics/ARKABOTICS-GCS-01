# 0.15.0-research.1 · Release fixture trials

**Recording at 1080p failed once in three attempts.** Use the Alpine clip for the short recording demonstration. Motion is a playback and stress fixture. The initial [paired run](paired.jsonl) includes a failure. The [two additional pairs](repeat.jsonl) retain successful retries separately.

## Conditions

Debian 13.7, x86-64 Linux 6.18.64, shared AMD EPYC 9V74 host, four CPU equivalents by cgroup quota. GCC 14.2.0 Release, Qt 6.8.2 offscreen software renderer, 1280 × 720 probe window, GStreamer 1.26.2, Efficiency profile. Video-only files play to EOS. The demo inputs are synthetic. Alpine is 12 s VP8 720p30 decoded with vp8dec. Motion is 8 s H.264 1080p30 decoded with openh264dec. Concurrent runs use the VP8 output graph. Diagnostics UI and hardware counters are off.

| File and mode | CPU % of one core | Peak sampled RSS MiB | Delivered / textures | Recorder outcome |
| --- | ---: | ---: | ---: | --- |
| Alpine preview | 17.74 | 51.23 | 360 / 360 | Off |
| Alpine concurrent | 107.89 | 91.20 | 360 / 360 | 359 verified |
| Motion preview | 29.66 | 85.44 | 240 / 240 | Off |
| Motion concurrent | 77.59 | 196.65 | 240 / 238 | **Incomplete** after 82 frames |
| Motion repeat 1 preview | 29.78 | 85.38 | 240 / 240 | Off |
| Motion repeat 1 concurrent | 117.73 | 180.82 | 240 / 237 | 239 verified |
| Motion repeat 2 concurrent | 122.11 | 172.97 | 240 / 240 | 239 verified |
| Motion repeat 2 preview | 41.60 | 85.34 | 240 / 237 | Off |

Process CPU is user plus system time divided by monotonic child lifetime, including startup, internal validation and teardown. External FFprobe runs afterward. RSS comes from Linux /proc at nominal one-second intervals and can miss peaks. Delivered counts describe application handoff. Texture submissions can lag or coalesce. Neither measures scanout. Recording begins after presentation starts, explaining the start offset. Each successful file matched FFprobe count, VP8 geometry and bytes, with one library notification and no partials.

The failed run reached a 33,177,600-byte queue peak, reported writer-overloaded at 2,733 ms accepted duration, left one partial, published nothing and exited 1. Its lower whole-process CPU includes preview after recording stopped. The largest delivery interval was 149.62 ms. Screenshot inspection work overlapped the initial series on the shared host. The two repeats ran separately without that work. Contention is plausible but causation is unproven. No queue size, validation or encoding changes were made. Three attempts cannot determine failure probability. Investigate [H2 and H4](../../../docs/M13_RELIABILITY_AUDIT.md) under controlled contention and sustained storage pressure.

## Repeat

Build the [Release media preset](../../../docs/release/VERIFICATION.md). From the source root set DEMO to the extracted demo directory. Use a private writable scratch volume with recording space. The harness deletes its own temporary trial files after collecting evidence. Preserve the JSON lines, including nonzero child exits, before assessing outcomes.

```sh
PYTHONPATH=benchmarks/scripts python3 -B - "$DEMO" <<'PY'
import json, sys, tempfile
from pathlib import Path
from display import environment_for
from suite import media
for name, files, passes in [("paired", ["Alpine.webm", "Motion.mp4"], 1),
                            ("repeat", ["Motion.mp4"], 2)]:
    paths = [Path(sys.argv[1]).resolve() / f for f in files]
    plan = {"passes": passes, "fixtureSeconds": 12}
    with tempfile.TemporaryDirectory() as folder, open(name + ".jsonl", "x") as out:
        for row in media(Path("build/media"), plan, paths, environment_for(folder, None)):
            print(json.dumps(row), file=out, flush=True)
PY
```

These are short host observations from the engineering probe. They establish neither production stability nor physical latency. The [earlier five-minute workload](../m14-linux/README.md#extended-run) missed its recording deadline even though all 3,602 accepted frames decoded. That historical failure remains open.
