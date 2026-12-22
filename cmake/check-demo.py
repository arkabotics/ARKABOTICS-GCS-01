"""Check the release fixtures with FFprobe, then smoke-test a trusted unpacked Linux binary."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile


def inspect(path):
    # Bound output for our short, known local fixtures. Decode every video frame.
    command = ["ffprobe", "-v", "error", "-select_streams", "v:0", "-count_frames",
               "-show_entries", "stream=codec_name,width,height,nb_read_frames:"
               "frame=best_effort_timestamp_time", "-of", "json", path]
    completed = subprocess.run(command, capture_output=True, timeout=90, check=True)
    if completed.stderr:
        raise ValueError(f"{path.name} decoder reported errors")
    data = json.loads(completed.stdout)
    stream, = data["streams"]
    pts = [float(frame["best_effort_timestamp_time"]) for frame in data["frames"]]
    if len(pts) != int(stream["nb_read_frames"]) or not pts:
        raise ValueError(f"{path.name} inconsistent frame counts")
    if any(abs(t - i / 30) > 0.0011 for i, t in enumerate(pts)):
        raise ValueError(f"{path.name} deviates from the expected 30 fps timeline")
    return {"codec": stream["codec_name"], "width": stream["width"], "height": stream["height"],
            "frames": len(pts), "lastPtsSeconds": pts[-1], "bytes": path.stat().st_size}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("demo", type=Path)
    args = parser.parse_args()
    expected = json.loads((args.demo / "recording.json").read_text())
    if (expected["phase"] != "saved" or expected["libraryNotifications"] != 1
            or expected["overdue"] or expected["cleanupFailed"] or expected["error"] != "none"
            or expected["frameLimitReached"] or abs(expected["durationMs"] - 6000) > 250
            or abs(expected["durationMs"] - expected["frames"] * 1000 / 30) > 1
            or expected["format"] != "webm-vp8"
            or (expected["width"], expected["height"]) != (1280, 720)):
        raise ValueError("Unsuccessful or incomplete capture")
    clips = {"Alpine.webm": ("vp8", 1280, 720, 360),
             "Motion.mp4": ("h264", 1920, 1080, 240),
             "Recorded.webm": ("vp8", 1280, 720, expected["frames"])}
    report = {}
    with tempfile.TemporaryDirectory() as scratch:
        env = dict(os.environ, QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
                   XDG_CONFIG_HOME=scratch, XDG_DATA_HOME=scratch)
        for name, spec in clips.items():
            path = (args.demo / name).resolve(strict=True)
            info = inspect(path)
            if tuple(info[k] for k in ("codec", "width", "height", "frames")) != spec:
                raise ValueError(f"{name} differs from the release specification")
            if name == "Recorded.webm" and info["bytes"] != expected["bytes"]:
                raise ValueError("Published bytes differ from recorder report")
            command = [args.executable.resolve(strict=True), "--fullscreen", "--media-smoke-test",
                       "--video-file", path, "--profile", "efficiency"]
            if name == "Alpine.webm":
                command.extend(["--recording", (args.demo / "flight.csv").resolve(strict=True)])
            subprocess.run(command, env=env, cwd=scratch, check=True, timeout=25)
            report[name] = dict(info, smoke="passed")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
