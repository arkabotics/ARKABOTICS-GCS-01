#!/bin/sh
# Run on the intended Ubuntu host. CI can supply Qt through QT_ROOT_DIR.
set -eu
cd "$(dirname "$0")/../.."
. /etc/os-release
[ "$ID" = ubuntu ] && [ "$(dpkg --print-architecture)" = amd64 ] &&
    dpkg --compare-versions "$VERSION_ID" ge 24.04 || {
    echo "This setup is for Ubuntu 24.04+ amd64 only." >&2
    exit 2
}
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build git pkg-config python3-venv \
    dpkg-dev desktop-file-utils ffmpeg libgl1-mesa-dev libegl-dev libxkbcommon-dev \
    libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev \
    gstreamer1.0-tools gstreamer1.0-plugins-base gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 \
    libxcb-render-util0 libxcb-xinput0 libxcb-xinerama0 libxcb-xkb1 libxkbcommon-x11-0 \
    libxcb-shape0 libxcb-randr0 libxcb-xfixes0 libxcb-sync1 libxcb-glx0 libx11-xcb1 \
    libsm6 libfontconfig1 fonts-dejavu-core
if [ -z "${GCS_QT_PREFIX:-${QT_ROOT_DIR:-}}" ] && [ ! -f build/Qt/6.8.2/gcc_64/lib/cmake/Qt6/Qt6Config.cmake ]; then
    python3 -m venv build/aqt
    build/aqt/bin/python -m pip install aqtinstall==3.2.1
    build/aqt/bin/aqt install-qt linux desktop 6.8.2 linux_gcc_64 -O "$PWD/build/Qt"
fi
. ./scripts/linux/kit.sh
echo "Qt prefix: $CMAKE_PREFIX_PATH"
