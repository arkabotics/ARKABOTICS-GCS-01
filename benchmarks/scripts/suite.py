"""Reproduce short source, capture and interactive benchmarks without touching user media."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile

from display import add_display, check_display, environment_for
from long_run import PLAN, check_output
from measure_media import fixture
from observe import observe


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def output(command, env=None):
    return subprocess.check_output(command, text=True, env=env, timeout=20).strip()


def environment(build, env):
    probe = build / "bin/gcs_media_probe"
    cgroup = Path("/sys/fs/cgroup")
    def limit(key):
        file = cgroup / key
        return file.read_text().strip() if file.is_file() else None
    return {
        "gitBase": output(["git", "rev-parse", "HEAD"]) if Path(".git").exists() else None,
        "os": platform.freedesktop_os_release()["PRETTY_NAME"], "kernel": platform.release(),
        "arch": platform.machine(), "allowedCPUs": sorted(os.sched_getaffinity(0)),
        "model": next((line.split(":")[-1].strip() for line in Path("/proc/cpuinfo").read_text().splitlines()
                       if line.startswith("model name")), None),
        "cpuMax": limit("cpu.max"), "memoryMax": limit("memory.max"),
        "disk": output(["stat", "-f", "-c", "%T", tempfile.gettempdir()]),
        "cameras": [p.name for p in Path("/dev").glob("video*")],
        "renderNodes": [p.name for p in Path("/dev/dri").glob("renderD*")],
        "toolVersions": {cmd: output([cmd, opt]).splitlines()[0] if shutil.which(cmd) else None
                         for cmd, opt in [("c++", "--version"), ("cmake", "--version"),
                                         ("ninja", "--version"), ("ffmpeg", "-version"),
                                         ("qmlprofiler", "--version"), ("gst-launch-1.0", "--version")]},
        "python": platform.python_version(),
        "build": [line for line in (build / "CMakeCache.txt").read_text().splitlines()
                  if line.startswith(("CMAKE_BUILD_TYPE:", "CMAKE_CXX_FLAGS_RELEASE:",
                                      "GCS_MEDIA_GSTREAMER:", "GCS_QML_PROFILING:"))],
        "qtPlatform": env["QT_QPA_PLATFORM"], "qtBackend": env.get("QT_QUICK_BACKEND", "default"),
        "requestedRhi": env.get("QSG_RHI_BACKEND"),
        "capabilities": json.loads(output([probe, "--capabilities"], env)),
        "probeSha256": digest(probe), "uiSha256": digest(build / "benchmarks/gcs_bench_ui"),
        "planSha256": digest(PLAN),
    }


def make_clips(plan, directory):
    details = []
    for spec in plan["fixtures"]:
        path = directory / spec["name"]
        rate = spec["rate"]
        codec = (["-c:v", "libvpx", "-deadline", "realtime", "-b:v", "3M"]
                 if path.suffix == ".webm" else
                 ["-c:v", "libx264", "-preset", "veryfast", "-profile:v", "baseline",
                  "-pix_fmt", "yuv420p", "-movflags", "+faststart"])
        size = f"{spec['width']}x{spec['height']}"
        sha = fixture(path, size, codec, plan["fixtureSeconds"], rate)
        details.append(dict(spec, sha256=sha, bytes=path.stat().st_size))
    return details


def media(build, plan, paths, env):
    probe = build / "bin/gcs_media_probe"
    for index in range(plan["passes"]):
        # Rotate source order. Reverse mode order on the second pass.
        for path in paths[index:] + paths[:index]:
            for capture in ([True, False] if index % 2 else [False, True]):
                with tempfile.TemporaryDirectory() as scratch:
                    cmd = [probe, "--file", path, "--profile", "efficiency"]
                    if env["GCS_BENCH_FULLSCREEN"] == "1":
                        cmd.append("--fullscreen")
                    if capture:
                        cmd += ["--record-dir", scratch, "--record-format", "webm-vp8"]
                    row = observe(cmd, env, plan["fixtureSeconds"] + 30)
                    check_display(row, env)
                    row.update(workload=path.name, capture=capture, trial=index + 1)
                    if capture:
                        check_output(Path(scratch), row)
                    yield row


def stop_within_deadline(result):
    stop = result.get("stopToLibraryMs")
    return stop is not None and 0 <= stop <= 3000 and not result.get("recordingOverdue", False)


def shell_trial(build, root, mode, seconds, env):
    settings = dict(env, GCS_BENCH_DIR=str(root), GCS_BENCH_CASE=mode,
                    GCS_BENCH_SECONDS=str(seconds))
    row = observe([build / "benchmarks/gcs_bench_ui"], settings, seconds + 60, 0.5)
    check_display(row, env)
    row.update(workload=mode, requestedSeconds=seconds)
    if mode in ("capture", "navigation", "workspaces"):
        files = list(root.glob("*.webm"))
        row["publishedFiles"] = len(files)
        row["partialFiles"] = len(list(root.glob("*.partial")))
        row["stopWithin3s"] = stop_within_deadline(row["result"])
        if len(files) == 1:
            decoded = subprocess.run([
                "ffprobe", "-v", "error", "-count_frames", "-select_streams", "v:0",
                "-show_entries", "stream=nb_read_frames", "-of", "csv=p=0", files[0]],
                capture_output=True, text=True, timeout=180, check=False)
            if not decoded.returncode and not decoded.stderr and decoded.stdout.strip().isdigit():
                row["decodedFrames"] = int(decoded.stdout)
            row["fileBytes"] = files[0].stat().st_size
    return row


def shell(build, plan, paths, env):
    config = plan["shell"]
    for mode in config["order"]:
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            if mode == "library":
                # Distinct private files and identities. No links or prebuilt catalog.
                for i in range(config["libraryClips"]):
                    src = paths[i % len(paths)]
                    shutil.copyfile(src, root / f"clip-{i:02}{src.suffix}")
            yield shell_trial(build, root, mode, config["seconds"], env)


def passed(row, *, legacy=False):
    value = row["result"]
    if (row["exit"] or row["timeout"] or value.get("error", "none") != "none"
            or not row.get("displayMatched", legacy)):
        return False
    mode = row["workload"]
    if mode == "library":
        return len(value.get("pages", [])) == 10
    if value.get("textures", 0) <= 0 or value.get("delivered", 0) <= 0:
        return False
    if "capture" in row:
        if (value.get("phase") != "ended" or value.get("overdue")
                or value.get("cleanupFailed") or value.get("displayFailed")):
            return False
        if not row["capture"]:
            return True
        recording = value.get("recording", {})
        return (row.get("verification", {}).get("match", False)
                and recording.get("phase") == "saved"
                and recording.get("libraryNotifications") == 1
                and not row.get("partialFiles", True) and not recording.get("overdue", True)
                and not recording.get("cleanupFailed", True))
    if mode in ("navigation", "capture", "workspaces"):
        if mode == "workspaces" and (value.get("completedSteps") != 12 or value.get("lastPage") != 0):
            return False
        frames = row.get("decodedFrames", 0)
        # The shell fixture is a paced 30 Hz pattern. Accepted==decoded alone
        # cannot establish that the requested observation interval took place.
        if not legacy:
            seconds = row.get("requestedSeconds", 0)
            active = value.get("activeMs", 0)
            if (seconds <= 0 or active < seconds * 1000 - 100
                    or frames < 30 * seconds - 3):
                return False
        return (row.get("publishedFiles") == 1 and frames > 0
                and (legacy or value.get("acceptedFrames") == frames)
                and row.get("partialFiles") == 0 and value.get("publications") == 1)
    if mode in ("on", "engineering"):
        return value.get("diagnosticPoints", 0) >= 2
    return mode == "off" and value.get("diagnosticPoints") == 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("output", type=Path, help="new directory")
    parser.add_argument("--only", choices=("media", "shell"))
    add_display(parser)
    args = parser.parse_args()
    plan = json.loads(PLAN.read_text())
    args.output.mkdir(parents=True)
    errors = 0
    with tempfile.TemporaryDirectory() as folder:
        env = environment_for(folder, args.display)
        info = environment(args.build, env)
        info["files"] = make_clips(plan, Path(folder))
        (args.output / "environment.json").write_text(json.dumps(info, indent=2) + "\n")
        paths = [Path(folder) / item["name"] for item in info["files"]]
        for name, run in (("shell", shell), ("media", media)):
            if args.only and name != args.only:
                continue
            with (args.output / (name + ".jsonl")).open("x") as target:
                for row in run(args.build, plan, paths, env):
                    row["passed"] = passed(row)
                    errors += int(not row["passed"] or not row.get("stopWithin3s", True))
                    print(json.dumps(row, separators=(",", ":")), file=target, flush=True)
                    print(name, row["workload"], row.get("capture"), row["passed"],
                          row["seconds"], row["cpuCorePct"], flush=True)
    if errors:
        raise SystemExit(f"{errors} failed workload(s). See individual records.")


if __name__ == "__main__":
    main()
