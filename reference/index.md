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
