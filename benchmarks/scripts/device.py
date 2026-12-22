"""Linux board inventory and an optional, disposable synchronized write screen."""

import argparse
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import time


def read(path):
    try:
        return path.read_text().strip().strip("\0")
    except (OSError, UnicodeError):
        return None


def counters(root=Path("/sys")):
    """Use only interfaces with defined units. A missing counter is not zero."""
    paths = {}
    for zone in sorted((root / "class/thermal").glob("thermal_zone[0-9]*"))[:32]:
        paths[f"{zone.name}.{read(zone / 'type') or 'unknown'}.mC"] = zone / "temp"
    for policy in sorted((root / "devices/system/cpu/cpufreq").glob("policy[0-9]*"))[:16]:
        paths[f"{policy.name}.scalingKHz"] = policy / "scaling_cur_freq"
    for card in sorted((root / "class/drm").glob("card[0-9]*")):
        busy = card / "device/gpu_busy_percent"
        if card.name[4:].isdigit() and busy.is_file():
            paths[f"{card.name}.deviceBusyPct"] = busy
    return paths


def sample(paths):
    result = {}
    for key, path in paths.items():
        try:
            value = int(read(path))
            if key.endswith("Pct") and not 0 <= value <= 100:
                value = None
        except (TypeError, ValueError):
            value = None
        result[key] = value
    return result


def inventory(directory):
    cards = Path("/sys/class/drm")
    return {
        "arch": platform.machine(), "kernel": platform.release(),
        "model": read(Path("/sys/firmware/devicetree/base/model")),
        "os": platform.freedesktop_os_release().get("PRETTY_NAME"),
        "nodes": {kind: sorted(p.name for p in Path("/dev").glob(pattern))
                  for kind, pattern in (("video", "video[0-9]*"), ("input", "input/event*"),
                                        ("render", "dri/renderD*"))},
        "drivers": {p.name: (p / "device/driver").resolve().name
                    for p in cards.glob("card*") if p.name[4:].isdigit()
                    and (p / "device/driver").is_symlink()},
        "counters": sample(counters()),
        "filesystem": subprocess.check_output(
            ["stat", "-f", "-c", "%T", directory], text=True, timeout=5).strip(),
        "freeBytes": shutil.disk_usage(directory).free,
    }


def write_screen(directory):
    """One private file, 32 one-MiB writes, fdatasync per write. No device access."""
    if shutil.disk_usage(directory).free < 2 * 1024**3:
        raise OSError("Require at least 2 GiB free on the scratch volume")
    times = []
    with tempfile.TemporaryFile(dir=directory, buffering=0) as stream:
        for _ in range(32):
            block = os.urandom(1024**2)
            start = time.monotonic_ns()
            if stream.write(block) != len(block):
                raise OSError("short write to scratch volume")
            os.fdatasync(stream.fileno())
            times.append(time.monotonic_ns() - start)
    return {"MiB": len(times), "syncWriteMs": [ns / 1e6 for ns in times],
            "MiBPerSecond": len(times) * 1e9 / sum(times)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scratch", type=Path, help="existing private directory on the test volume")
    parser.add_argument("--sync-write", action="store_true", help="write and remove 32 MiB")
    args = parser.parse_args()
    directory = args.scratch.resolve(strict=True)
    if not directory.is_dir() or directory == Path("/"):
        parser.error("select a scratch directory")
    report = inventory(directory)
    if args.sync_write:
        report["writeScreen"] = write_screen(directory)
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
