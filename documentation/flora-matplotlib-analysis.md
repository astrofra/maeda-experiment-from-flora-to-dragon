# Flora: an analytical Matplotlib plate

The user requested a Python program illustrating
`flora_calendar_artistic_code_analysis_EN.md` with formulas recovered from
`source/cfr/`. [The program](../tools/plot-flora-analysis.py) produces a French
plate with ten demonstrations and a table of all eight configurations. A
user-requested circular reference appears next to the first petal diagram.
The supplied analysis and the CFR files are not modified.

## Generate the figure

Use Python 3.10 or newer. A JDK 21+ is needed only for the optional independent
validation, not for the plot.

```sh
python3 -m pip install -r tools/requirements-flora-analysis.txt
python3 tools/plot-flora-analysis.py
```

The default output directory is `dist/flora-analysis/`, resolved relative to
the script's repository, independently of the working directory:

- `flora-code-analysis.png`: 3520 × 4400 pixels at the default 160 dpi.
- `flora-code-analysis.svg`: scalable geometry and editable text; the original
  digit GIFs are embedded only in this exported illustration.
- `flora-code-analysis.pdf`: one 22 × 27.5 inch page, suitable for scaling/printing.
- `flora-code-analysis.json`: extracted float32 parameters, RGB values, source
  hashes, method text and line ranges, image hashes and dependency versions.

```sh
python3 tools/plot-flora-analysis.py --formats png pdf --dpi 240
python3 tools/plot-flora-analysis.py --output-dir /tmp/flora-figures --formats svg
python3 tools/plot-flora-analysis.py --show
```

`--show` additionally opens a Matplotlib window when a graphical backend is
available. Normal export uses Agg and needs no display. Generated exports are
excluded from Git under the existing `dist/` rule.

## Export separate transparent graphics

```sh
python3 tools/plot-flora-analysis.py --panels-only
```

This exports **ten RGBA PNGs at 600 dpi**, one per graphical panel, under
`dist/flora-analysis/figures/`, plus the archive
`dist/flora-analysis/flora-figures-transparentes.zip`. Filenames follow the
panel identifiers, including `01-bis-reference-circulaire.png`. The directory
and ZIP contain `index.json` with pixel dimensions, resolution and hashes.
The parameter table is excluded; composite panels (such as the eight flowers
or the sequence of intermediate petals) remain together in their respective PNG.

Panel headings, subtitles, explanatory captions and plot legends are removed.
Axes, ticks, control-point labels and intrinsic configuration/time/row labels
remain. Canvas backgrounds are transparent, including the formerly black flower
canvases. Petal-number annotations use dark ink for legibility on light layouts.
The graphic content is framed with a small transparent margin. The files are
rendered from the same Matplotlib artists at the requested resolution, rather
than cropped from or upscaled from the existing plate PNG.

```sh
# Regenerate the full plate and the separate PNGs together:
python3 tools/plot-flora-analysis.py --export-panels
# Override the separate exports' resolution and destination:
python3 tools/plot-flora-analysis.py --panels-only --panel-dpi 900 --output-dir /tmp/flora-exports
```

The digit GIFs have opaque black backgrounds. For transparent exports only,
temporary copies recover alpha from their maximum RGB channel and unmatte
the corresponding RGB values. Recomposition over black preserves the archived
appearance within one 8-bit RGB level. Original GIF files, petal colors and
the composite plate are unchanged. These low-resolution archival digits retain
their original pixel structure. All temporary visibility/color/image changes
are restored after export, including when using `--show`.

### Why the high-resolution flowers have faceted edges

The flower graphics in panels **02, 06 and 08**, including
`06-ordre-et-profondeur.png`, retain the discretization of the recovered `Ctm`
engine. The Python functions `flower_polygons()`, `polygon()` and `BCurve()`
transform the controls into the logical **400 × 400** canvas, round them to
integer coordinates and approximate each cubic with straight polygon segments.
The subdivision threshold is inherited from CFR. This produces small facets
and irregularities that become visible when the graphic is displayed large.

Fine pixel stair-stepping also reflects the explicit **`antialiased=False`**
setting in [`draw_flower()`](../tools/plot-flora-analysis.py). Disabling
antialiasing was an implementation choice in the Python visualization. It does
not establish identical rasterization to the original Java/AWT renderer.

