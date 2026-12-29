#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
# The modes made on X11, on an X server with a screen that isn't there (arcade_x11_test.cpp). On Linux, as root, with
# SDL 3 (SDL3_DIR), cmake, xserver-xorg-core, xserver-xorg-video-dummy, openbox, x11-xserver-utils and libxrandr-dev:
#   tests/arcade_x11/run.sh [build folder]
set -eu
here=$(cd "$(dirname "$0")" && pwd)
build=${1:-/tmp/arcade_x11}
mkdir -p "$build/refuse"
cmake -S "$here" -B "$build" -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$build" > "$build/build.log" 2>&1 || { cat "$build/build.log"; exit 1; }
# (each on an X server of its own, at the same time)
one() { # display, what it is, window manager or none
    export DISPLAY=":$1" SDL_VIDEODRIVER=x11
    log="$build/$1"
    Xorg ":$1" -config "$here/xorg.conf" -noreset -nolisten tcp -logfile "$log-xorg.log" > /dev/null 2>&1 &
    server=$!
    manager=
    for _ in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
        (unset LD_LIBRARY_PATH; xrandr) > /dev/null 2>&1 && break
        sleep 0.5
    done
    if [ "$3" = openbox ]; then
        (unset LD_LIBRARY_PATH; exec openbox) > /dev/null 2>&1 &
        manager=$!
        sleep 1
        export MANAGER=1
    fi
    result=0
    timeout 120 "$build/arcade_x11_test" > "$log.txt" 2> "$log-err.txt" || result=$?
    kill $manager $server 2> /dev/null || true
    echo "== $2 (exit $result)" >> "$log.txt"
    return $result
}
one 77 "no window manager" none & a=$!
one 78 "with openbox" openbox & b=$!
(
    LD_LIBRARY_PATH="$build/refuse"
    REAL_XRANDR=$(ldconfig -p | sed -n 's/.*libXrandr\.so\.2 .*=> //p' | head -1)
    export REFUSED=1 LD_LIBRARY_PATH REAL_XRANDR
    one 79 "with a driver that refuses each mode" openbox
) & c=$!
failed=0
for each in "$a 77" "$b 78" "$c 79"; do
    if ! wait "${each% *}"; then
        failed=1
        tail -40 "$build/${each#* }-err.txt"
    fi
    cat "$build/${each#* }.txt"
done
exit $failed
