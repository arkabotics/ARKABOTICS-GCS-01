"""Short Linux software-path samples. Run separately from compilation and other workloads."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import resource
import statistics
import subprocess
import tempfile
import time


def fixture(path, size, codec, seconds, rate=30):
    subprocess.run(
        ["ffmpeg", "-nostdin", "-v", "error", "-f", "lavfi",
         "-i", f"testsrc2=size={size}:rate={rate}:duration={seconds}",
         "-an", "-threads", "2", *codec, str(path)],
        check=True, timeout=300,
    )
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def cpu_seconds():
    usage = resource.getrusage(resource.RUSAGE_CHILDREN)
    return usage.ru_utime + usage.ru_stime


def sample(command, seconds, env):
    rss = []
    before = cpu_seconds()
    start = time.monotonic()
    with subprocess.Popen(command, env=env, stdout=subprocess.PIPE, text=True) as process:
        status = Path(f"/proc/{process.pid}/status")
        try:
            while process.poll() is None:
                elapsed = time.monotonic() - start
                if elapsed > seconds + 12:
                    raise TimeoutError("media harness did not exit")
                if elapsed >= 1:
                    try:
                        lines = status.read_text().splitlines()
                    except (ProcessLookupError, FileNotFoundError):
                        break
                    for line in lines:
                        if line.startswith("VmRSS:"):
                            rss.append(int(line.split()[1]) / 1024)
                try:
                    process.wait(timeout=0.25)
                except subprocess.TimeoutExpired:
                    pass
            output, _ = process.communicate(timeout=2)
        except BaseException:
            process.kill()
            process.wait()
            raise
    wall = time.monotonic() - start
    cpu = cpu_seconds() - before
    if not output or not rss:
        raise RuntimeError(f"Harness failed or too few memory samples: {output}")
    result = json.loads(output)
    result.update(exitCode=process.returncode, wallSeconds=round(wall, 3), cpuOneCorePercent=round(cpu * 100 / wall, 2),
                  rssMedianMiB=round(statistics.median(rss), 2), rssMaxSampleMiB=round(max(rss), 2),
                  rssSamples=len(rss))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("--seconds", type=int, default=10)
    parser.add_argument("--compare-recording", action="store_true",
                        help="Also transcode each input and include validation in process cost")
    args = parser.parse_args()
    if not 5 <= args.seconds <= 60:
        parser.error("Choose 5 to 60 seconds for this short diagnostic")
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        env = dict(os.environ, QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
                   XDG_CONFIG_HOME=directory)
        print(subprocess.check_output([args.probe, "--capabilities"], env=env, text=True).strip())
        jobs = [("live", ["--duration-ms", str(args.seconds * 1000)], None)]
        for name, size, codec in [
            ("vp8.webm", "1280x720", ["-c:v", "libvpx", "-deadline", "realtime", "-b:v", "3M"]),
            ("h264.mp4", "1920x1080", ["-c:v", "libx264", "-preset", "veryfast", "-profile:v",
                                     "baseline", "-pix_fmt", "yuv420p", "-movflags", "+faststart"]),
        ]:
            path = root / name
            digest = fixture(path, size, codec, args.seconds)
            jobs.append((name, ["--file", str(path)], digest))
        clips = root / "recordings"
        clips.mkdir()
        modes = [("preview", [])]
        if args.compare_recording:
            modes.append(("concurrent", ["--record-dir", str(clips), "--record-format", "webm-vp8"]))
        failures = 0
        for name, options, digest in jobs:
            for mode, capture in modes:
                command = [args.probe, "--profile", "efficiency", *options, *capture]
                result = sample(command, args.seconds, env)
                failures += int(result["exitCode"] != 0)
                row = dict(result, workload=name, mode=mode, sha256=digest)
                print(json.dumps(row, sort_keys=True), flush=True)


        if failures:
            raise SystemExit(f"{failures} harness run(s) failed. Inspect error fields in the JSON.")


if __name__ == "__main__":
    main()
