#!/usr/bin/env bash
# Run on the workstation that already trusts the board. No installation or board-side files.
set -eu
umask 077
cd "${1:-$HOME/Projects/Arkabotics-GCS-01}"
test -f AGENTS.md && test -f CMakeLists.txt && test -z "$(git rev-parse --show-prefix)" ||
    { echo "Expected the project root" >&2; exit 1; }
case "$(git remote get-url origin | tr '[:upper:]' '[:lower:]')" in
    https://github.com/arkabotics/arkabotics-gcs-01|https://github.com/arkabotics/arkabotics-gcs-01.git|git@github.com:arkabotics/arkabotics-gcs-01.git|git@github.com:arkabotics/arkabotics-gcs-01) ;;
    *) echo "Unexpected origin. Check the repository before continuing." >&2; exit 1 ;;
esac
branch=$(git symbolic-ref --short -q HEAD || echo detached)
start=$(git rev-parse HEAD)
changes=$(git status --porcelain --untracked-files=all)
sync="Fetch unavailable. Remote status unverified."
if GIT_TERMINAL_PROMPT=0 git fetch --no-tags origin main; then
    remote=$(git rev-parse FETCH_HEAD)
    sync="Fetched main $remote. Local branch left untouched."
    if [[ "$start" == "$remote" ]]; then
        sync="Already at GitHub main $remote."
    elif [[ "$branch" == main && -z "$changes" ]] && git merge-base --is-ancestor HEAD "$remote"; then
        git merge --ff-only "$remote"
        sync="Fast-forwarded clean main to $remote."
    fi
