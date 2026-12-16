# Flora WebAssembly package

For the page-wide extrapolation with the dragon and its one-bit memory trace, see
[Flora Dragon](flora-dragon.md).

## Architecture and preservation

Since 2026-10-02, the browser adapter compiles the same recovered classes and
host adapter as `native-cpp-faithful`: `cal2`, `cal2panel`, `IdlePanel`, `Ctm`,
`efloat`, `eint` and `host.cpp`. This replaces the previous WASM implementation
based on `native-sdl2/src/flora.cpp`, at the user's request. There is one current
WASM application, with the same build/preview commands and distribution paths.
The earlier implementation remains in Git history and its captures retain
their provenance.

`native-sdl2` supplies only the existing asset loader and vendored `stb_image`,
as it already does for the faithful desktop port. Artwork methods, including
`addval()` and its initialization calls, are compiled directly from the faithful
sources without a browser-specific rewrite. See the
[method map and deviation record](cpp-faithful-port.md). All compilation units
use C++11 with floating-point contraction disabled. Only the browser entry point
and resource filesystem root differ from the faithful desktop implementation.
Emscripten 4.0.23 selects SDL2 2.32.8. The software SDL renderer transfers the
400 × 400 ARGB framebuffer into Canvas 2D; WebGL is not required.

`emscripten_set_main_loop` yields to browser animation frames and calls
`IdlePanel::run()`. Each recovered clock-read site samples wall time through
the shared host adapter; the former monotonic timestamp injected once per
frame has been removed. The local date is sampled by the original `drawdate`
path, using the browser's timezone. Visibility changes call `hide()`/`show()`;
hidden documents skip drawing and clear held-button state. Wall time continues,
so interpolation resumes using the elapsed wall time. Focus loss also clears
the button. SDL mouse events dispatch through the original event IDs and
`mouseUp()` rather than an alternate morph API.

The original five-millisecond thread sleep is not reproduced as a blocking
browser loop. Browser callback frequency can affect the last-sampled easing
state at an interrupted morph, just as other rendering schedules can. No
fixed-step rewrite or historical JVM cadence claim is made. Fixed clock/date
injection is restricted to explicitly selected test mode; fixture calls are
rejected during normal visits so they cannot freeze the live shared clock.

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
base revision, and `SHA256SUMS` for every other packaged file. `build-info.json`
now names `native-cpp-faithful` and records the actual compilation-unit list
from CMake's compile commands, plus hashes of the compiled sources and relevant
headers/build resources. It does not attribute the build to the unused older
`Calendar`/`Path` implementation. Builds and SDKs
are excluded from Git; all sources and packaging instructions are tracked.

## Validation

Reproduce with the root README commands. `wasm/validate.mjs` extracts the ZIP
into a temporary directory containing spaces/Unicode and serves it through a
small HTTP server at `/gallery/Flora%20%C3%A9t%C3%A9/`. Browser and server are
closed automatically. It records the ZIP hash and actual browser versions in
`evidence/wasm-validation.json`.

On 2026-10-02, macOS 14.1 arm64, Chrome 154.0.8037.95 and Firefox 155.0 passed:

- All package hashes and unchanged original HTML, CSS, banner and 22 GIFs.
- The expected faithful compilation-unit list, C++11 flags and packaged source
  hashes; native fixtures are rebuilt from `run-cpp-faithful.sh`.
- All 18 deterministic native geometry traces and decoded GIF atlas, exactly.
- All 18 actual Canvas 2D frames, pixel-identical to the native C++ frames.
- Animation, mouse movement, release-only morphing, right-click and CSS scaling.
- Original `nmorphs`, `engine` and press/release `mbutton` states.
- Injected visibility callbacks: `hide`/`show`, no drawing while hidden, cleared
  button state and resumed animation. This tests the callback policy with RAF
  still running, not physical browser tab throttling.
- Touch at device scale 2, with one morph per tap, and correct pointer position.
- Browser-local date with the timezone overridden to Pacific/Honolulu.
- Nested URL loading with no external requests or normal-page browser errors.
- Visible errors identifying an individually missing or corrupt `r7.gif`.

Input assertions allow up to one logical pixel at 1:1 and two at half CSS size
for browser event coordinate rounding at fractional table/canvas positions.
This tolerance concerns pointer events only; rendering comparisons are exact.
The native/Java comparisons retain their documented raster-contour tolerance;
WASM does not introduce additional differences in the measured scenarios.

The earlier validation's Playwright WebKit 2251 for macOS 14 crashed with a bus
error before opening a page. WebKit was not rerun for this replacement.
Safari and physical mobile devices remain untested. `FLORA_BROWSERS` can select
`chromium,firefox,webkit` when all three engines work on the test machine.
Install optional engines with `npx playwright install`; Chrome is selected
through Playwright's `chrome` channel, configurable by `FLORA_CHROMIUM_CHANNEL`.

The new Chrome capture is `reference/wasm-faithful/preset3-page.png`; the earlier
`reference/wasm/preset3-page.png` is preserved unchanged. Both are restoration
captures, not historical browser evidence; see [capture provenance](../reference/index.md).

The small `_flora_test_*` hooks in the shipped module permit reproducible
validation of the exact distributed binary. `?test=1` disables automatic frames;
ordinary visits run the live application. No test controls appear in the UI.

Primary implementation references:
[Emscripten browser runtime](https://emscripten.org/docs/porting/emscripten-runtime-environment.html),
[Module/preRun](https://emscripten.org/docs/api_reference/module.html), and
[static deployment](https://emscripten.org/docs/compiling/Deploying-Pages.html).
