#!/bin/sh
# Validate a trusted local CPack output on a host with the runtime kit installed.
set -eu
if [ "$#" -ne 2 ]; then
    echo "Usage: sh cmake/verify-linux-package.sh ARCHIVE EXPECTED_VERSION" >&2
    exit 2
fi
archive=$(realpath "$1")
name=$(basename "$archive" .tar.gz)
case "$name" in
    "arkabotics-gcs-$2-linux-"*) ;;
    *) echo "Unexpected archive name" >&2; exit 1 ;;
esac
(cd "$(dirname "$archive")" && sha256sum -c "$(basename "$archive").sha256")
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
tar -xzf "$archive" -C "$scratch"
cd "$scratch/$name"
test -s share/applications/arkabotics-gcs.desktop
test -s share/icons/hicolor/scalable/apps/arkabotics-gcs.svg
test -s share/doc/arkabotics-gcs/README.md
test -s share/doc/arkabotics-gcs/THIRD_PARTY.md
for license in LGPL-2.1 LGPL-3 GPL-3; do
    test -s "share/doc/arkabotics-gcs/licenses/$license"
done
test "$(find bin -type f | wc -l)" -eq 1
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
export XDG_DATA_HOME="$scratch/data" XDG_CONFIG_HOME="$scratch/config"
test "$(bin/gcs --version)" = "ARKABOTICS GCS-01 $2"
bin/gcs --fullscreen --profile efficiency --media-smoke-test
