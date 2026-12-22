#!/bin/sh
set -eu
root=$(CDPATH= cd "$(dirname "$0")/../.." && pwd)
mode=${GCS_BUILD:-debug}
case "$mode" in debug|release) ;; *) echo 'GCS_BUILD must be debug or release' >&2; exit 2;; esac
app="$root/build/linux-$mode/bin/gcs"
test -x "$app" || { echo "Run scripts/linux/build.sh $mode first." >&2; exit 1; }
exec "$app" --desktop "$@"
