#!/bin/sh
# Accept a native or cross build. Never infer the payload architecture from the host.
set -eu
cd "$(dirname "$0")/.."
build=${1:-build/media}
out=${2:-dist}
export LC_ALL=C
if ! readelf -h "$build/bin/gcs" | grep -Eq 'Machine: +AArch64$'; then
    echo 'Expected an AArch64 executable. Refusing to label this build arm64.' >&2
    exit 1
fi
grep -Fxq 'CMAKE_BUILD_TYPE:STRING=Release' "$build/CMakeCache.txt"
grep -Fxq 'GCS_MEDIA_GSTREAMER:BOOL=ON' "$build/CMakeCache.txt"
if grep -Fxq 'GCS_MAP_MAPLIBRE:BOOL=ON' "$build/CMakeCache.txt"; then
    echo 'Native map packages require a target-qualified MapLibre runtime dependency. Use the separate native map staging procedure.' >&2
    exit 1
fi
for option in GCS_QML_PROFILING GCS_ENABLE_ASAN GCS_ENABLE_UBSAN; do
    grep -Fxq "$option:BOOL=OFF" "$build/CMakeCache.txt"
done
grep -Fxq 'set(CPACK_PACKAGE_VERSION "0.16.0-research.2")' "$build/CPackConfig.cmake"
umask 022
mkdir -p "$out"
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
root=$stage/package
DESTDIR="$root" cmake --install "$build" --prefix /usr --strip
test -x "$root/usr/bin/gcs"
test -s "$root/usr/share/icons/hicolor/scalable/apps/arkabotics-gcs.svg"
test -s "$root/usr/share/applications/arkabotics-gcs.desktop"
readelf -d "$root/usr/bin/gcs" | grep -Fq 'libgstreamer-1.0.so.0'
docs=$root/usr/share/doc/arkabotics-gcs
# Replace the x86 archive quick start with the Debian user guide.
install -m 644 USER_GUIDE.md "$docs/README.md"
install -m 644 docs/release/THIRD_PARTY.md "$docs/copyright"
mkdir "$root/DEBIAN"
install -m 644 packaging/control "$root/DEBIAN/control"
echo "Installed-Size: $(du -sk "$root/usr" | cut -f1)" >> "$root/DEBIAN/control"
(cd "$root" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums)
deb="arkabotics-gcs_$(awk '/^Version:/{print $2}' packaging/control)_arm64.deb"
dpkg-deb --root-owner-group -Zxz --build "$root" "$stage/$deb"
dpkg-deb -x "$stage/$deb" "$stage/extracted"
diff -qr "$root/usr" "$stage/extracted/usr"
test "$(dpkg-deb -f "$stage/$deb" Architecture)" = arm64
install -m 644 "$stage/$deb" "$out/$deb"
(cd "$out" && sha256sum "$deb" > "$deb.sha256")
