"""Summarize developer-only QML and GStreamer traces. Never publish the raw files."""

from collections import Counter
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET

from long_run import check_output


def qml(path):
    root = ET.parse(path).getroot()
    events = {e.get("index"): (e.findtext("type"), e.findtext("displayname", "?"))
              for e in root.iter("event")}
    # Skip two seconds for initial engine load and video warm-up.
    start = int(root.attrib["traceStart"]) + 2_000_000_000
    counts, nanos, frequency = Counter(), Counter(), Counter()
    for item in root.iter("range"):
        if int(item.attrib["startTime"]) < start:
            continue
        kind, where = events[item.attrib["eventIndex"]]
        counts[kind] += 1
        if "duration" in item.attrib:
            nanos[kind] += int(item.attrib["duration"])
        if kind in ("Creating", "HandlingSignal", "Binding"):
            frequency[f"{kind} {where.split('/')[-1]}"] += 1
    if not counts:
        raise ValueError("no steady QML ranges")
    return {"counts": counts, "inclusiveMs": {k: round(v / 1e6, 3) for k, v in nanos.items()},
            "topLocations": dict(frequency.most_common(20)),
            "observedMs": round((int(root.attrib["traceEnd"]) - start) / 1e6, 2)}


def gst(path):
    types, pads = {}, {}
    resources = 0
    with path.open(errors="replace") as stream:
        for line in stream:
            if ":: new-element," in line:
                index = re.search(r" ix=\(uint\)(\d+)", line)[1]
                types[index] = re.search(r" type=\(string\)([^,;]+)", line)[1]
            elif ":: buffer," in line:
                index = re.search(r" element-ix=\(uint\)(\d+)", line)[1]
                size = int(re.search(r" buffer-size=\(uint\)(\d+)", line)[1])
                data = pads.setdefault(index, {"buffers": 0, "bytes": 0})
                data["buffers"] += 1
                data["bytes"] += size
            elif ":: proc-rusage," in line:
                resources += 1
    if not pads or not resources:
        raise ValueError("expected both stats and rusage traces")
    return {"processRecords": resources,
            "buffersByEmitter": [dict(data, element=types[key]) for key, data in pads.items()]}


def profile(binary, mode, root, env):
    trace = root / (mode + ".qtd")
    trial = subprocess.run(["qmlprofiler", "--include", "scenegraph,creating,binding,handlingsignal",
                            "-o", trace, binary], check=True, timeout=55,
                           env=dict(env, GCS_BENCH_CASE=mode), stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, text=True)
    lines = [line for line in trial.stdout.splitlines() if line.startswith("{")]
    if len(lines) != 1:
        raise ValueError(f"missing or ambiguous benchmark output: {trial.stdout[-500:]}")
    result = json.loads(lines[0])
    if result.get("case") != mode or "error" in result:
        raise ValueError("unexpected profile workload result")
    return dict(qml(trace), workload=result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    binary = args.build.resolve() / "benchmarks/gcs_bench_profile"
    probe = args.build.resolve() / "bin/gcs_media_probe"
    with args.output.open("x") as target, tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        env = dict(os.environ, QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
                   XDG_CONFIG_HOME=tmp, XDG_DATA_HOME=tmp, GCS_BENCH_DIR=tmp,
                   GCS_BENCH_SECONDS="8")
        results = {}
        for mode in ("off", "on", "engineering", "navigation"):
            results[mode] = profile(binary, mode, root, env)
        trace = root / "gst.log"
        output = root / "record"
        output.mkdir()
        process = subprocess.run(
            [probe, "--duration-ms", "2500", "--record-dir", output,
             "--record-format", "webm-vp8"], timeout=25, capture_output=True, check=True,
            env=dict(env, GST_TRACERS="stats;rusage", GST_DEBUG="GST_TRACER:7",
                     GST_DEBUG_NO_COLOR="1", GST_DEBUG_FILE=str(trace)))
        capture = {"result": json.loads(process.stdout)}
        check_output(output, capture)
        if not capture["verification"]["match"]:
            raise ValueError("traced output failed verification")
        results["gst"] = dict(gst(trace), verified=capture["verification"])
        print(json.dumps(results, indent=2), file=target)


if __name__ == "__main__":
    main()
