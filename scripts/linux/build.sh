#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
. ./scripts/linux/kit.sh
mode=${1:-debug}
case "$mode" in debug|release) ;; *) echo 'Use debug or release' >&2; exit 2;; esac
preset=linux-$mode
cmake --preset "$preset" -DGCS_QML_PROFILING="${GCS_QML_PROFILING:-OFF}"
cmake --build --preset "$preset" --parallel "${JOBS:-2}"
if [ "${2:-}" = test ]; then
    ctest --preset "$preset"
fi
