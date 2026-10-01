#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_dir="$project_dir/native-c17-aligned/build"
sdl_config=${SDL2_DIR:-}
sdl_static=${FLORA_STATIC_SDL2:-OFF}
if [ -z "$sdl_config" ] && command -v brew >/dev/null 2>&1; then
    flora_cellar=$(brew --cellar)
    flora_candidate="$flora_cellar/sdl2/2.32.6/lib/cmake/SDL2"
    if [ -f "$flora_candidate/sdl2-config.cmake" ]; then
        sdl_config=$flora_candidate
        sdl_static=${FLORA_STATIC_SDL2:-ON}
    fi
fi
if [ -n "$sdl_config" ]; then
    cmake -S "$project_dir/native-c17-aligned" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release \
        "-DSDL2_DIR=$sdl_config" "-DFLORA_STATIC_SDL2=$sdl_static"
else
    cmake -S "$project_dir/native-c17-aligned" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release \
        "-DFLORA_STATIC_SDL2=$sdl_static"
fi
cmake --build "$build_dir" --config Release --parallel
exec "$build_dir/bin/flora" "$@"
