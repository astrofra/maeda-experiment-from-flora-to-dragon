# John Maeda — Flora Calendar

Restoration of **Calendar #3 “Flora”**, from the [1997 Maeda Studio archive](https://maedastudio.com/1997/cal3/index.php?category=all&next=exists&prev=exists&this=flora_calendar).
The supplied page names `cal2.class`, not `cal3.class`, and declares a 400 × 400 applet.
The page has a 2005 site copyright; the class format does not establish a compilation date.

The restoration runs as two C++11 / SDL2 variants, two C17 / SDL2 variants,
a Java desktop reference, and a
WebAssembly website based on the original HTML. Desktop validation uses macOS
14.1 arm64; browser validation and its limits are recorded below.

## Run

```sh
./run.sh       # Native C++11 version; configures and builds automatically
./run-cpp-faithful.sh # C++11 preserving the recovered Java classes and methods
./run-c17.sh   # Independent C17 version, derived directly from desktop/src
./run-c17-aligned.sh # C17 with native-sdl2's file boundaries and responsibilities
./run-java.sh  # Java desktop reference; builds its JAR and copies the assets
./run-wasm.sh  # Preview the static website at http://localhost:8000/
```

The launch scripts also work when invoked by absolute path from another directory.
Move the mouse toward/away from the center to shrink/enlarge the flower.
Release any mouse button to advance through the eight petal shapes. The local
month/day updates automatically. Close the window to exit; Escape also closes
the native version. The logical canvas is 400 × 400; the native window can be
resized with the aspect ratio preserved.

Native prerequisites: CMake 3.24+, a C++11 compiler and an SDL2 development
package (`brew install cmake sdl2` on macOS, or `cmake g++ libsdl2-dev` on
Debian/Ubuntu). Java needs a JDK 21 or newer; it is not needed for C++.
Both ports load the 22 original GIFs as external files. The build copies them
unchanged from `archive/assets/ims/` to `assets/ims/` beside each application:

- C++: `native-sdl2/build/bin/flora` with `native-sdl2/build/bin/assets/ims/`.
- Java: `desktop/build/flora-reference.jar` with `desktop/build/assets/ims/`.

Keep the `assets/` directory alongside the executable or JAR when moving it.
The native version decodes files with **vendored stb_image 2.30**; Java uses
ImageIO. Paths are relative to the application location, so no network access
or fixed repository path is required. No generated media arrays are compiled
into either program, and no image conversion is needed for Flora.

On this Mac, the launcher selects the installed classic SDL2 archive and links
it statically, avoiding a Homebrew `sdl2` → `sdl2-compat` alias which aborted an
AddressSanitizer diagnostic before `main`. It changes no global installation.
`SDL2_DIR` and `FLORA_STATIC_SDL2=ON|OFF` may override selection. On other systems,
the default CMake SDL2 package is used; shared builds require its runtime library.

```sh
./run.sh --scale 2
./run.sh --date 2026-10-01 --frames 120 --snapshot /tmp/flora.ppm
```

## After Flora — The Unwritten Petal

`./run-java.sh --studio` opens a separate exhibition after *Flora*. Click to
advance, press Space to pause, drag to scrub, and press R for the live restored
calendar. The [studio note](documentation/after-flora.md) links to the three
studies, the matched-time comparison and the commands to reproduce the frames.

## After Flora II — What the Flower Leaves Behind

`./run-java.sh --studio-2` opens a separate piece about inherited gestures.
Drag across the drawn contour, press C to replay the paired histories, M to
close and rematerialize them, or R to reset. Watch the [uncaptioned recording](reference/after-flora-2/two-histories.mp4)
and read the [studio note](documentation/after-flora-2.md) for the controls
and rehearsal sheets.

## Flora Live for macOS

`./build-flora-live.sh` builds a standalone C++ app. Move to extrapolate,
drag across a contour to change its descendants, and use the secondary
button to unfold or refill them. **Tab** opens the restored calendar inside
the app. See [Flora Live](documentation/flora-live.md) for the mouse controls,
the bundle and the verification commands.

## Flora Dragon — incision sounds

