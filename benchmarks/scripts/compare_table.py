"""Alternate two uninstrumented Engineering builds. Store each run, including failures."""

import argparse
import json
import os
from pathlib import Path
import tempfile

from observe import observe
from suite import digest, passed
from trace_summary import profile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--profile", action="store_true", help="use QML-enabled binaries")
    args = parser.parse_args()
    failed = False
    with args.output.open("x") as target:
        for variant in ("before", "after", "after", "before"):
            binary = getattr(args, variant).resolve()
            with tempfile.TemporaryDirectory() as folder:
                env = dict(os.environ, QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
                           XDG_CONFIG_HOME=folder, XDG_DATA_HOME=folder, GCS_BENCH_DIR=folder,
                           GCS_BENCH_CASE="engineering", GCS_BENCH_SECONDS="8")
                if args.profile:
                    data = profile(binary, "engineering", Path(folder), env)
                    result = data.pop("workload")
                    row = dict(trace=data, result=result, exit=0, timeout=False)
                else:
                    row = observe([binary], env, 45, 0.5)
                row.update(workload="engineering", variant=variant, sha256=digest(binary))
                row["passed"] = passed(row)
                failed |= not row["passed"]
                print(json.dumps(row, separators=(",", ":")), file=target, flush=True)
                print(variant, row["passed"], row.get("cpuCorePct", "profile"), flush=True)
    if failed:
        raise SystemExit("Engineering comparison incomplete. Inspect each trial.")


if __name__ == "__main__":
    main()