**600 dpi specifies the exported raster density, not the precision of the
underlying geometry.** Increasing `--panel-dpi` renders more output pixels but
keeps the same already-rounded vertices and polygon segments. The PNGs are
rendered directly from Matplotlib artists; a higher export resolution does not
replace those polygons with continuous Bézier curves. Enabling antialiasing
alone would soften pixel edges but leave the geometric facets.

A smooth illustration could render the four cubic Bézier paths directly with
antialiasing, preserving the recovered control parameters, rotations, colors
and overlap order. That would depict the continuous geometry rather than the
`Ctm` approximation. Such a flower-rendering mode is **not currently implemented**;
the existing flower exports retain the polygonal calculation. Panels 01,
01 bis and 04 already use smooth cubic paths, and panel 09 explicitly compares
a smooth curve with its `Ctm` polygon.

## Relationship to the supplied analysis

| Analysis section | Figure panels | CFR evidence |
| --- | --- | --- |
| 1. Petal grammar and repertoire | 01, 02, parameter table | `cal2panel.petal2()`, `doinits()`, `morph()` |
| Additional circular reference requested by the user | 01 bis | Constructed parameters for `petal2()`, using the standard cubic circle approximation |
| 2. Angular detour | 03, 04 | `doinits()` configurations 2 and 3; `efloat.val()` |
| 3. Depth through drawing order | 06 | `petal()`, `blend()` |
| 4. Transformation speed | 05 | `efloat.val()`, `eint.val()` |
| 5. Gesture and time | 07 | `redraw()`, `petal()`, `mouseUp()` |
| 6. Date occlusion | 08 | `drawdate()` before `petal()` in `redraw()` |
| 7. Numerical texture | 09 | `Ctm.x()`, `y()`, `curveto()`, `BCurve()` |

The script parses the eight `addval()` calls and constants for duration, petal
count, rotation period, scaling and subdivision threshold at runtime. The
formulas themselves are explicitly translated Python functions, not execution
of Java text. Named colors use the RGB constants of `java.awt.Color`, which
differ from some identically named Matplotlib colors. The JSON export includes
the relevant Java method bodies so that a figure remains traceable to the
specific inputs used. The parser targets this CFR reconstruction, not arbitrary
Java source or hypothetical future variants of Flora.

## Formulas and numerical details

For the Java excerpts and their Python counterparts behind panels 01 and 03,
see [the French Bézier and easing code extract](flora-figures-01-03-code.md).

`cal2panel.petal2()` receives `(a, b, c, d, e, f, g, h)` as
`(loarm, arma, armb, rot, x, y, hiarm, hiy)`. With

```text
A = (e - b cos(d), f - b sin(d))
B = (e + c cos(d), f + c sin(d))
```

the four cubic control polygons, including their start points, are:

```text
[(0, 0),   (a, 0),    A,             (e, f)]
[(e, f),   B,         (g, h),        (0, h)]
[(0, h),   (-g, h),   (-Bx, By),     (-e, f)]
[(-e, f),  (-Ax, Ay), (-a, 0),       (0, 0)]
```

The corresponding ideal curve is
`B(t) = (1-t)^3 P0 + 3(1-t)^2 t P1 + 3(1-t)t^2 P2 + t^3 P3`.
Panels 01 and 04 use Matplotlib's smooth cubic paths to explain this geometry.
Flower panels instead draw polygons from the translated `Ctm` subdivision.

### Circular reference: close to a circle, but not exact

Panel **01 bis** constructs a circular reference using the same petal grammar.
It is an educational configuration, **not a ninth preset recovered from CFR**
and not an assertion about Maeda's original design process. The center is
`C = (0, R)`, so the four anchors are `(0, 0)`, `(R, R)`, `(0, 2R)` and
`(-R, R)`.

