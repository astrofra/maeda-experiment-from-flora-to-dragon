# Flora Calendar in C17

Independent translation of `../desktop/src/main/java/`, for comparison of Java
and procedural C. No previous C or C++ artwork implementation was consulted.
Original artwork and reconstructed logic are by John Maeda; this is an adaptation,
not a recovered original source. See [source boundary and findings](../documentation/c17-port.md).

Run `../run-c17.sh` from here (or `./run-c17.sh` at the repository root).
Move or drag the mouse to change size; release any button to select the next
shape. Escape or closing the window exits. The local date updates automatically.
The canvas is 400 × 400, with aspect-preserving resizing and nearest scaling.

## Build

Requires CMake 3.24+, a C17 compiler and classic SDL **2.32.6** development files.
The exact version intentionally matches the existing native build used for the
experiment. A newer SDL or SDL2 compatibility layer is not silently substituted.

```sh
cmake -S native-c17 -B native-c17/build -DCMAKE_BUILD_TYPE=Release \
  -DSDL2_DIR=/path/to/SDL2/lib/cmake/SDL2
cmake --build native-c17/build --config Release --parallel
ctest --test-dir native-c17/build -C Release --output-on-failure
```

These commands run from the repository root. Add `-DFLORA_STATIC_SDL2=ON` to
link the SDL static target. The macOS launcher selects the installed classic
2.32.6 archive automatically without changing Homebrew configuration. Shared
builds need the corresponding SDL runtime. Only macOS arm64 is tested here;
Linux and Windows builds have not been validated.

The build produces `build/bin/flora-c17` and `build/bin/assets/ims/`. All 22 GIFs
are copied unchanged from the archive. Resources resolve relative to the binary,
not the working directory. The application sources and decoder compile as C17;
there is no C++ model or JVM in this implementation.

## Reproducible runs

```sh
native-c17/build/bin/flora-c17 --version
native-c17/build/bin/flora-c17 --smoke-test
native-c17/build/bin/flora-c17 --scale 2 --date 2024-02-29
native-c17/build/bin/flora-c17 --time 0 --date 2026-10-01 --frames 1 --snapshot /tmp/frame.ppm
mkdir -p native-c17/build/fixtures
native-c17/build/bin/flora-c17 --fixtures tools/scenarios.txt native-c17/build/fixtures
```

`--fixtures` uses the Java reference's scenario format: nondecreasing milliseconds,
mouse x/y, release count, month, day, capture name. Dates use leap year 2024.
`-` renders without saving. Output is a lossless PPM plus the Java-compatible
polygon/color trace; the output directory must already exist. `--assets DIR`
overrides the GIF directory for failure tests. `--time` freezes the render clock
for a capture; it is not a simulation speed option.

Animation samples elapsed time directly, with a 5 ms redraw target and no
catch-up burst after a stall. Minimized/hidden windows suspend rendering; elapsed
time and the local date continue. Mouse releases do not require held-button state.
An interrupted morph starts from Java's last sampled interpolation state, including
its target-on-release behavior, so different sampling schedules can affect that
particular interaction. See the research log for comparison limits.

## Code organization

| Java responsibility | C implementation |
| --- | --- |
| `efloat`, `eint` | Plain records and explicit-time functions in `src/easing.c` |
| `Ctm` | Matrices and growable point buffer in `src/path.c` |
| `cal2panel` | Preset table and explicit state transitions in `src/model.c` |
| AWT `Graphics` | CPU framebuffer and even-odd polygon fill in `src/raster.c` |
| `ImageIO` and media | Owned RGBA buffers in `src/assets.c`, third-party STB in C |
| `IdlePanel`, `FloraReference`, `FloraClock` | SDL events, clock, date and lifecycle in `src/main.c` |

The generic, unused Java matrix operations and unused calendar fields are not
ported. The live matrix stack becomes a local base matrix copied before each
petal; only the operations exercised by Flora remain. The records contain no
method pointers. Allocation, release, error propagation and ownership are explicit.

## Validation against Java

```sh
python3 tools/validate-c17.py --save-references
```

Run from the repository root after building. Requires Python 3 with Pillow and
a JDK 21+. The validator builds the C targets, rebuilds the Java reference,
then compares 119 frames and 1,206 interpolation samples. Generated scenarios,
images and traces remain under `native-c17/build/validation/`. The default
report is `evidence/c17-comparison.json`; `--save-references` additionally
refreshes the six selected captures under `reference/c17/`.

The measured geometry, colors, interpolation bits and original media are exact.
AWT and C polygon coverage differs by at most 0.981875% of pixels across these
frames, all within the documented contour band. This is not pixel equivalence.

For Clang/GCC memory and undefined-behavior diagnostics:

```sh
cmake -S native-c17 -B native-c17/build-sanitize -DCMAKE_BUILD_TYPE=Debug \
  -DSDL2_DIR=/path/to/SDL2/lib/cmake/SDL2 -DFLORA_STATIC_SDL2=ON -DFLORA_SANITIZE=ON
cmake --build native-c17/build-sanitize --parallel
python3 tools/validate-c17.py --build-dir native-c17/build-sanitize \
  --report evidence/c17-sanitizers.json
```

Both configurations passed on macOS arm64. The SDL event probe uses synthetic
events; separate bounded runs exercised a real Cocoa window at scales 1 and 2,
including a relocated copy. This does not establish behavior on untested systems
or physical-display animation cadence.
