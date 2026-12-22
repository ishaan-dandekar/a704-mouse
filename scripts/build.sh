#!/usr/bin/env bash
set -euo pipefail
SWAPITECH_ROOT="$(cd -- "$(dirname -- "$0")/.." && pwd)"
SWAPITECH_FETCH_GL=false
case "$*" in
    "") ;;
    "--fetch-missing-gl") SWAPITECH_FETCH_GL=true ;;
    *) echo "Usage: bash scripts/build.sh [--fetch-missing-gl]" >&2; exit 2 ;;
esac
SWAPITECH_CMAKE_OPTIONS=()
if [[ ! -f /usr/include/GL/gl.h ]]; then
    SWAPITECH_DEP_ROOT="$SWAPITECH_ROOT/build/deps"
    if [[ ! -f "$SWAPITECH_DEP_ROOT/usr/include/GL/gl.h" ]]; then
        if [[ "$SWAPITECH_FETCH_GL" != true ]]; then
            echo "OpenGL headers missing. Install Ubuntu build dependencies, or use --fetch-missing-gl to unpack the pinned Jammy headers locally." >&2
            exit 1
        fi
        mkdir -p "$SWAPITECH_DEP_ROOT/packages"
        (
            cd "$SWAPITECH_DEP_ROOT/packages"
            apt-get download libgl-dev=1.4.0-1 libglx-dev=1.4.0-1
            printf '%s  %s\n' \
                6cda0891ca38204ab3a9a2a9279ecb99989ab100d6e48101306efce28f0759a2 libgl-dev_1.4.0-1_amd64.deb \
                98bc8061e0cc40bc553df71d84f4c653c8188ed4aabc9315aae99926948af7e4 libglx-dev_1.4.0-1_amd64.deb \
                | sha256sum --check
            dpkg-deb --extract libgl-dev_1.4.0-1_amd64.deb "$SWAPITECH_DEP_ROOT"
            dpkg-deb --extract libglx-dev_1.4.0-1_amd64.deb "$SWAPITECH_DEP_ROOT"
        )
    fi
    SWAPITECH_CMAKE_OPTIONS+=("-DOPENGL_INCLUDE_DIR=$SWAPITECH_DEP_ROOT/usr/include")
fi
cmake -S "$SWAPITECH_ROOT" -B "$SWAPITECH_ROOT/build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release "${SWAPITECH_CMAKE_OPTIONS[@]}"
cmake --build "$SWAPITECH_ROOT/build" --parallel "${SWAPITECH_BUILD_JOBS:-2}"
ctest --test-dir "$SWAPITECH_ROOT/build" --output-on-failure
