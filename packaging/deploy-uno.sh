#!/bin/sh
# Run beside the downloaded .deb and its SHA-256 sidecar on the trusted SSH client.
set -eu
cd "$(dirname "$0")"
host=${UNO_HOST:-Arka-UNOQ}
case "$host" in
    -*|*[!a-zA-Z0-9._-]*) echo 'Expected a hostname or IPv4 address in UNO_HOST' >&2; exit 1;;
esac
target="arduino@$host"
deb=netra-1-0.16.0-research.2-debian-13-arm64.deb
# Local builds retain the original Debian package filename.
if [ ! -f "$deb" ]; then
    deb=arkabotics-gcs_0.16.0~research.2-1_arm64.deb
fi
digest=$(sha256sum "$deb" | cut -d' ' -f1)
test "$(cat "$deb.sha256")" = "$digest  $deb" || { echo 'Package digest mismatch' >&2; exit 1; }

# Use a private directory under the remote user's home, never an existing release directory.
remote=$(ssh -o BatchMode=yes -o StrictHostKeyChecking=yes "$target" '
    set -eu
    . /etc/os-release
    if [ "$ID" != debian ] || [ "$VERSION_ID" != 13 ] || [ "$(dpkg --print-architecture)" != arm64 ]; then
        echo "Expected Debian 13 arm64. No installation attempted." >&2
        exit 1
    fi
    mktemp -d gcs-install.XXXXXXXX
')
printf '%s\n' "$remote" | grep -Eq '^gcs-install\.[a-zA-Z0-9]{8}$'
case "$remote" in *[!a-zA-Z0-9.-]*) exit 1;; esac
scp -o BatchMode=yes -o StrictHostKeyChecking=yes "$deb" "$target:$remote/"
# Keep the normal interactive APT confirmation and refuse dependency removals.
ssh -t -o BatchMode=yes -o StrictHostKeyChecking=yes "$target" "
    set -eu
    cd '$remote'
    echo '$digest  $deb' | sha256sum -c -
    sudo apt-get install --no-remove './$deb'
    dpkg-query -W arkabotics-gcs
    export XDG_CONFIG_HOME=\$PWD/config XDG_DATA_HOME=\$PWD/data XDG_CACHE_HOME=\$PWD/cache
    export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
    test \"\$(/usr/bin/gcs --version)\" = 'ARKABOTICS GCS-01 0.16.0-research.2'
    timeout 60 /usr/bin/gcs --media-smoke-test --fullscreen
    echo 'Offscreen startup and shutdown passed. Check the physical screen from the desktop.'
"
echo "Staging files remain in ~/$remote on the board."
