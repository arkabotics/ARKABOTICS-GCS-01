"""Keep the desktop control and fullscreen device experiments distinct."""

import os
from pathlib import Path
import tempfile


def add_display(parser):
    parser.add_argument("--display", choices=("wayland", "eglfs", "xcb"),
                        help="request fullscreen on this Qt platform instead of offscreen software")


def environment_for(folder, display):
    env = dict(os.environ, XDG_CONFIG_HOME=folder, XDG_DATA_HOME=folder,
               QT_QPA_PLATFORM=display or "offscreen", GCS_BENCH_FULLSCREEN="1" if display else "0")
    if display:
        scratch = os.environ.get("TMPDIR")
        if not scratch or Path(scratch).resolve() != Path(tempfile.gettempdir()).resolve():
            raise ValueError("set TMPDIR to a writable scratch directory on the test volume")
        # Do not inherit a headless test override on the board.
        env.pop("QT_QUICK_BACKEND", None)
        env.pop("QMLSCENE_DEVICE", None)
    else:
        env["QT_QUICK_BACKEND"] = "software"
    return env


def check_display(row, env):
    result = row["result"]
    fullscreen = env["GCS_BENCH_FULLSCREEN"] == "1"
    # Qt reports the plugin name without options such as offscreen:configfile=...
    row["requestedPlatform"] = env["QT_QPA_PLATFORM"].partition(":")[0]
    row["displayMatched"] = (
        result.get("platform") == row["requestedPlatform"]
        and result.get("fullscreen") is fullscreen
        and result.get("renderer") in (("Software", "OpenGL", "Vulkan") if fullscreen
                                       else ("Software",)))
