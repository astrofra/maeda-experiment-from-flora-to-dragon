# Flora WebAssembly package

## Architecture and preservation

The browser adapter compiles the same `native-sdl2/src/flora.cpp`, asset loader
and vendored `stb_image` as the desktop port, in C++11 mode with floating-point
contraction disabled. Only the browser entry point and filesystem root differ.
Emscripten 4.0.23 selects SDL2 2.32.8. The software SDL renderer transfers the
400 × 400 ARGB framebuffer into Canvas 2D; WebGL is not required.

`emscripten_set_main_loop` yields to browser animation frames. Elapsed time is
monotonic, anchored to the initial wall clock, preserving the desktop timing
model. The browser's local date is sampled each frame. Suspended tabs yield to
browser scheduling; interpolation resumes using elapsed time. The original
five-millisecond thread sleep is not reproduced as a blocking browser loop.

`bootstrap.js` downloads the 22 original GIF files from the package and writes
their unchanged bytes to `/assets/ims/` in MEMFS before `main`. The shared STB
loader opens these files normally. No generated header, JS media array, PNG
conversion or `.data` archive is used. Downloads and decoding failures name
the affected asset in the page. SDL2 2.32.8 requires the element ID `canvas`
for input registration; specifying `Module.canvas` alone is insufficient.

The original HTML remains unchanged in `archive/pages/page.html` and in the
package as `original-page.html`. `wasm/package.py` derives `index.html` through
explicit, checked replacements:

- Applet to canvas, loading/error message and module bootstrap.
- Stylesheet and banner to local, byte-identical archived files.
- Historical navigation to absolute HTTPS URLs on maedastudio.com.
- Obsolete Java/Safari advice to current mouse/touch instructions.
- Two unavailable `/white.gif` spacers to CSS spans with identical dimensions.

The missing spacer returned HTTP 404; its response is retained in
`evidence/white.gif.http.log`. The stylesheet and banner have source URLs,
download dates and SHA-256 entries in `archive/manifest.jsonl`. Their recovery
brings the preserved inventory to 31 files. No replacement artwork media was
invented. Original description, instructions, title, copyright and table layout
are retained. There are no external runtime requests; navigation links are
deliberately links back to the original site.

## Build, preview and upload

Run `./build-wasm.sh`. The root wrapper locates the project independently of
the working directory, uses Emscripten 4.0.23 (downloading a local SDK if
necessary), builds under `wasm/build/`, and packages:

- `dist/wasm/flora-calendar/`: upload this directory's contents.
- `dist/wasm/flora-calendar.zip`: equivalent contents, `index.html` at ZIP root.

`./run-wasm.sh [PORT]` serves the existing package on localhost; the default
port is 8000. It builds only if the package is missing. Rebuild explicitly after
source changes. A prebuilt upload needs neither Emscripten nor Node/Python on
the server, only static HTTP/HTTPS serving with usual JS/WASM MIME types.
No special cross-origin isolation headers, service worker or PHP are needed.

The package includes `UPLOAD.txt`, unchanged original HTML, library notices,
original provenance, `build-info.json` with source hashes and the pre-build Git
base revision, and `SHA256SUMS` for every other packaged file. Builds and SDKs
are excluded from Git; all sources and packaging instructions are tracked.

## Validation

Reproduce with the root README commands. `wasm/validate.mjs` extracts the ZIP
into a temporary directory containing spaces/Unicode and serves it through a
small HTTP server at `/gallery/Flora%20%C3%A9t%C3%A9/`. Browser and server are
closed automatically. It records the ZIP hash and actual browser versions in
`evidence/wasm-validation.json`.

On macOS 14.1 arm64, Chrome and Firefox passed:

- All package hashes and unchanged original HTML, CSS, banner and 22 GIFs.
- All 18 deterministic native geometry traces and decoded GIF atlas, exactly.
- All 18 actual Canvas 2D frames, pixel-identical to the native C++ frames.
- Animation, mouse movement, release-only morphing, right-click and CSS scaling.
- Touch at device scale 2, with one morph per tap, and correct pointer position.
- Browser-local date with the timezone overridden to Pacific/Honolulu.
- Nested URL loading with no external requests or normal-page browser errors.
- Visible errors identifying an individually missing or corrupt `r7.gif`.

Input assertions allow up to one logical pixel at 1:1 and two at half CSS size
for browser event coordinate rounding at fractional table/canvas positions.
This tolerance concerns pointer events only; rendering comparisons are exact.
The native/Java comparisons retain their documented raster-contour tolerance;
WASM does not introduce additional differences in the measured scenarios.

Playwright's WebKit 2251 for macOS 14 crashed with a bus error before opening
a page in this environment. This is not a successful WebKit/Safari test.
Safari and physical mobile devices remain untested. `FLORA_BROWSERS` can select
`chromium,firefox,webkit` when all three engines work on the test machine.
Install optional engines with `npx playwright install`; Chrome is selected
through Playwright's `chrome` channel, configurable by `FLORA_CHROMIUM_CHANNEL`.

The small `_flora_test_*` hooks in the shipped module permit reproducible
validation of the exact distributed binary. `?test=1` disables automatic frames;
ordinary visits run the live application. No test controls appear in the UI.

Primary implementation references:
[Emscripten browser runtime](https://emscripten.org/docs/porting/emscripten-runtime-environment.html),
[Module/preRun](https://emscripten.org/docs/api_reference/module.html), and
[static deployment](https://emscripten.org/docs/compiling/Deploying-Pages.html).
