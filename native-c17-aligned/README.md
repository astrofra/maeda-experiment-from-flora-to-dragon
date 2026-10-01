# C17 with the original native C++ module boundaries

This is a new C17 translation of `../native-sdl2`, preserving its file boundaries
and responsibilities for a controlled language comparison. The independent
Java-derived C port remains under `../native-c17`. Artwork and reconstructed
logic are by John Maeda; this is an adaptation, not recovered original source.

```sh
./run-c17-aligned.sh
./run-c17-aligned.sh --scale 2
./run-c17-aligned.sh --date 2026-10-01 --frames 120 --snapshot /tmp/flora-aligned.ppm
```

Run these commands at the repository root. The launcher also works by absolute
path from another directory. It needs CMake 3.24+, a C17 compiler, and classic
SDL **2.32.6**, matching the current native C++ installation. On this Mac it
selects the installed static SDL archive. `SDL2_DIR` and `FLORA_STATIC_SDL2`
override package selection and linkage. Other versions are rejected at configure
time; a shared build requires the matching SDL runtime.

The executable is `build/bin/flora`, with the 22 unchanged GIF files in
`build/bin/assets/ims`. Keep that assets directory alongside the binary when
relocating it. All application and decoder units compile as C17, without a C++
artwork library or JVM.

Move or drag the mouse to resize the flower, release any button to change its
shape, and close the window or press Escape to quit. Local month/day update
automatically. Logical dimensions are 400 × 400 with aspect-preserving resizing.

## Source correspondence

| Original C++ | New C17 | Responsibility |
| --- | --- | --- |
| `src/flora.hpp` | `src/flora.h` | Data/API for dates, tweens, frames, paths, calendar and fixtures |
| `src/flora.cpp` | `src/flora.c` | All those implementations, including easing and rasterization |
| `src/assets.hpp` | `src/assets.h` | Sprites and module-owned media collection |
| `src/assets.cpp` | `src/assets.c` | Lazy external GIF loading and media lifetime |
| `src/main.cpp` | `src/main.c` | Command line, SDL resources, event handler, loop and smoke test |
| `src/stb_image.cpp` | `src/stb_image.c` | Third-party decoder implementation |

There are four compilation units, as in the C++ version. Classes become plain
records and functions with explicit state pointers. The module boundaries,
ownership relationships, scan conversion and timing policy stay the same.
`Calendar` owns its framebuffer; each petal owns a temporary `Path`; `assets.c`
owns the shared images. Constructors/destructors, vectors, exceptions and streams
become initialization/cleanup functions, allocated buffers, checked results and
`FILE*`. Records owning buffers must not be shallow-copied.

The loop retains the C++ `SDL_Delay(5)` after each rendered frame, including
minimized windows, and samples elapsed monotonic time. It does not promise 200 Hz.
Input focus loss clears the pressed flag. No additional fixed-step scheduler is
introduced. Morph interruption retains the last sampled interpolation state.

## Build and deterministic comparison

```sh
cmake -S native-c17-aligned -B native-c17-aligned/build -DCMAKE_BUILD_TYPE=Release \
  -DSDL2_DIR=/path/to/SDL2/lib/cmake/SDL2 -DFLORA_STATIC_SDL2=ON
cmake --build native-c17-aligned/build --config Release --parallel
ctest --test-dir native-c17-aligned/build -C Release --output-on-failure
native-c17-aligned/build/bin/flora --smoke-test
mkdir -p native-c17-aligned/build/fixtures
native-c17-aligned/build/bin/flora --fixtures tools/scenarios.txt native-c17-aligned/build/fixtures
```

CLI options match C++ (`--scale`, `--date`, `--frames`, `--snapshot`, `--fixtures`,
`--smoke-test`, `--help`), with one diagnostic addition: `--version` reports SDL
headers/runtime. Fixtures emit PPM and geometry files in the existing output
directory. The parser retains the C++ date-field ranges and 100-release limit;
it is a test-input format, not the interactive calendar-date parser.

See the [research log](../documentation/c17-aligned-port.md) for the source
boundary, exact mapping, validation results and limitations. Only macOS arm64
has been tested; Linux and Windows are not yet validated.

## Differential validation

```sh
python3 tools/validate-c17-aligned.py --save-references
```

Requires a C++11 compiler, JDK 21+, Python 3 and Pillow in addition to the C
build dependencies. The C++ compiler is needed only for this comparison. The
validator builds unchanged `native-sdl2` sources in a separate oracle directory,
rebuilds the Java reference, checks the four C source boundaries, and runs the
same 119-frame scenario suite used for the independent C experiment. It reuses
scenario generation and the Java image-difference metric, not the first C model.

All 119 C/C++ PPM images and polygon/color traces are byte-identical on the tested
host. The 1,206 interpolation samples have identical binary32 float bits and
integer values across C, C++ and Java. Decoded media match all three versions.
Java raster coverage differs by at most 0.635625% of pixels, near contours, just
as in the original C++ renderer. See [the report](../evidence/c17-aligned-comparison.json).

Generated frames/traces are under `build/validation/`; the independent C++ oracle
is under `build/cpp-oracle/`. `--save-references` refreshes the three preserved
C captures in `reference/c17-aligned/`. It does not overwrite other ports' images.

For AddressSanitizer and UndefinedBehaviorSanitizer (Clang/GCC):

```sh
cmake -S native-c17-aligned -B native-c17-aligned/build-sanitize \
  -DCMAKE_BUILD_TYPE=Debug -DSDL2_DIR=/path/to/SDL2/lib/cmake/SDL2 \
  -DFLORA_STATIC_SDL2=ON -DFLORA_SANITIZE=ON
cmake --build native-c17-aligned/build-sanitize --parallel
python3 tools/validate-c17-aligned.py --build-dir native-c17-aligned/build-sanitize \
  --report evidence/c17-aligned-sanitizers.json
```

The full release and sanitizer suites passed on macOS arm64, as did the
instrumented live Cocoa smoke test. Their image and numeric results agree.
