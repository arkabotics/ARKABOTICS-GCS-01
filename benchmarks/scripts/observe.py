"""Bounded, external Linux sampling shared by the media and Live View workloads."""

from collections import defaultdict
import json
import os
from pathlib import Path
import resource
import statistics
import subprocess
import tempfile
import time

from device import counters, sample

TICKS = os.sysconf("SC_CLK_TCK")


def fields(path):
    return dict(line.split(":", 1) for line in path.read_text().splitlines() if ":" in line)


def snapshot(pid):
    root = Path("/proc") / str(pid)
    status = fields(root / "status")
    if "VmRSS" not in status:
        raise ProcessLookupError
    io = fields(root / "io")
    tasks = {}
    for task in (root / "task").iterdir():
        try:
            line = (task / "stat").read_text()
            name, data = line.rsplit(")", 1)
            columns = data.split()
            name = name.split("(", 1)[1]
            key = "main" if task.name == str(pid) else name
            tasks[(task.name, columns[19])] = (key, int(columns[11]) + int(columns[12]))
        except (FileNotFoundError, ProcessLookupError):
            continue
    return {
        "rssKiB": int(status["VmRSS"].split()[0]),
        "fds": len(list((root / "fd").iterdir())),
        "threads": int(status["Threads"]),
        "writeBytes": int(io["write_bytes"]),
        "readBytes": int(io["read_bytes"]),
        "mainVoluntary": int(status["voluntary_ctxt_switches"]),
        "mainPreemptions": int(status["nonvoluntary_ctxt_switches"]),
    }, tasks


def cpu():
    usage = resource.getrusage(resource.RUSAGE_CHILDREN)
    return usage.ru_utime + usage.ru_stime


def observe(command, env, timeout, period=1):
    """One child at a time. Report all failures and keep the monitoring work outside it."""
    if not 1 <= timeout <= 30000 or not 0.25 <= period <= 60:
        raise ValueError("invalid observation bounds")
    samples = []
    ticks = defaultdict(int)
    previous = {}
    # Only device runs read sysfs. Keep all sensors out of the application.
    sensors = counters() if env.get("GCS_BENCH_FULLSCREEN") == "1" else None
    next_read = 0
    before = cpu()
    started = time.monotonic()
    expired = False
    # A file avoids pipe backpressure when the child returns its final JSON.
    with tempfile.TemporaryFile() as output:
        with subprocess.Popen(command, env=env, stdout=output) as child:
            try:
                while child.poll() is None:
                    if time.monotonic() - started >= timeout:
                        expired = True
                        child.kill()
                        break
                    try:
                        child.wait(timeout=period)
                        break
                    except subprocess.TimeoutExpired:
                        pass
                    try:
                        point, tasks = snapshot(child.pid)
                    except (FileNotFoundError, ProcessLookupError):
                        break
                    for ident, (name, value) in tasks.items():
                        ticks[name] += max(0, value - previous.get(ident, 0))
                    previous = {ident: value for ident, (_, value) in tasks.items()}
                    elapsed = time.monotonic() - started
                    point["s"] = round(elapsed, 3)
                    if sensors is not None and elapsed >= next_read:
                        point["device"] = sample(sensors)
                        next_read = elapsed + 1
                    samples.append(point)
            except BaseException:
                child.kill()
                raise
        elapsed = time.monotonic() - started
        cost = cpu() - before
        output.seek(0)
        payload = output.read(1024 * 1024)
    try:
        result = json.loads(payload)
    except (ValueError, UnicodeError):
        result = {"error": "missing or malformed result"}
    # Keep neither the UUID nor any application-private path in the evidence.
    for key in ("createdUtc", "id"):
        result.get("recording", {}).pop(key, None)
    rss = [x["rssKiB"] for x in samples]
    return {
        "exit": child.returncode, "timeout": expired, "seconds": round(elapsed, 4),
        "cpuCorePct": round(100 * cost / elapsed, 3),
        "cpuSeconds": round(cost, 4),
        "rssPeakMiB": round(max(rss) / 1024, 3) if rss else None,
        "rssMedianMiB": round(statistics.median(rss) / 1024, 3) if rss else None,
        "threadSampleSeconds": {k: v / TICKS for k, v in sorted(ticks.items()) if v},
        "process": samples, "result": result,
    }
