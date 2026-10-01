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
