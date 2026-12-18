"""Compare M11 and M12 preview and capture. Exercise all M12 workspaces while recording."""

import argparse
import json
import os
from pathlib import Path
import tempfile

from suite import digest, passed, shell_trial


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--baseline", type=Path, help="saved gcs_bench_ui executable from M11")
    args = parser.parse_args()
    failed = False
    with tempfile.TemporaryDirectory() as tmp, args.output.open("x") as target:
        baseline = Path(tmp) / "baseline"
        if args.baseline:
            (baseline / "benchmarks").mkdir(parents=True)
            (baseline / "benchmarks/gcs_bench_ui").symlink_to(args.baseline.resolve(strict=True))
        runs = []
        for mode in ("off", "capture", "navigation"):
            order = [baseline, args.build, args.build, baseline] if args.baseline else [args.build] * 2
            runs.extend((build, mode) for build in order)
        runs.extend([(args.build, "workspaces")] * 2)
        for build, mode in runs:
            with tempfile.TemporaryDirectory() as folder:
                env = dict(os.environ, QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
                           XDG_CONFIG_HOME=folder, XDG_DATA_HOME=folder)
                row = shell_trial(build, Path(folder), mode, 6, env)
                row.update(variant="baseline" if build == baseline else "current",
                           sha256=digest(build / "benchmarks/gcs_bench_ui"))
                row["passed"] = passed(row)
                failed |= not row["passed"]
                print(json.dumps(row, separators=(",", ":")), file=target, flush=True)
                print(row["variant"], mode, row["passed"], row["result"].get("error", ""),
                      flush=True)
    if failed:
        raise SystemExit("Inspect failed trials")


if __name__ == "__main__":
    main()
