"""Measure UI publication, then compare read/demux with full VP8 decode on the same clip."""

import argparse
import json
from pathlib import Path
import tempfile

from display import add_display, environment_for
from stages import run
from suite import digest, output, passed, shell_trial


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--seconds", type=int, choices=(30, 120), default=30)
    add_display(parser)
    args = parser.parse_args()
    with args.output.open("x") as target, tempfile.TemporaryDirectory() as folder:
        env = environment_for(folder, args.display)
        root = Path(folder)
        row = shell_trial(args.build, root, "capture", args.seconds, env)
        row["requestedSeconds"] = args.seconds
        row["capturePassed"] = passed(row)
        try:
            if not row["capturePassed"]:
                raise SystemExit("Capture failed")
            clip = next(root.glob("*.webm"))
            row["sha256"] = digest(clip)
            row["stream"] = json.loads(output([
                "ffprobe", "-v", "error", "-show_entries", "stream=codec_name,width,height",
                "-of", "json", clip]))["streams"]
            base = ["filesrc", f"location={clip}", "!", "matroskademux", "!", "video/x-vp8"]
            row["reads"] = []
            for decode in (False, True, True, False, False, True):
                graph = base + (["!", "vp8dec"] if decode else [])
                row["reads"].append(dict(run(graph), decode=decode))
        finally:
            print(json.dumps(row, indent=2), file=target)
        if not row["stopWithin3s"]:
            raise SystemExit("Stop to observed notification exceeded 3 s. Check publication separately.")


if __name__ == "__main__":
    main()
