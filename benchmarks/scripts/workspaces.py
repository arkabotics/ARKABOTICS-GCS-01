"""Compare M11 and M12 preview and capture. Exercise all M12 workspaces while recording."""

import argparse
import json
from pathlib import Path
import tempfile

from display import add_display, environment_for
from suite import digest, passed, shell_trial


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--baseline", type=Path, help="saved gcs_bench_ui executable from M11")
    add_display(parser)
    args = parser.parse_args()
    if args.baseline and args.display:
        parser.error("the legacy M11 executable only supports offscreen software")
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
                env = environment_for(folder, args.display)
                row = shell_trial(build, Path(folder), mode, 6, env)
                legacy = build == baseline and "platform" not in row["result"]
                if legacy:
                    # M11 asserted Software but did not emit QPA or accepted frame counts.
                    row.pop("displayMatched")
                row.update(variant="baseline" if build == baseline else "current",
                           sha256=digest(build / "benchmarks/gcs_bench_ui"))
                row["passed"] = passed(row, legacy=legacy)
                failed |= not row["passed"] or not row.get("stopWithin3s", True)
                print(json.dumps(row, separators=(",", ":")), file=target, flush=True)
                print(row["variant"], mode, row["passed"], row["result"].get("error", ""),
                      flush=True)
    if failed:
        raise SystemExit("Inspect failed trials")


if __name__ == "__main__":
    main()
