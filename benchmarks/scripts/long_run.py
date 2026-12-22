"""Sustained preview plus independent recording and an optional real device run."""

import argparse
import json
from pathlib import Path
import subprocess
import tempfile

from display import add_display, check_display, environment_for
from observe import observe

PLAN = Path(__file__).resolve().parents[1] / "workloads/linux.json"


def verify(path, capture):
    cmd = ["ffprobe", "-v", "error", "-select_streams", "v:0", "-count_frames",
           "-show_entries", "stream=codec_name,width,height,nb_read_frames", "-of", "json", path]
    result = subprocess.run(cmd, capture_output=True, timeout=180, check=False)
    if result.returncode or result.stderr:
        return {"match": False, "error": "ffprobe failed or reported decode errors"}
    streams = json.loads(result.stdout)["streams"]
    if len(streams) != 1:
        return {"match": False, "error": "no unique video stream"}
    stream = streams[0]
    stream["match"] = (
        stream["codec_name"] == "vp8" and int(stream["nb_read_frames"]) == capture["frames"]
        and stream["width"] == capture["width"] and stream["height"] == capture["height"]
        and path.stat().st_size == capture["bytes"])
    return stream


def check_output(folder, row):
    files = list(folder.glob("*.webm"))
    capture = row["result"].get("recording", {})
    if len(files) == 1 and capture.get("phase") == "saved":
        row["verification"] = verify(files[0], capture)
    else:
        row["verification"] = {"match": False, "publishedFiles": len(files)}
    row["partialFiles"] = len(list(folder.glob("*.partial")))


def completed(row):
    value = row["result"]
    camera = row["workload"] == "camera"
    if (row["exit"] or row["timeout"] or not row["displayMatched"]
            or not value.get("durationReached") or value.get("error") != "none"
            or value.get("source") != ("camera" if camera else "synthetic")
            or value.get("phase") != "idle" or value.get("overdue", True)
            or value.get("cleanupFailed", True) or value.get("displayFailed", True)
            or not value.get("textures") or not value.get("delivered")):
        return False
    capture = value.get("recording", {})
    if camera:
        return True
    # The preview timer can expire well after an early writer stop. Require
    # the independent 30 Hz capture interval too, with the shell's 100 ms margin.
    seconds = row.get("plan", {}).get("recordSeconds", 0)
    return (seconds > 0 and capture.get("phase") == "saved"
            and capture.get("frames", 0) >= 30 * seconds - 3
            and capture.get("durationMs", 0) >= seconds * 1000 - 100
            and row["verification"]["match"] and row["partialFiles"] == 0
            and capture.get("libraryNotifications") == 1
            and not capture.get("overdue", True) and not capture.get("cleanupFailed", True)
            and not capture.get("frameLimitReached", True))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--camera", type=int, choices=range(256), metavar="INDEX")
    add_display(parser)
    args = parser.parse_args()
    camera = args.camera is not None
    plan = json.loads(PLAN.read_text())["camera" if camera else "extended"]
    seconds = plan["seconds"]
    with args.output.open("x") as target, tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        env = environment_for(folder, args.display)
        command = [args.probe, "--profile", "efficiency", "--duration-ms", str(seconds * 1000)]
        if args.display:
            command.append("--fullscreen")
        if camera:
            command += ["--camera", str(args.camera)]
        else:
            command += ["--record-dir", root, "--record-format", "webm-vp8",
                        "--record-ms", str(plan["recordSeconds"] * 1000)]
        row = observe(command, env, seconds + 45, plan.get("sampleSeconds", 1))
        check_display(row, env)
        row["workload"] = "camera" if camera else "extended"
        row["plan"] = plan
        if not camera:
            check_output(root, row)
        row["passed"] = completed(row)
        print(json.dumps(row, indent=2), file=target)
        if not row["passed"]:
            raise SystemExit("Workload did not pass. Inspect the retained measurements.")


if __name__ == "__main__":
    main()
