"""Package a trusted, locally built x86-64 Release. Bundle Qt, use Ubuntu's GStreamer."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = "0.16.0-research.1"
NAME = "arkabotics-gcs-" + VERSION + "-ubuntu-24.04-amd64"


def put(src, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dest)
    dest.chmod(0o755 if os.access(src, os.X_OK) else 0o644)


def query(name):
    prefix = os.environ.get("GCS_QT_PREFIX") or os.environ.get("QT_ROOT_DIR")
    if not prefix and (ROOT / "build/Qt/6.8.2/gcc_64").is_dir():
        prefix = ROOT / "build/Qt/6.8.2/gcc_64"
    tool = Path(prefix) / "bin/qtpaths" if prefix else shutil.which("qtpaths6") or "qtpaths"
    return Path(subprocess.check_output([tool, "--query", name], text=True).strip())


def bundle(app, exe):
    put(exe, app / "bin/gcs")
    subprocess.run(["strip", "--strip-unneeded", app / "bin/gcs"], check=True)
    (app / "bin/qt.conf").write_text("[Paths]\nPrefix=..\nPlugins=plugins\nQmlImports=qml\n")
    launcher = app / "arkabotics-gcs"
    launcher.write_text("""#!/bin/sh
set -eu
root=$(dirname "$(readlink -f "$0")")
unset QML_IMPORT_PATH QML2_IMPORT_PATH QT_PLUGIN_PATH QT_QPA_PLATFORM_PLUGIN_PATH
export LD_LIBRARY_PATH="$root/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$root/bin/gcs" "$@"
""")
    launcher.chmod(0o755)
    qml = query("QT_INSTALL_QML")
    plugins = Path(os.environ.get("GCS_QT_PLUGINS", query("QT_INSTALL_PLUGINS")))
    for module in ("QtQml", "QtQml/Models", "QtQml/WorkerScript", "QtQuick",
                   "QtQuick/Window", "QtQuick/Layouts", "QtQuick/Shapes", "QtQuick/Templates",
                   "QtQuick/Controls", "QtQuick/Controls/impl", "QtQuick/Controls/Basic",
                   "QtQuick/Controls/Basic/impl"):
        for src in (qml / module).iterdir():
            if src.is_file() and (src.name == "qmldir" or src.suffix in (".so", ".qml", ".js")):
                put(src, app / "qml" / module / src.name)
    for plugin in ("platforms/libqxcb.so", "platforms/libqoffscreen.so",
                   "sqldrivers/libqsqlite.so", "xcbglintegrations/libqxcb-glx-integration.so",
                   "xcbglintegrations/libqxcb-egl-integration.so"):
        put(plugins / plugin, app / "plugins" / plugin)
    # Resolve the complete Qt and matching ICU closure, including dynamically loaded imports.
    env = dict(os.environ, LD_LIBRARY_PATH=str(query("QT_INSTALL_LIBS")))
    for binary in [exe, *app.rglob("*.so")]:
        report = subprocess.check_output(["ldd", binary], text=True, env=env)
        if "not found" in report:
            raise RuntimeError(report)
        for name, path in re.findall(r'(lib(?:Qt6|icu)\S+) => (\S+) ', report):
            dest = app / "lib" / name
            if not dest.exists():
                put(path, dest)
    for name in ("USER_GUIDE.md", "DESKTOP_DEVELOPMENT_GUIDE.md", "PLATFORM_COMPATIBILITY.md"):
        put(ROOT / name, app / name)
    put(ROOT / "packaging/DESKTOP-NOTICES.md", app / "NOTICES.md")
    put(ROOT / "packaging/ubuntu.control", app / "ubuntu.control")
    for src in (ROOT / "docs/release/licenses").iterdir():
        put(src, app / "licenses" / src.name)
    for component in ("libicu76", "libqt6core6t64", "libqt6qml6", "qt6-base-dev", "qt6-declarative-dev"):
        notice = Path("/usr/share/doc") / component / "copyright"
        if notice.exists():
            put(notice, app / "licenses" / component)
    for name in ("LICENSES", "Licenses"):
        notices = query("QT_INSTALL_PREFIX") / name
        if notices.is_dir():
            shutil.copytree(notices, app / "licenses/qt", dirs_exist_ok=True)


def verify(app):
    # Do not let a build kit on PATH mask absent plugins or missing private libraries.
    env = dict(PATH="/usr/bin:/bin", HOME=str(app.parent), QT_QPA_PLATFORM="offscreen",
               QT_QUICK_BACKEND="software", LANG="C.UTF-8")
    exe = app / "arkabotics-gcs"
    version = subprocess.check_output([exe, "--version"], text=True, env=env, timeout=30)
    if version.strip() != "ARKABOTICS GCS-01 " + VERSION:
        raise RuntimeError("Wrong application version")
    subprocess.run([exe, "--media-smoke-test", "--preview", "800x480"], env=env,
                   check=True, timeout=35)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build/linux-release")
    parser.add_argument("--out", type=Path, default=ROOT / "dist/desktop")
    args = parser.parse_args()
    exe = args.build / "bin/gcs"
    cache = (args.build / "CMakeCache.txt").read_text().splitlines()
    if "GCS_MAP_MAPLIBRE:BOOL=ON" in cache:
        raise SystemExit("Use the separate native map archive for a map-enabled build")
    required = {"CMAKE_BUILD_TYPE:STRING=Release", "GCS_MEDIA_GSTREAMER:BOOL=ON",
                "GCS_QML_PROFILING:BOOL=OFF", "GCS_ENABLE_ASAN:BOOL=OFF", "GCS_ENABLE_UBSAN:BOOL=OFF"}
    with exe.open("rb") as stream:
        header = stream.read(20)
    if required.difference(cache) or header[:6] != b'\x7fELF\x02\x01' or header[18:20] != b'\x3e\x00':
        raise SystemExit("Expected an x86-64 media Release build without instrumentation")
    os.umask(0o022)
    args.out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        root = tmp / "root"
        app = root / "opt/arkabotics-gcs"
        bundle(app, exe)
        put(ROOT / "src/app/arkabotics-gcs.svg", app / "arkabotics-gcs.svg")
        archive = tmp / (NAME + ".tar.gz")
        with tarfile.open(archive, "w:gz") as tar:
            tar.add(app, arcname=NAME)
        with tarfile.open(archive) as tar:
            tar.extractall(tmp, filter="data")
        verify(tmp / NAME)
        put(ROOT / "src/app/arkabotics-gcs.svg",
            root / "usr/share/icons/hicolor/scalable/apps/arkabotics-gcs.svg")
        desktop = root / "usr/share/applications/arkabotics-gcs.desktop"
        desktop.parent.mkdir(parents=True)
        desktop.write_text((ROOT / "src/app/arkabotics-gcs.desktop").read_text()
                           .replace("Open fullscreen Live View", "Open Live View")
                           .replace("gcs --fullscreen", "arkabotics-gcs")
                           .replace("TryExec=gcs", "TryExec=arkabotics-gcs"))
        subprocess.run(["desktop-file-validate", desktop], check=True)
        (root / "usr/bin").mkdir()
        (root / "usr/bin/arkabotics-gcs").symlink_to("../../opt/arkabotics-gcs/arkabotics-gcs")
        put(ROOT / "packaging/ubuntu.control", root / "DEBIAN/control")
        put(app / "NOTICES.md", root / "usr/share/doc/arkabotics-gcs/copyright")
        deb = tmp / (NAME + ".deb")
        subprocess.run(["dpkg-deb", "--root-owner-group", "-Zxz", "--build", root, deb], check=True)
        subprocess.run(["dpkg-deb", "-x", deb, tmp / "installed"], check=True)
        verify(tmp / "installed/opt/arkabotics-gcs")
        for artifact in (archive, deb):
            put(artifact, args.out / artifact.name)
            with artifact.open("rb") as stream:
                digest = hashlib.file_digest(stream, "sha256").hexdigest()
            (args.out / (artifact.name + ".sha256")).write_text(f"{digest}  {artifact.name}\n")


if __name__ == "__main__":
    main()
