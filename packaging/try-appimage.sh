#!/usr/bin/env bash
# Usage: packaging/try-appimage.sh APPIMAGE
#
# Starts a program in containers of several distributions that only have what every desktop comes
# with, and checks that it draws a spectrum. Needs Docker, Xvfb and Python.

set -euo pipefail

appimage=$(realpath "$1")
chmod +x "$appimage"
work=$(mktemp -d)
trap 'kill $(jobs -p) 2>/dev/null || true; rm -rf "$work"' EXIT

debian="apt-get update -qq && apt-get install -qq -y libegl1 libfontconfig1 libgl1 \
    libgl1-mesa-dri libglib2.0-0 libx11-xcb1 fonts-dejavu-core"
fedora="dnf install -q -y dejavu-sans-fonts fontconfig glib2 libX11-xcb libglvnd-egl \
    libglvnd-glx mesa-dri-drivers"
declare -A distributions=(
    [debian:12]=$debian
    [ubuntu:20.04]=$debian
    [ubuntu:26.04]=$debian
    [rockylinux:8]=$fedora
    [fedora:latest]=$fedora
    [opensuse/tumbleweed]="zypper -q install -y Mesa-dri Mesa-libEGL1 Mesa-libGL1 dejavu-fonts \
        fontconfig glib2-tools libX11-xcb1 libstdc++6"
    [archlinux]="pacman -Syq --noconfirm fontconfig glib2 libx11 mesa ttf-dejavu"
)

# shows_spectrum SCREEN succeeds if an image of a screen has pixels in the color of a trace.
shows_spectrum() {
    python3 - "$1" <<'PYTHON'
import struct, sys

data = open(sys.argv[1], "rb").read()
header = struct.unpack(">25I", data[:100])
pixels = data[header[0] + 12 * header[19] :]
trace = sum(
    blue > 200 and 150 < green < 220 and red < 130
    for blue, green, red in zip(pixels[0::4], pixels[1::4], pixels[2::4])
)
print(f"{trace} pixels of the trace")
sys.exit(trace < 1000)
PYTHON
}

# try IMAGE COMMAND DISPLAY installs what a desktop has and gives the program some time to draw.
try() {
    local screen=$work/$3
    mkdir "$screen"
    Xvfb ":$3" -screen 0 1280x800x24 -ac -fbdir "$screen" &
    docker run --rm --name "try-$3" -e "DISPLAY=:$3" -e APPIMAGE_EXTRACT_AND_RUN=1 \
        -e LIBGL_ALWAYS_SOFTWARE=1 -v /tmp/.X11-unix:/tmp/.X11-unix -v "$appimage:/program:ro" \
        "$1" sh -c "
            ($2) >/tmp/log 2>&1 || { tail /tmp/log; exit 1; }
            touch /tmp/ready
            exec /program --simulate" &
    until docker exec "try-$3" test -e /tmp/ready 2>/dev/null; do
        kill -0 $! || return 1
        sleep 1
    done
    sleep 15
    shows_spectrum "$screen/Xvfb_screen0"
    docker kill "try-$3" >/dev/null
}

declare -A running
display=90
for image in "${!distributions[@]}"; do
    try "$image" "${distributions[$image]}" $display >"$work/${image//\//-}.log" 2>&1 &
    running[$image]=$!
    display=$((display + 1))
done

failed=0
for image in "${!running[@]}"; do
    if wait "${running[$image]}"; then
        echo "$image: works"
    else
        echo "$image: FAILED"
        failed=1
    fi
    sed 's/^/    /' "$work/${image//\//-}.log"
done
exit $failed
