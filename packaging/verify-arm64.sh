#!/bin/sh
# Test a trusted local .deb without installing it. Optional second argument is
# a wrapper executable providing a matching ARM64 sysroot and emulator.
set -eu
archive=$(realpath "$1")
runner=${2:-}
export LC_ALL=C.UTF-8
(cd "$(dirname "$archive")" && sha256sum -c "$(basename "$archive").sha256")
test "$(dpkg-deb -f "$archive" Architecture)" = arm64
test "$(dpkg-deb -f "$archive" Package)" = arkabotics-gcs
test "$(dpkg-deb -f "$archive" Version)" = '0.15.0~research.1-1'
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
dpkg-deb -R "$archive" "$work"
(cd "$work" && md5sum -c DEBIAN/md5sums)
desktop="$work/usr/share/applications/arkabotics-gcs.desktop"
desktop-file-validate "$desktop"
grep -Fxq 'Exec=gcs --fullscreen' "$desktop"
grep -Fxq 'Icon=arkabotics-gcs' "$desktop"
test -s "$work/usr/share/icons/hicolor/scalable/apps/arkabotics-gcs.svg"
app="$work/usr/bin/gcs"
test -x "$app"
readelf -h "$app" | grep -Eq 'Machine: +AArch64$'
export XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data" XDG_CACHE_HOME="$work/cache"
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
run() {
    if [ -n "$runner" ]; then
        timeout 60 "$runner" "$app" "$@"
    else
        timeout 60 "$app" "$@"
    fi
}
test "$(run --version)" = 'ARKABOTICS GCS-01 0.15.0-research.1'
run --fullscreen --media-smoke-test
# Require an application error. Timing out or crashing is not a rejection.
status=0
run --fullscreen --media-smoke-test --video-file "$work/missing.webm" || status=$?
test "$status" -eq 1
echo 'Package checks passed. Physical display and installation checks are separate.'