In [Flora Dragon](https://astrofra.github.io/maeda-experiment-from-flora-to-dragon/),
a quick stroke through a petal plays three synchronized sounds. Each cut
gets a different balance. The [original calendar](https://astrofra.github.io/maeda-experiment-from-flora-to-dragon/original/)
remains silent.

| Freesound recording | Creator | License |
| --- | --- | --- |
| [unsheathe sword anime like](https://freesound.org/people/marchelonia/sounds/588276/) | marchelonia | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |
| [Samurai sword.mp3](https://freesound.org/people/ethanchase7744/sounds/456658/) | ethanchase7744 | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) |
| [katana1.mp3](https://freesound.org/people/Taira%20Komori/sounds/215033/) | © Taira Komori · [creator's site](https://taira-komori.net/freesounden.html) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |

The browser samples are edits of these recordings. We aligned the attacks,
filtered low frequencies, matched levels, faded the ends and converted the
sounds to 8-bit mono PCM at 32 kHz. Run `python3 tools/prepare-incisions.py`
with FFmpeg installed to rebuild [the samples](audio/pcm8/) from [the sources](audio/).
The WebAssembly build uses the prepared files directly.

## C++ with source correspondence

`native-cpp-faithful/` is the preferred C++ variant for studying the recovered
code. It preserves the six Java class names and all 64 explicitly decompiled
methods/constructors, including `addval()`, the eight calls in `doinits()`, the
double `mvector()` initialization, and documentary methods unused by Flora.
Read `source/cfr/cal2panel.java` beside `native-cpp-faithful/src/cal2panel.cpp`.
Earlier ports remain available as separately identified comparisons.

```sh
./run-cpp-faithful.sh
./run-cpp-faithful.sh --date 2026-10-02 --time 0 --frames 1 --snapshot /tmp/flora-faithful.ppm
python3 tools/validate-cpp-faithful.py
```

The executable is `native-cpp-faithful/build/bin/flora`; keep its adjacent
`assets/` directory. It uses the same native prerequisites and existing vendored
STB loader. Its artwork code is translated from CFR, checked with Procyon and
bytecode; the earlier C++ model is not its implementation source.
Live clock reads retain the original wall-clock call sites. `--time` and fixtures
inject a fixed clock for comparison. SDL replaces the applet lifecycle and AWT
graphics; these adaptations are explicitly recorded in the
[method map and deviation record](documentation/cpp-faithful-port.md).

The [validation report](evidence/cpp-faithful-comparison.json) checks structural
correspondence, 1,228 exact numeric samples, original `Ctm.class` execution and
119 frames against a minimally instrumented CFR Java oracle. Geometry and
colors match exactly; at most 0.636% of pixels differ, confined to polygon
contours. Runtime cadence is not claimed identical to the historical applet.

## Independent C17 comparison

`native-c17/` translates `desktop/src/main/java/` directly into procedural C17.
No earlier C port or C++ application code was used as an implementation source.
It uses the same classic SDL **2.32.6** version as the current native build,
with an exact CMake version requirement. It needs CMake 3.24+, a C17 compiler
and that SDL development package. On this Mac the launcher selects its installed
static library; `SDL2_DIR` and `FLORA_STATIC_SDL2` can select another installation
of the same version.

```sh
./run-c17.sh
./run-c17.sh --date 2026-10-01 --time 0 --frames 1 --snapshot /tmp/flora-c17.ppm
ctest --test-dir native-c17/build --output-on-failure
python3 tools/validate-c17.py  # Fresh Java/C17 comparison; needs a JDK and Pillow
```

The binary is `native-c17/build/bin/flora-c17`; keep its adjacent `assets/`
directory when relocating it. This port compiles its own copy of the unchanged
third-party STB decoder as C, loads the 22 original GIFs, and has no JVM
dependency. See the [C17 instructions](native-c17/README.md) and
[research log and language mapping](documentation/c17-port.md).
Validation matches geometry and colors for **119 frames** and the exact numeric
state for **1,206 interpolation samples**. The maximum measured AWT/C raster
difference is **0.982%** of pixels, near polygon contours. Release and
AddressSanitizer/UndefinedBehaviorSanitizer runs passed on macOS arm64; see the
[C17 report](evidence/c17-comparison.json).

## C17 with the C++ architecture

`native-c17-aligned/` is a separate C17 translation of `native-sdl2`, retaining
its four compilation units and their responsibilities. Easing, geometry,
rasterization and calendar logic remain together in `flora.c`; assets, SDL
application flow and the GIF decoder retain their separate modules. This variant
uses SDL 2.32.6 and the C++ scan converter and timing policy.

Run `./run-c17-aligned.sh`. Its binary is `native-c17-aligned/build/bin/flora`,
with original GIFs in the adjacent `assets/ims/`. The original Java-derived C17
port remains available through `./run-c17.sh`.
See [build and usage](native-c17-aligned/README.md) and the
[controlled comparison log](documentation/c17-aligned-port.md).
The [119-frame comparison](evidence/c17-aligned-comparison.json) produces
byte-identical C/C++ images and geometry. Run `python3 tools/validate-c17-aligned.py`
to reproduce it; comparison additionally needs a C++ compiler, a JDK and Pillow.

## WebAssembly: ready to upload

Upload **all contents of `dist/wasm/flora-calendar/`**, or extract
**`dist/wasm/flora-calendar.zip`** into the desired hosting directory. The ZIP
has `index.html` at its root. It works on a static HTTP/HTTPS host, including
in a subdirectory; no PHP, CDN, server application or Java plugin is required.
Use the usual MIME types `application/wasm` and `text/javascript`.

```sh
./build-wasm.sh     # Compile and regenerate the directory and ZIP
./run-wasm.sh       # Serve the existing package; build if it is missing
./run-wasm.sh 8080  # Optional preview port; Ctrl-C stops the server
```

The build needs Git, Python 3 and CMake 3.24+. On first use it downloads the
pinned Emscripten **4.0.23** SDK under `wasm/build-tools/emsdk/` if the correct
compiler is not active; the compiler also fetches its SDL2 **2.32.8** port.
It changes no shell startup files. `FLORA_EMSDK` may point to an existing SDK
with that version activated. Later builds reuse these downloads. Preview needs
only Python 3 and the built package. Use HTTP rather than opening `file://`.

The 22 original GIFs remain separate under `assets/ims/`. The browser fetches
them locally before STB decodes them in WASM; they are not embedded into JS,
C++ or a packed `.data` file. The shared C++11 code from `native-cpp-faithful/`
draws through SDL's software renderer to Canvas 2D, with the original 400 × 400
logical dimensions. This replaces the previous WASM implementation; `addval()`
and the recovered class/method structure are now shared with the faithful native
port. Clock reads retain their recovered wall-time call sites; browser scheduling
uses animation callbacks, with drawing suspended while the document is hidden.
Mouse release and touch change petals; the date follows the browser's timezone.

The generated `index.html` retains the original tables, title, description,
instructions, banner, stylesheet and credits. Only the applet, resource/link
paths, obsolete Java browser advice and missing white spacers are adapted.
`original-page.html` is an unchanged archival copy. Original navigation links
lead to maedastudio.com when clicked; the running artwork needs no external
requests. The package includes provenance, build information and file hashes.

```sh
./run-cpp-faithful.sh --frames 1  # Build the faithful native comparison executable
npm --prefix wasm ci
cd wasm
npx playwright install firefox   # Tests use locally installed Google Chrome
npm test
```

The validator extracts the actual ZIP outside the repository and serves it at
a nested URL containing spaces and Unicode. It compares all eighteen canvas
frames and geometry traces against `native-cpp-faithful`, verifies the compiled
source list and original GIF decoding, and exercises animation, mouse/touch,
CSS scaling, local dates, visibility callbacks and missing or corrupt resources.
See [browser validation](documentation/wasm.md) and the
[machine-readable report](evidence/wasm-validation.json).

## Explain the artistic code with Matplotlib

Generate a French analytical plate with ten visual demonstrations and the eight
petal configurations. The script reads the parameter literals in `source/cfr/`
and translates its formulas for Bézier controls, angular interpolation, easing,
shading, pointer scaling and fixed-point subdivision. An additional constructed
circular reference shows the standard Bézier handles and their small radial
error; it is identified separately from the recovered configurations.

```sh
python3 -m pip install -r tools/requirements-flora-analysis.txt
python3 tools/plot-flora-analysis.py
```

PNG, SVG, PDF and source-provenance JSON are written to `dist/flora-analysis/`.
Use `--show` for a Matplotlib window, `--dpi 240` for a larger PNG, or
`--output-dir /tmp/flora-figures` to change the destination. Python 3.10+ is
required. This is an explanatory figure based on the decompilation, not a
historical screenshot. See the [formula mapping and usage](documentation/flora-matplotlib-analysis.md).

Use `python3 tools/plot-flora-analysis.py --panels-only` to export each of the
ten graphics as a separate transparent 600 dpi PNG without captions or legends.
Files go to `dist/flora-analysis/figures/`, with a combined
`flora-figures-transparentes.zip` alongside that directory. `--panel-dpi` changes
their resolution; `--export-panels` generates them together with the full plate.
Flower contours retain Ctm's integer polygon approximation with antialiasing
disabled; higher DPI does not smooth that geometry. See the
[explanation of faceted edges](documentation/flora-matplotlib-analysis.md#why-the-high-resolution-flowers-have-faceted-edges).

`python3 tools/validate-flora-analysis.py` additionally needs a JDK 21+ and compares
the model against execution of the CFR Java classes. The
[report](evidence/flora-analysis-validation.json) confirms 16,008 exact numeric
states and 1,001 exact polygon/color comparisons.

## Build and validate

```sh
cmake -S native-sdl2 -B native-sdl2/build -DCMAKE_BUILD_TYPE=Release
cmake --build native-sdl2/build --config Release --parallel
ctest --test-dir native-sdl2/build -C Release --output-on-failure
./run.sh --smoke-test
./run-java.sh --smoke-test
python3 tools/validate.py --report evidence/comparison.json
```

The last command additionally needs Python 3 and Pillow. It verifies archive
hashes, original/runtime asset identity, all decoded media, and eighteen deterministic
Java/C++ states. Polygon coordinates and colors match exactly. Different AWT
and native edge coverage changes at most **0.636%** of pixels in the measured
frames, all near contours; the images are not claimed pixel-identical. Details:
[comparison report](evidence/comparison.json) and [validation notes](documentation/validation.md).

Validation also relocates each application with its assets to a directory
containing spaces and Unicode, then checks missing/invalid GIF errors. Both
builds refresh their asset copies; run the executable or JAR directly when
experimenting with a copied asset without restoring it from the archive.

The CMake sources are portable to Linux and Windows, but those platforms have
not been run or packaged. On Windows, build with CMake and an SDL2 package,
then run `native-sdl2/build/bin/flora.exe`; use `--config Release` with MSVC.

## Preservation layout

- `archive/`: unmodified HTML, page CSS/banner, six Java classes, 22 artwork GIFs and SHA-256 provenance.
- `source/cfr/`, `source/procyon/`: independent decompilations, **not original Java sources**.
- `evidence/`: HTTP headers, class and media inventories, bytecode disassembly and validation reports.
- `documentation/restoration-log.md`: dated findings, decisions and validation.
- `desktop/`: Java reference adaptation for comparisons.
- `native-sdl2/`: C++11 restoration, build files and vendored STB decoder.
- `native-cpp-faithful/`: C++11 translation preserving recovered classes/methods, with a separate SDL/AWT service adapter and correspondence tests.
- `native-c17/`: independent procedural C17 translation of the Java reference.
- `native-c17-aligned/`: C17 translation preserving the native C++ module boundaries.
- `wasm/`: browser adapter compiling `native-cpp-faithful`, build/package scripts and browser validation.
- `dist/wasm/`: complete static website and ready-to-upload ZIP (generated, excluded from Git).
- `reference/`: separately identified Java, C++ and browser captures, never historical screenshots.
- `tools/`: reproducible recovery and validation utilities.

Artwork, original bytecode, images and reconstructed logic are by John Maeda.
The supplied page states “Copyright 2005, John Maeda.” No license grant for the
original material was found on that page.
