# Visual references

These are restoration captures, not historical screenshots. No historical
screen capture has been recovered from the supplied page.

`java/initial.png`, `java/transition.png`, and `java/preset3.png` were generated
on 2026-10-01 by the CFR-based Java reference, OpenJDK 25.0.2 on macOS arm64.
They are 400 × 400 pixels at 1:1 scale, using the matching named rows in
`tools/scenarios.txt`. Calendar date is October 1; the clock and mouse position
are explicitly fixed by that file. No random generator is used.

The accompanying Java adaptation milestone commit identifies the source used.
Reproduce all comparison frames with:

```sh
./run-java.sh --fixtures tools/scenarios.txt desktop/build/fixtures
```

`cpp/initial.png`, `cpp/transition.png`, and `cpp/preset3.png` are corresponding
400 × 400 logical-frame captures from the native implementation, generated
on 2026-10-01. They use the identical scenario rows; the native implementation
milestone identifies their source revision. The PNGs are lossless conversions
of the native PPM captures (Pillow), not desktop screenshots. See
`evidence/comparison.json` for all eighteen numerical comparisons and the
documented rasterization tolerance.

`wasm/preset3-page.png` is a full-page browser screenshot generated on
2026-10-01 by the distributed WebAssembly build in headless Google Chrome
154.0.8037.58, macOS 14.1 arm64. The viewport is 900 × 900 CSS pixels with
device scale 1; the artwork remains 400 × 400. It uses the `preset3` row in
`tools/scenarios.txt`: 9000 ms, October 1, mouse (0, 0), after the preceding
scenario events. The page is the adapted archived HTML, not a historical
browser capture. Its source is recorded by this document's WASM milestone
commit; the tested package hash and comparisons are in
`evidence/wasm-validation.json`. Reproduce with `npm --prefix wasm test`;
fresh captures are written to `wasm/build/validation/` without overwriting
this preserved reference.

`c17/java-{initial,transition,preset3}.png` are fresh Java captures, and
`c17/c17-{initial,transition,preset3}.png` are the corresponding independent C17
frames, generated on 2026-10-01 on macOS 14.1 arm64. All are 400 × 400 logical
pixels, scale 1, with the same named rows of `tools/scenarios.txt` (2024-10-01;
0, 1500 and 9000 ms; mouse at 0,0; preceding release history retained).
They are framebuffer captures, not historical images or desktop screenshots.
C images are lossless PPM-to-PNG conversions with Pillow. The C rendering
source is milestone `7faf2a6`; exact Java and C source hashes are recorded in
`evidence/c17-comparison.json`. Reproduce with
`python3 tools/validate-c17.py --save-references`. Earlier Java, C++ and browser
references are retained unchanged.

`c17-aligned/{initial,transition,preset3}.png` are 400 × 400 framebuffer captures
from the C17 translation with the native C++ module boundaries. Generated on
2026-10-01 on macOS 14.1 arm64, they use the same named scenario rows as above
(2024-10-01; 0, 1500 and 9000 ms; mouse 0,0; preceding events retained).
They are lossless PPM-to-PNG conversions with Pillow, at logical scale 1, not
historical or desktop screenshots. The rendering source milestone is `e6b694a`;
exact C, C++ and Java source hashes are in `evidence/c17-aligned-comparison.json`.
The underlying PPM images are byte-identical to fresh C++ output for these
states. Reproduce with `python3 tools/validate-c17-aligned.py --save-references`.

`cpp-faithful/{initial,transition,preset3}.png` are 400 × 400 logical-frame
captures from the C++ port preserving the recovered Java class/method structure.
Generated on 2026-10-02 on macOS 14.1 arm64, scale 1, they use the named rows of
`tools/scenarios.txt` (month/day 10/1; 0, 1500 and 9000 ms; mouse 0,0; preceding
release history retained). They are lossless PPM-to-PNG conversions with Pillow,
not historical images or desktop screenshots. The source hashes and fresh CFR
Java comparisons are in `evidence/cpp-faithful-comparison.json`; this entry's
milestone commit identifies the rendering sources. Reproduce the underlying
PPMs with `python3 tools/validate-cpp-faithful.py` under
`native-cpp-faithful/build/validation/baseline/cpp/`. The three PNGs were visually
inspected. Earlier variants' captures remain unchanged.

`wasm-faithful/preset3-page.png` is a full-page capture of the WASM replacement
compiling `native-cpp-faithful`, made on 2026-10-02 with headless Chrome
154.0.8037.95, macOS 14.1 arm64. Viewport is 900 × 900 CSS pixels, device scale 1,
with a 400 × 400 logical canvas. It uses the same `preset3` scenario (9000 ms,
month/day 10/1, mouse 0,0, preceding events retained). The page is generated from
the archived HTML; this is not historical browser evidence. The exact package
and build-info hashes are recorded in `evidence/wasm-validation.json`, including
the faithful compilation-unit list. Reproduce with `npm --prefix wasm test`;
fresh screenshots go to `wasm/build/validation/`. The earlier WASM screenshot
remains unchanged. This new capture was visually inspected.
