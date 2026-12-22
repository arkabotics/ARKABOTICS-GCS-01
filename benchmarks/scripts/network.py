"""Observe only the receiving application. The loopback producer runs in this process."""
import argparse
import json
from pathlib import Path
import statistics
import sys
import tempfile

from display import check_display, environment_for
from long_run import check_output
from observe import observe

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests/multimedia"))
from rtsp_fixture import Server, fixture


def measure(probe, frames, mode, width, height):
    with tempfile.TemporaryDirectory() as tmp, Server(frames, mode) as server:
        directory = Path(tmp)
        env = environment_for(tmp, None)
        seconds = 20 if mode != "cut" else 6
        command = [probe, "--rtsp", server.url, "--profile", "efficiency",
                   "--duration-ms", str(seconds * 1000)]
        if mode != "preview":
            command += ["--record-dir", tmp, "--record-ms", str((seconds - 3) * 1000),
                        "--record-format", "webm-vp8"]
        row = observe(command, env, seconds + 35, .5)
        row.update(mode=mode, connections=server.connections, requestedSeconds=seconds)
        check_display(row, env)
        result = row["result"]
        result_format = result.get("format", {})
        capture = result.get("recording", {})
        if mode != "preview":
            check_output(directory, row)
            capture.pop("id", None)
            capture.pop("createdUtc", None)
        trace = result.get("transitions", [])
        live = [e["atMs"] for e in trace if e["phase"] == "running"]
        lost = [e["atMs"] for e in trace if e["phase"] == "interrupted"]
        if lost and len(live) > 1:
            row["recoveryMs"] = live[1] - lost[0]
        points = row.pop("process")
        if points:
            row["maxThreads"] = max(x["threads"] for x in points)
            row["maxFds"] = max(x["fds"] for x in points)
            row["rssMiB"] = [round(x["rssKiB"] / 1024, 2) for x in points]
            row["medianLastMinusFirst3MiB"] = round(statistics.median(row["rssMiB"][-3:])
                                                    - statistics.median(row["rssMiB"][:3]), 2)
        row["passed"] = bool(row["displayMatched"] and not row["timeout"]
                             and result.get("durationReached") and result.get("textures")
                             and result.get("source") == "rtsp" and not result["cleanupFailed"]
                             and result_format.get("width") == width and result_format.get("height") == height
                             and result_format.get("fpsN") == 30 and result_format.get("fpsD") == 1)
        if mode == "cut":
            row["passed"] &= (row["exit"] == 1 and row.get("recoveryMs", 0) > 0
                              and capture.get("phase") == "incomplete"
                              and capture.get("error") == "source-interrupted"
                              and capture.get("libraryNotifications") == 0
                              and row["verification"].get("publishedFiles") == 0)
        else:
            row["passed"] &= (row["exit"] == 0 and server.connections == 1
                              and result.get("received", 0) >= seconds * 30 - 3)
            row["deliveredPerRequestedSecond"] = result.get("delivered", 0) / seconds
            if mode == "record":
                row["passed"] &= (row["verification"]["match"] and row["partialFiles"] == 0
                                  and capture["frames"] >= (seconds - 3) * 30 - 3
                                  and capture["libraryNotifications"] == 1)
        return row


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("probe", type=Path)
    args.add_argument("output", type=Path)
    args.add_argument("--height", type=int, choices=[720, 1080], default=720)
    options = args.parse_args()
    width = 1280 if options.height == 720 else 1920
    frames = fixture(width, options.height)
    success = True
    with options.output.open("x") as out:
        for mode in ("preview", "record", "cut"):
            row = measure(options.probe, frames, mode, width, options.height)
            print(json.dumps(row), file=out, flush=True)
            print(mode, row["passed"], row["cpuCorePct"], row["rssPeakMiB"], flush=True)
            success &= row["passed"]
    return 0 if success else 1


if __name__ == "__main__":
    sys.exit(main())
