"""Isolate format conversion and encode CPU with identical, unpaced test inputs."""

import argparse
import json
from pathlib import Path
import statistics
import subprocess
import tempfile
import time

from observe import cpu
from measure_media import fixture


def command(width, height, tail):
    return ["videotestsrc", "num-buffers=120", "pattern=smpte", "!",
            f"video/x-raw,format=BGRx,width={width},height={height},framerate=30/1", *tail]


def jobs(clip):
    convert = ["!", "videoconvert", "!", "video/x-raw,format=I420"]
    for w, h, threads, speed, bitrate in [(1280, 720, 2, 6, 6000000), (1920, 1080, 4, 12, 10000000)]:
        encode = ["!", "vp8enc", "deadline=1", "lag-in-frames=0", "keyframe-max-dist=30",
                  "dropframe-threshold=0", f"threads={threads}", f"cpu-used={speed}",
                  f"target-bitrate={bitrate}"]
        for label, end in [("raw", []), ("i420", convert), ("encoded", convert + encode)]:
            yield f"{h}-{label}", command(w, h, end)
    decoder = ["filesrc", f"location={clip}", "!", "qtdemux", "!", "h264parse", "!", "openh264dec"]
    yield "1080-decode", decoder
    yield "1080-bgrx", decoder + ["!", "videoconvert", "!", "video/x-raw,format=BGRx"]


def run(graph):
    before = cpu()
    start = time.monotonic()
    subprocess.run(["gst-launch-1.0", "-q", *graph, "!", "fakesink", "sync=false"],
                   timeout=45, check=True)
    return {"wallSeconds": round(time.monotonic() - start, 5),
            "cpuSeconds": round(cpu() - before, 5)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as scratch, args.output.open("x") as target:
        clip = Path(scratch) / "test.mp4"
        sha = fixture(clip, "1920x1080", ["-c:v", "libx264", "-preset", "veryfast",
                                        "-profile:v", "baseline", "-pix_fmt", "yuv420p",
                                        "-movflags", "+faststart"], 4)
        cases = list(jobs(clip))
        timings = {name: [] for name, _ in cases}
        for order in [cases, cases[::-1], cases]:
            for name, graph in order:
                timings[name].append(run(graph))
        print(json.dumps({"frames": 120, "avcSha256": sha, "stages": timings}, indent=2), file=target)
        for name, rows in timings.items():
            print(name, statistics.median(r["cpuSeconds"] for r in rows))


if __name__ == "__main__":
    main()
