#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_dir="$project_dir/native-cpp-faithful/build"
if ! command -v cmake >/dev/null 2>&1; then
    echo 'CMake is required. On macOS: brew install cmake sdl2' >&2
    exit 1
fi
configure() {
    cmake -S "$project_dir/native-cpp-faithful" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release "$@"
}
sdl_config=${SDL2_DIR:-}
sdl_static=${FLORA_STATIC_SDL2:-OFF}
if [ -z "$sdl_config" ] && command -v brew >/dev/null 2>&1; then
    # Homebrew's opt/sdl2 may now point to sdl2-compat. Prefer an installed
    # classic SDL2 archive, without changing any global symlink or library.
    brew_cellar=$(brew --cellar 2>/dev/null || true)
    if [ -n "$brew_cellar" ]; then
        for candidate in "$brew_cellar"/sdl2/*/lib/cmake/SDL2; do
            if [ -f "$candidate/sdl2-config.cmake" ] && [ -f "$candidate/../../libSDL2.a" ]; then
                sdl_config=$candidate
                sdl_static=${FLORA_STATIC_SDL2:-ON}
            fi
        done
    fi
fi
if [ -n "$sdl_config" ]; then
    configure "-DSDL2_DIR=$sdl_config" "-DFLORA_STATIC_SDL2=$sdl_static"
else
    configure "-DFLORA_STATIC_SDL2=$sdl_static"
fi
cmake --build "$build_dir" --config Release --parallel
exec "$build_dir/bin/flora" "$@"
