#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ "$(uname -s)" != Darwin ]; then
    echo 'Flora Live requires macOS 14 or later.' >&2
    exit 1
fi
if ! command -v cmake >/dev/null 2>&1; then
    echo 'CMake is required.' >&2
    exit 1
fi
build_dir="$project_dir/native-cpp-faithful/build-live"
architecture=$(uname -m)
release_dir="$project_dir/dist/native/macos-$architecture"
sdl_config=${SDL2_DIR:-}
if [ -z "$sdl_config" ] && command -v brew >/dev/null 2>&1; then
    brew_cellar=$(brew --cellar 2>/dev/null || true)
    for candidate in "$brew_cellar"/sdl2/*/lib/cmake/SDL2; do
        if [ -f "$candidate/sdl2-config.cmake" ] && [ -f "$candidate/../../libSDL2.a" ]; then
            sdl_config=$candidate
        fi
    done
fi
configure() {
    cmake -S "$project_dir/native-cpp-faithful" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 "-DCMAKE_OSX_ARCHITECTURES=$architecture" \
        -DFLORA_BUILD_LIVE=ON -DFLORA_STATIC_SDL2=ON "$@"
}
if [ -n "$sdl_config" ]; then configure "-DSDL2_DIR=$sdl_config"; else configure; fi
cmake --build "$build_dir" --config Release --target flora_live_assets --parallel
build_app="$build_dir/bin/Flora Live.app"
release_app="$release_dir/Flora Live.app"
mkdir -p "$release_dir" "$build_dir/Flora.iconset"
"$build_app/Contents/MacOS/Flora Live" --verify
"$build_app/Contents/MacOS/Flora Live" --icon "$build_dir/Flora-icon.png"
for size in 16 32 128 256 512; do
    sips -z "$size" "$size" "$build_dir/Flora-icon.png" --out "$build_dir/Flora.iconset/icon_${size}x${size}.png" >/dev/null
    double=$((size*2))
    sips -z "$double" "$double" "$build_dir/Flora-icon.png" --out "$build_dir/Flora.iconset/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$build_dir/Flora.iconset" -o "$build_app/Contents/Resources/Flora.icns"
mkdir -p "$build_app/Contents/Resources/licenses"
cp "$project_dir/wasm/licenses/SDL2.txt" "$build_app/Contents/Resources/licenses/SDL2.txt"
cp "$project_dir/native-sdl2/vendor/stb/LICENSE" "$build_app/Contents/Resources/licenses/stb.txt"
codesign --force --sign - --timestamp=none "$build_app"
ditto "$build_app" "$release_app"
codesign --verify --strict "$release_app"
ditto -c -k --keepParent "$release_app" "$release_dir/Flora Live.zip"
printf '%s\n' "$release_app" "$release_dir/Flora Live.zip"