fi
echo "$sync"
mkdir -p docs/hardware
tmp=$(mktemp docs/hardware/.discovery.XXXXXXXX)
trap 'rm -f -- "$tmp"' EXIT
{
    echo '# UNO Q hardware discovery'
    echo
    echo "Workstation branch $branch at $start before fetch. $sync"
    echo "Workstation HEAD $(git rev-parse HEAD). Initial changed or untracked paths $(printf '%s\n' "$changes" | awk 'NF{n++} END{print n+0}')."
    echo
    echo 'Output from arduino@Arka-UNOQ over SSH. Missing tools, permissions and cached plugin inventories may limit detection. No acceleration or deployment claim.'
    echo
    echo '~~~text'
    ssh -T -o BatchMode=yes -o StrictHostKeyChecking=yes -o UpdateHostKeys=no -o ConnectTimeout=10 arduino@Arka-UNOQ 'LC_ALL=C bash -s' <<'BOARD'
set -u
section() { printf '\n--- %s ---\n' "$1"; }
run() {
    printf '$ %s\n' "$*"
    if command -v "$1" >/dev/null; then
        timeout 12 "$@" 2>&1 || echo "Unavailable or failed (exit $?)"
    else
        echo 'Not on PATH'
    fi
}
values() {
    local path
    for path in "$@"; do
        [[ -r "$path" ]] || continue
        printf '%s ' "$path"
        tr '\000' ' ' < "$path" | head -c 512
        printf '\n'
    done
}
section 'Board, OS and CPU'
date -u
values /sys/firmware/devicetree/base/{model,compatible} /etc/debian_version
grep -E '^(PRETTY_NAME|VERSION_ID|VERSION_CODENAME)=' /etc/os-release
uname -srm
run dpkg --print-architecture
run getconf LONG_BIT
run lscpu
values /sys/devices/system/cpu/cpufreq/policy*/{cpuinfo_max_freq,scaling_cur_freq,scaling_governor}
section 'RAM, swap and storage'
grep -E '^(MemTotal|MemAvailable|SwapTotal|SwapFree):' /proc/meminfo
run free -h
run swapon --show=TYPE,SIZE,USED,PRIO
run lsblk -o NAME,TYPE,SIZE,FSTYPE,RO,RM
run df -hT / "$HOME" /tmp
run df -hT -l -x tmpfs -x devtmpfs
section 'Compiler and dependency inventory'
for tool in c++ gcc clang++ cmake ninja pkg-config qmake6 gst-inspect-1.0; do
    run "$tool" --version
done
run python3 --version
run ffmpeg -version
run qtpaths6 --qt-version
for pkg in Qt6Core Qt6Quick Qt6Concurrent Qt6Sql Qt6Test Qt6QuickTest gstreamer-1.0 gstreamer-app-1.0 gstreamer-video-1.0; do
    minimum=6.8
    [[ "$pkg" == gstreamer* ]] && minimum=1.22
    if version=$(pkg-config --modversion "$pkg" 2>/dev/null); then
        if pkg-config --atleast-version="$minimum" "$pkg"; then verdict=meets; else verdict=below; fi
        echo "$pkg $version ($verdict $minimum)"
    else
        echo "$pkg not detected by pkg-config (need $minimum)"
    fi
done
run dpkg-query -W -f='${binary:Package} ${Version} ${db:Status-Abbrev}\n' 'qt6-*' 'libqt6*' 'qml6-module-*' '*gstreamer*' '*mesa*' 'libegl*' 'libgles*' 'libdrm*' '*vulkan*' '*openh264*' 'libinput*'
section 'Graphics, display and sessions'
values /sys/class/drm/card*-*/{status,modes} /sys/class/graphics/fb*/{name,virtual_size} /sys/class/kgsl/kgsl-*/gpu_model
for node in /sys/class/drm/card*/device/driver /sys/class/drm/render*/device/driver; do
    [[ -L "$node" ]] && echo "$node $(readlink -f "$node")"
done
ls -l /dev/dri /dev/fb* /dev/kgsl* 2>&1
grep -Ei '^(msm|drm|gpu|kgsl|qcom|venus|v4l2|videodev)' /proc/modules
echo "SSH session type ${XDG_SESSION_TYPE:-unset}, DISPLAY ${DISPLAY:-unset}, WAYLAND_DISPLAY ${WAYLAND_DISPLAY:-unset}"
if command -v loginctl >/dev/null; then
    for id in $(timeout 5 loginctl list-sessions --no-legend | awk '{print $1}'); do
        run loginctl show-session "$id" -p Type -p Seat -p Active -p State -p Remote -p Display
    done
fi
if [[ -n ${DISPLAY:-} ]]; then run glxinfo -B; run xrandr --current; fi
run vulkaninfo --summary | grep -vi uuid
grep -Ei '^N: Name=.*(touch|digitizer)' /proc/bus/input/devices || echo 'No named touch device detected'
section 'Video devices and codec candidates'
values /sys/class/video4linux/video*/name
run v4l2-ctl --list-devices
for node in /dev/video[0-9]*; do
    [[ -c "$node" ]] || continue
    run v4l2-ctl -d "$node" --list-formats-ext
    run v4l2-ctl -d "$node" --list-formats-out
done
if command -v gst-inspect-1.0 >/dev/null; then
    # Query existing registry only. Do not start a stream or rebuild plugin caches.
    registry=$(timeout 15 gst-inspect-1.0 --gst-disable-registry-update 2>&1) || echo 'Registry query failed'
    printf '%s\n' "$registry" | grep -Ei 'decoder|v4l2.*dec|: .*h26[45].*dec|Total count' || echo 'No decoder inventory returned'
    for item in appsink videoconvert videotestsrc fdsrc matroskademux vp8dec qtdemux h264parse openh264dec v4l2src appsrc vp8enc webmmux fdsink; do
        if grep -q ": $item:" <<< "$registry"; then echo "$item listed"; else echo "$item unconfirmed"; fi
    done
fi
section 'Temperature sensors, raw readings in millidegrees C where standard'
values /sys/class/thermal/thermal_zone*/{type,temp} /sys/class/hwmon/hwmon*/{name,temp*_label,temp*_input}
echo 'End of discovery'
BOARD
    echo '~~~'
} > "$tmp"
out="docs/hardware/UNO-Q-$(date -u +%Y%m%dT%H%M%SZ)-$$.md"
mv -n "$tmp" "$out"
echo "Review and share $out"
