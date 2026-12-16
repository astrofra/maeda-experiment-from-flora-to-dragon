#!/bin/sh
set -eu
FLORA_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
FLORA_BUILD=build
FLORA_DRAGON=OFF
if [ "${1:-}" = --dragon ]; then
    FLORA_BUILD=build-dragon
    FLORA_DRAGON=ON
    shift
fi
if [ "$#" -ne 0 ]; then
    printf 'Usage: build-wasm.sh [--dragon]\n' >&2
    exit 2
fi
FLORA_EMSDK=${FLORA_EMSDK:-"$FLORA_ROOT/wasm/build-tools/emsdk"}
if ! command -v emcc >/dev/null 2>&1 || ! emcc --version | head -1 | grep -q ' 4.0.23 '; then
    if [ ! -f "$FLORA_EMSDK/emsdk_env.sh" ]; then
        mkdir -p "$(dirname -- "$FLORA_EMSDK")"
        git clone --depth 1 --branch 4.0.23 https://github.com/emscripten-core/emsdk.git "$FLORA_EMSDK"
    fi
    if [ ! -f "$FLORA_EMSDK/.emscripten" ]; then
        "$FLORA_EMSDK/emsdk" install 4.0.23
        "$FLORA_EMSDK/emsdk" activate 4.0.23
    fi
    # emsdk_env.sh supports POSIX shells but refers to optional unset variables.
    set +u
    . "$FLORA_EMSDK/emsdk_env.sh" >/dev/null
    set -u
fi
if ! emcc --version | head -1 | grep -q ' 4.0.23 '; then
    printf 'This package uses Emscripten 4.0.23. Activate that version in FLORA_EMSDK.\n' >&2
    exit 1
fi
emcc --version
emcmake cmake -S "$FLORA_ROOT/wasm" -B "$FLORA_ROOT/wasm/$FLORA_BUILD" \
    -DCMAKE_BUILD_TYPE=Release -DFLORA_DRAGON="$FLORA_DRAGON"
cmake --build "$FLORA_ROOT/wasm/$FLORA_BUILD" --parallel
python3 "$FLORA_ROOT/wasm/package.py" "$FLORA_BUILD"
