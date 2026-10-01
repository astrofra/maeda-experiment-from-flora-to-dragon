# John Maeda — Flora Calendar

Restoration of **Calendar #3 “Flora”**, from the [1997 Maeda Studio archive](https://maedastudio.com/1997/cal3/index.php?category=all&next=exists&prev=exists&this=flora_calendar).
The supplied page names `cal2.class`, not `cal3.class`, and declares a 400 × 400 applet.
The page has a 2005 site copyright; the class format does not establish a compilation date.

The restoration is functional in C++11 / SDL2 and as a Java desktop reference.
Validated on macOS 14.1 arm64. Work stops here, as requested: no installers,
JVM bundle or web port.

## Run

```sh
./run.sh       # Native C++11 version; configures and builds automatically
./run-java.sh  # Java desktop reference; builds its JAR and copies the assets
```

Both scripts also work when invoked by absolute path from another directory.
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

- `archive/`: unmodified HTML, six Java classes, 22 GIF assets and SHA-256 provenance.
- `source/cfr/`, `source/procyon/`: independent decompilations, **not original Java sources**.
- `evidence/`: HTTP headers, class and media inventories, bytecode disassembly and validation reports.
- `documentation/restoration-log.md`: dated findings, decisions and validation.
- `desktop/`: Java reference adaptation for comparisons.
- `native-sdl2/`: C++11 restoration, build files and vendored STB decoder.
- `reference/`: separately identified Java and C++ captures, never historical screenshots.
- `tools/`: reproducible recovery and validation utilities.

Artwork, original bytecode, images and reconstructed logic are by John Maeda.
The supplied page states “Copyright 2005, John Maeda.” No license grant for the
original material was found on that page.