The [standard cubic construction described by Spencer Mortensen](https://spencermortensen.com/articles/bezier-circle/)
gives:

```text
kappa = 4 * (sqrt(2) - 1) / 3 = 0.5522847498307936...
a = b = c = g = kappa * R
d = pi / 2
e = f = R
h = 2R
```

Here `R = 150`, so the handles have length approximately `82.84271247`.
The four cubics meet on the circle with matching tangent directions and lengths.
Their midpoints are also on the circle. Between those points they deviate
slightly outward. The miniature graph plots
`100 * (norm(B(t) - C) / R - 1)` for one quarter, with ideal control points
before float32 rounding or Ctm integer subdivision.

The maximum occurs at `t = (3 ± sqrt(3)) / 6` and equals approximately
`0.0002725300074 * R`: **0.027253% of the radius**, or about **0.04088 units**
for `R = 150`. This is the classical construction that passes through the
quarter-arc midpoint, not the different optimized approximation discussed
later in Mortensen's article.

A nonconstant polynomial Bézier segment cannot trace an exact circular arc:
if its coordinate polynomials satisfied `(x-cx)^2 + (y-cy)^2 = R^2` throughout
an interval, this would be a polynomial identity. The highest-degree nonzero
terms on the left have a sum of squared real coefficients, which cannot cancel.
Thus the circular reference must be described as an approximation, even before
rendering. Rational Bézier curves can represent exact circular arcs, but Flora's
`curveto()` has no rational weights.

The circle outline is plotted with sampled trigonometric coordinates rather
than Matplotlib's `Circle` patch (which also approximates circles with Béziers).
The colored curves use `petal2()` with the constructed float32 parameters;
the radial-error graph uses ideal float64 controls to isolate the mathematical
approximation. Their provenance is recorded separately from the eight recovered
configurations in the JSON export.

### Timing, repetition and rendering

For elapsed time `dt` and duration `D = 2000 ms`, the simplified real-valued
easing formula is `end + (start-end)(1-dt/D)^3`. The implementation retains
the original operation order and float32 rounding in `efloat`:

```text
float32((D-dt)^3) * float32(start-end) / float32(D^3) + end
```

Each operation rounds to float32. In `eint`, the exact bounded integer
calculation is instead:

```text
truncate_toward_zero(((D-dt)^3 * (start-end)) / D^3) + end
```

Truncating the final real-valued result would sometimes be off by one.
Both classes return the exact starting value on their initial sample and the
destination when `dt >= D`. The study uses complete, uninterrupted transitions
with a common fixed clock; it does not reimplement `next()` state during rapid
successive clicks or asynchronous live clock reads.

For configurations 2 and 3, `d` goes from `2.52134` to `-3.84251` radians:
approximately **−364.62°**, more than one complete turn. Panel 03 plots this
actual interpolation without angle normalization. Panel 04 shows one row of
five intermediate states at 0, 0.1, 0.25, 0.5 and 2 seconds. All parameters and
RGB follow their original interpolation. These two panels show only the
transformation computed by the applet; panel 04 uses continuous Bézier paths
to make its geometry legible, as described above.

For petal index `i = 1...13`, `petal()` rotates by
`integer(i * 360 / 14) + (time_ms % 10000) * 360 / 10000`. The base angles are
`25, 51, 77, 102, 128, 154, 180, 205, 231, 257, 282, 308, 334` degrees;
equally spaced real-valued angles would not reproduce the source. Each channel
is multiplied by the float32 ratio `i/13` and truncated before painting.
Later polygons cover earlier ones.

Pointer scale is `min(0.6, 0.1 + distance_from_center / width)`. The sample
canvas is 400 × 400, so the cap begins at a 200-pixel radius. Automatic rotation
and handle rotation `d` are different quantities, shown separately.

Panel 08 fixes an example date, **October 2**, rather than silently depending
on the machine's current date. It loads `b1.gif`, `b0.gif` and `r2.gif` from
`archive/assets/ims/`, uses `drawdate()` placement, and draws the flower over
them. Credits and other applet furniture are omitted from this focused example.
This demonstrates possible occlusion and independent date/shape rules, not
the artist's intentions or a reconstruction of a supplied historical screenshot.

`Ctm.x()` and `y()` first apply `int(transformed_value + 0.5f)`; Java truncates
toward zero, so this is not a universal nearest-integer rounding function for
negative inputs. `curveto()` converts those integer controls to 16.16 fixed
point. `BCurve()` repeatedly halves them and tests the coordinate distance
from each endpoint to the midpoint, not a curvature/flatness error. Recursion
occurs when the sum of the individually shifted absolute coordinate differences
exceeds 10. A midpoint is emitted as `(fixed_value + 32768) >> 16`.

The Python model preserves these steps in Flora's bounded demonstration domain.
It does not implement general 32/64-bit wrapping for arbitrary out-of-domain
coordinates or clock jumps. Matplotlib's rasterization, smooth demonstration
paths and fonts are not claimed to reproduce AWT pixel coverage.

## Validation performed on 2026-10-02

```sh
python3 tools/validate-flora-analysis.py
```

The validator reuses the existing CFR Java oracle builder in
`tools/validate-cpp-faithful.py`. That oracle substitutes deterministic clock
and headless AWT lifecycle services and captures polygons from `Ctm.fill()`;
it executes the recovered geometry/interpolation methods themselves.

- **16,008 numeric states**, covering every millisecond of all eight complete
  transitions: **176,088 exact scalar comparisons**, including float32 bits,
  integer geometry parameters and RGB.
- **77 frames / 1,001 polygons**: exact vertex coordinates and colors across
  all transitions, clock rotation, pointer positions and the scaling cap.
- End-to-end PNG, SVG, PDF and JSON export from another working directory,
  using an output path with spaces and Unicode.
- Circular reference: cardinal anchors, matching joins/tangents, circle contact
  at each quarter's midpoint, and the nonzero theoretical radial maximum were
  checked independently of the Java arithmetic. The constructed parameters
  produce the expected controls through the existing `petal2()` translation.
- Default 3520 × 4400 export generated; the complete plate was visually
  inspected for layout, legibility and the correspondence of the examples.
- Separate transparent exports: ten RGBA PNGs, transparent margins, expected
  dimensions/resolution, exact ZIP payloads and hashes, and digit unmatting
  checked by recomposition over black. The delivered 600 dpi figures were
  visually reviewed on a checkerboard background.

See [the machine-readable validation report](../evidence/flora-analysis-validation.json).
The tested environment used Python 3.14.7, NumPy 2.3.5 and Matplotlib 3.10.8
on macOS arm64. The optional interactive `--show` window was not exercised.

The plate distinguishes source-observable mechanisms from artistic
interpretation. CFR files reconstruct original bytecode; they are not recovered
original Java source files authored by Maeda.

## Annotated panel 01 — 2026-10-05

The user requested a separate reproduction of `01-grammaire-bezier.png`, with
lettered on-curve controls and tangent handles, plus a color legend for all
four Bézier segments. The implementation reuses configuration 2, `petal2()`
and `draw_curve()` from the existing plotting program. It retains continuous
cubic geometry, the four colors, symmetry axis and transparent background.

The new [generator](../tools/plot-flora-bezier-annotated.py) labels the four
anchors **O, P, Q, P′** with filled circles and the eight tangent handles
**U, A, B, V, V′, B′, A′, U′** with open squares. These editorial labels preserve
the existing analysis's A/B handle convention; a prime denotes reflection in
the vertical axis. Each legend entry gives its segment's endpoints and handles:

| Segment | Start | First handle | Second handle | End |
| --- | --- | --- | --- | --- |
| Bézier 1, teal | O | U | A | P |
| Bézier 2, orange | P | B | V | Q |
| Bézier 3, plum | Q | V′ | B′ | P′ |
| Bézier 4, blue | P′ | A′ | U′ | O |

```sh
python3 tools/plot-flora-bezier-annotated.py
```

This writes `dist/flora-analysis/figures/01-grammaire-bezier-annotee.png`
(6300 × 4200 pixels, 600 dpi) and a companion vector PDF. The output directory
is resolved relative to the script; `--output-dir` and `--dpi` may override
the defaults. Dependencies are unchanged. The original exports are retained.

Validation: generated both files from `/tmp` using the script's absolute path;
compared all four rendered cubic paths exactly with the original model's
controls; checked closed joins, all twelve point labels and text bounds.
Inspected the final PNG and a rasterized PDF for legibility and clipping.
Verified PNG dimensions, 600 dpi metadata and RGBA transparency, and confirmed
the original PNG still matches the SHA-256 in its existing export manifest.
The symmetry axis stops short of the centered O/Q labels to avoid crossing text.
