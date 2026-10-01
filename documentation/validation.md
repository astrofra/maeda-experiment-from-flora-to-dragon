# Validation — 2026-10-01

## Tested environment

- macOS 14.1 (23B2073), arm64.
- AppleClang 15.0.0; CMake 3.31.3.
- Every native compilation unit, including STB, builds with `-std=c++11`.
- Application/model code uses `-ffp-contract=off` to preserve Java float steps.
- Final native build: classic SDL2 2.32.6 linked statically.
- Java reference: OpenJDK 25.0.2, `javac --release 21`.
- Python 3 with Pillow 12.1.0 for media inspection and comparison only.

## Completed checks

| Check | Result |
| --- | --- |
| Original archive hashes | All 29 files match `archive/manifest.jsonl` |
| Java class graph | Six classes; no missing application references |
| Media inventory | All 22 GIFs decode; single frame, no transparent index |
| External runtime assets | Both ports ship 22 GIF files, byte-identical to the originals |
| STB vs Java ImageIO | Exact decoded pixel match for all 22 assets in an atlas |
| Model/geometry | Exact ordered vertices and fill colors in 18 scenarios |
| Rasterization | 0.04875–0.635625% of pixels differ; all near Java contours |
| Native GUI smoke | Real Cocoa window, 450 frames, input, resize, minimize/restore, quit |
| SDL dummy test | Same event queue with assertions for motion, release, focus loss and shutdown |
| Invalid date | `2026-02-29` rejected before creating a window |
| Sanitizers | AddressSanitizer and UndefinedBehaviorSanitizer: external-asset fixtures and CTest pass |
| Java GUI | Opens, animates and closes; resources load beside the JAR |
| Working-directory independence | Both root launchers run from `/tmp` |
| Relocation | Executable/JAR plus assets run from a directory with spaces and Unicode, with an unrelated working directory |
| Missing/invalid media | Both versions fail with the affected GIF filename; no embedded fallback |
| Shell syntax | `sh -n` passes for all three shell scripts |

The GUI smoke injects SDL events into the application's regular event queue.
It exercises the implemented handlers but is not a manual mouse/trackpad test.
Reference PNGs have been visually inspected; they are logical frame captures,
not historical screenshots or screen grabs of the desktop window.

The user's later asset-layout preference supersedes the initial embedded-media
build. Both versions now ship original GIFs as external files in `assets/ims/`.
`tools/validate.py` checks byte identity, relocation and missing/corrupt media,
as well as the existing visual comparisons. Move that folder with the executable
or JAR; a lone binary/JAR is no longer a complete application.

## Comparisons and adaptations

`tools/scenarios.txt` drives both engines with the same clock, mouse coordinates,
button releases, and month/day. There is no randomness in the artwork. Scenarios
cover all eight forms, wraparound, scale changes, an in-progress morph,
interruption and two releases before the next frame. The same original opaque
GIF pixels are used by both renderers.

The native even-odd polygon filler uses integer scanlines. Its edge coverage
differs slightly from AWT's non-antialiased `fillPolygon`; maximum observed
difference is 1017 / 160000 pixels. The acceptance bound is 1%, with every
difference within two pixels of a Java color contour. This tolerance applies
to rasterization only: polygon positions, order and colors must match exactly.
See `evidence/comparison.json` for individual results.

Both restored versions use one timestamp per frame and monotonic elapsed time
anchored to the initial wall-clock phase. The calendar still reads the local
civil date. The original sampled wall time repeatedly inside the drawing loop;
therefore historical sub-frame timing jitter is not reproduced. The native
window preserves a 400 × 400 logical surface and maps resized mouse coordinates
through SDL's logical-size support. No new typography, random petals or
automatic preset cycling was added.

## Diagnostic crash and correction

The user supplied a macOS crash report for `flora`, UUID
`48E994FA-8E66-340B-8DCC-C526C2751FAA`. `dwarfdump --uuid` matched it to the
AddressSanitizer diagnostic binary started during this restoration. The stack
aborted in SDL's `dllinit`, before `main`; it was not a sanitizer finding in
the petal code.

Although CMake had selected the classic SDL2 keg, its dylib install name pointed
at `/opt/homebrew/opt/sdl2`, which now aliases `sdl2-compat`. `otool -L` confirmed
the mismatch. Linking the actual classic SDL2 static target removes that
runtime substitution. Both release and sanitizer builds then passed. The root
launcher detects an available classic Homebrew SDL2 archive and selects this
configuration, without changing the machine's symlinks. The final binary links
only macOS system libraries/frameworks, with no SDL dylib dependency.

## Reproduce

```sh
./run.sh --smoke-test
ctest --test-dir native-sdl2/build --output-on-failure
./run-java.sh --smoke-test
python3 tools/validate.py --report evidence/comparison.json
```

For sanitizer builds, select a classic SDL2 CMake package via `SDL2_DIR`:

```sh
cmake -S native-sdl2 -B native-sdl2/build-sanitize \
  -DSDL2_DIR="$SDL2_DIR" -DFLORA_STATIC_SDL2=ON \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer' \
  -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined'
cmake --build native-sdl2/build-sanitize --parallel
ctest --test-dir native-sdl2/build-sanitize --output-on-failure
native-sdl2/build-sanitize/bin/flora --smoke-test
python3 tools/validate.py --binary native-sdl2/build-sanitize/bin/flora
```

Windows, Linux, macOS x86_64 and a historical JVM/browser have not been tested.
No installers, signed application bundles or embedded JVM were made.
The subsequently requested WebAssembly port has separate
[browser/package validation notes](wasm.md).
