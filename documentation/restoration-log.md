# Flora Calendar restoration log

## 2026-10-01 — Request and initial inspection

The user requested restoration of John Maeda's Java artwork at
<https://maedastudio.com/1997/cal3/index.php?category=all&next=exists&prev=exists&this=flora_calendar>,
using the `reactivate-maeda-java` skill, stopping when a functional C++11
version is available with a launch shell script at the repository root.

The repository initially contained only the GitLab starter README. Both the
working tree and index were clean. There were no applicable AGENTS.md files.

Implementation decisions: preserve downloaded originals and provenance before
porting; inspect and cross-decompile the actual applet; build a Java reference
only as needed for fidelity comparisons; implement the native version with SDL2.
Stop at the runnable native application, without installers, JVM bundling, web
ports, or publication. Use local milestone commits as instructed by the skill;
do not push.

The web reader could not open the supplied URL. Recovery proceeds with `wget`
and saved HTTP response headers. Homebrew provides Java, CMake and SDL2; the
macOS Java registry does not list a JVM, so use the available Java executables
directly rather than `/usr/libexec/java_home`.

## 2026-10-01 — Recovery and cross-decompilation completed

The saved HTML explicitly identifies Calendar #3 “Flora”, `cal2.class`, and a
400 × 400 surface. The codebase is historical HTTP/www; downloads use the
working HTTPS host from the supplied URL. All 29 archived files (page, six
classes, 22 GIFs) have provenance and hashes in `archive/manifest.jsonl`.
The class dependency closure has no unresolved application references.
`javap -c -p -verbose` output is retained for each class.

CFR 0.152 and Procyon 0.6.0 agree on the active rendering and interaction logic.
Both reconstruct `Ctm`'s integer fixed-point Bézier subdivision and the different
float/integer easing arithmetic. Bytecode confirms integer truncation in
`i * 360 / 14` and in `eint`, and a release-triggered morph (not mouse-down).
Unused calendar tables do not determine the displayed date: it reads local
month/day each frame. There is no random input or audio dependency.

Eight presets are defined, although the capacity is fourteen. The petal loop
is `1 <= i < 14`, hence thirteen petals. Rotation takes ten seconds; the
original worker sleeps five milliseconds after drawing. Morphs last 2000 ms
and start when first sampled. Rapid releases use the interpolator's cached
state, including its unusual `next()` assignment to the target.

The 22 GIFs are single-frame and fully opaque; none declares transparency
(`evidence/assets.json`). Preserve those pixels, including black backgrounds;
do not infer a color key from a corner pixel. All images decode successfully.

The neighboring `maeda-recreation-calendar2` project was inspected as the skill's
case study. The recovered main class matches its recorded hash. Its C17 port
was reviewed for context, but this project will use a fresh C++11 model with
RAII, embedded original pixels and independent comparisons against Java.

Next: create a small Java reference harness from the CFR copy, with controlled
clock/date and polygon capture. This is validation support rather than a full
Java distribution, so Gradle/JVM packaging is outside the requested endpoint.

## 2026-10-01 — Java reference verified; user refinements

A Java 21-targeted reference builds and runs on OpenJDK 25.0.2. Headless fixture
rendering covers all eight presets, the wrap, center/medium mouse positions,
transition interruption, double release and dates October 1, December 31 and
February 29. A real Swing window also opened, animated and closed successfully.
`run-java.sh` at the root now launches it, as subsequently requested by the user.

The Java reference keeps CFR's drawing, geometry and interpolation, replacing
Applet/unsafe worker threads with an EDT-owned JPanel, a five-millisecond Swing
timer and cached painting. The date uses LocalDate; resources are packaged in
the JAR. Clock samples are coherent per frame, anchored to wall time then driven
by monotonic elapsed time. A BufferedImage permits deterministic capture.
These are documented adaptations, not historical execution screenshots.

The user requested vendored STB for image loading, with PNG conversion allowed
if needed, and explicitly requested persistence of that preference in the Maeda
skill. The initial native pixel-array conversion is being replaced before its
first build: embed the original GIF bytes and decode with vendored `stb_image`.
No PNG conversion is needed because all 22 GIFs are static. This preserves
standalone resource lookup and makes STB the actual runtime decoder.

Updated `/Users/fra/.codex/skills/reactivate-maeda-java/SKILL.md` and its
`references/cpp-sdl.md`, using skill-creator. `quick_validate.py` passed. These
skill files are external to this repository and are not included in its commits.

## 2026-10-01 — Native implementation and final validation

Implemented a separate C++11 model, fixed-point curve subdivision, software
framebuffer, RAII SDL window/renderer/texture lifecycle, live local calendar,
mouse sizing and release-triggered transitions. The historical constants,
integer angle division, cached interpolator behavior and layer order are kept.
Disabling fused multiply-adds gives exact polygon and color traces against the
Java reference for all eighteen captured states.

Vendored unmodified `stb_image.h` 2.30 and its license at upstream commit
`2c980bb59875b0d32144a71867fbdebb2f77cd20`, with SHA-256 hashes. The generator now
embeds original compressed GIF bytes; STB decodes them once at runtime into
owned C++ vectors. An independently decoded Java atlas confirms exact pixel
identity for all 22 GIFs. No conversion or color-key substitution is used.

The first center-sampled scanline rasterizer differed from AWT by up to 0.944%
of pixels. Testing integer scanlines reduced this to at most 0.635625%. Exact
coordinates/colors remain mandatory; residual pixel coverage differences are
restricted to the immediate vicinity of contours. Full results are saved in
`evidence/comparison.json`; selected C++ captures are in `reference/cpp/`.

During sanitizer validation, an SDL startup abort produced the crash report
the user pasted into the conversation. Its executable UUID matched the test
binary. The old SDL2 dylib's install name resolved through Homebrew's replacement
`sdl2-compat` alias, rather than the selected classic SDL2 library. Linking the
classic static target corrected the substitution. The launcher now detects
that installed library and selects it automatically without global changes.
The corrected release and AddressSanitizer/UndefinedBehaviorSanitizer builds
passed both fixtures and real-window tests. Details and reproduction commands
are in `documentation/validation.md`.

Final scope: functional C++11 and Java launchers at the repository root;
offline embedded resources; archives, analysis and reproducible comparisons.
Both launchers work from another directory, and the native executable also
runs alone from a temporary directory with spaces. No publishing or packaging
was performed. Windows/Linux remain prepared in CMake but untested.

## 2026-10-01 — User requests external original assets for all ports

The user clarified that ports should always load original asset files, or
faithful conversions to a standard format, and asked to persist the preference
in the Maeda skill. This supersedes the earlier embedding implementation.

Both versions now load external `assets/ims/*.gif` files beside the executable
or Java JAR. Builds copy the unmodified files from `archive/assets/ims/`;
no conversion is needed for Flora. Native STB uses `stbi_load()` and
`SDL_GetBasePath()` for paths independent of the working directory. Java uses
the JAR location. Removed the generated GIF header and its generator.

Updated the skill's preservation invariants and its native and Java resource
guidance to require original/standard-format resource files separate from code
and binaries. The skill validator passed. These edits are outside this Git
repository, in `/Users/fra/.codex/skills/reactivate-maeda-java/`.

Validation confirmed byte-identical copies of all 22 original assets in both
runtime layouts and unchanged results for all eighteen image/geometry cases.
Both applications also rendered from temporary installations containing spaces
and Unicode, launched with an unrelated working directory. Removing or corrupting
a copied GIF caused a clear error naming that asset in each application. The
Java JAR contains no GIF entries. Native GUI/CTest and the Java window smoke
test passed; `tools/validate.py` records the resource checks in
`evidence/comparison.json`. Existing reference images remain unchanged.
The updated native build also passed fixtures and CTest with AddressSanitizer
and UndefinedBehaviorSanitizer enabled.

## 2026-10-01 — User requests a ready-to-upload WASM version

The user now requests a WebAssembly port with a copy of the original HTML,
superseding the earlier stop-at-C++ scope. Reuse the verified C++11 model and
vendored STB decoder. Keep all 22 GIFs as separate, unchanged files fetched
from the static package before C++ starts; no generated media arrays or packed
asset bundle. Recover the original page's CSS and decorative GIFs with hashes.

Implementation decisions: a browser-specific SDL adapter driven by animation
frames, a minimally adapted copy of the archived page, and a self-contained
directory plus ZIP under `dist/wasm/`. Preserve the archived HTML unchanged.
Pin the Emscripten toolchain locally without changing the user's shell setup.
Validate the extracted package over HTTP under a nested URL, including original
resource identity, deterministic frames, interaction and asset-load errors.
Publication itself is outside this request.

## 2026-10-01 — Static WASM package verified

Recovered the original CSS and Maeda Studio banner unchanged; both are added
to the provenance manifest. `/white.gif` returned HTTP 404. Its only role in
the page was two 125 × 1 spacers, now represented by CSS with the failed response
preserved. The build generates an adapted page from the archived HTML, retaining
the tables, prose, title, credits, local stylesheet and banner. An unchanged
copy is included as `original-page.html`; changes are detailed in
`documentation/wasm.md`.

The pinned Emscripten 4.0.23 / SDL2 2.32.8 build shares the C++11 model and STB
decoder with native. The browser fetches the 22 separate original GIFs into
MEMFS before `main`, then renders through SDL software/Canvas 2D on animation
frames. No image conversion, packed asset archive or WebGL dependency is used.
The root `build-wasm.sh` creates the static directory and ZIP; `run-wasm.sh`
serves them locally and was verified from `/tmp`, including the WASM MIME type.

Initial browser checks caught two SDL integration details: window creation
changes the document title, and SDL2's event backend registers against the
literal `#canvas` selector. Both were corrected. Deterministic rendering alone
had passed even when input was not connected; actual mouse/touch tests exposed
the second issue. Browser-event coordinate assertions account for fractional
canvas placement; all rendering comparisons remain exact.

The extracted ZIP passed validation on Google Chrome 154.0.8037.58 and Firefox
155.0 on macOS arm64. All 18 canvas frames and geometry traces match native
C++ exactly; the 22 decoded GIFs match its atlas. Animation, motion, release,
right-click, touch at device scale 2, CSS scaling, browser-local dates,
missing/corrupt resources and local-only loading under a nested Unicode URL
passed. Package hashes and originals were verified. See
`evidence/wasm-validation.json` and `reference/wasm/preset3-page.png`.

The optional Playwright WebKit 2251 runtime crashed with a bus error before
opening a page on this Mac. Safari/WebKit and physical mobile devices are not
claimed as tested. Native CTest and the window smoke test passed, and the full
Java/C++ comparison retained its previous results; its archive inventory now
checks 31 original files rather than 29.

Extended the English Maeda skill with the actual WASM workflow, using
skill-creator, and synchronized all nine skill files into
`/Users/fra/dev/ai-skills-vault/reactivate-maeda-java/`. Both skill validations
passed and the copies are byte-identical. Updated the vault's existing skill
listing. These external files are not part of this project's local commit.

The completed deliverable is `dist/wasm/flora-calendar/` and
`dist/wasm/flora-calendar.zip`, with deployment instructions, original provenance,
build identification, library notices and file hashes. No upload was performed.

## 2026-10-02 — Source fidelity becomes a primary restoration requirement

User request: a new C++ proposal must remain as close as possible to the
recovered Java code, retaining readable correspondence and evidence of artistic
intent. The disappearance of `addval()` in earlier native ports is a concrete
failure of that documentary requirement, despite successful behavior checks.
The user also requests a high-priority update to the Maeda skill.

Implementation decision: add `native-cpp-faithful/` and a separate launcher;
preserve earlier variants for comparison. Translate the recovered classes and
methods with their names and call structure, isolate host services, and record
all necessary deviations. CFR is the primary reconstruction baseline; Procyon
and archived bytecode resolve ambiguities. Decompiled code is not original
source. Keep original GIFs external. Validate structure as well as numeric
state, geometry, rasterization, resources and the SDL host.

The installed skill now prioritizes source correspondence over architectural
rewrites and optimization, and requires a method map and deviation record.
Its clock guidance no longer implicitly overrides the fidelity requirement.
The unrelated untracked artistic-analysis document is left untouched.

## 2026-10-02 — Source-corresponding C++ proposal validated

Implemented all six recovered classes with 64 explicitly decompiled
methods/constructors, including `addval`, `mvector`, the double initialization,
unused Ctm helpers and easing state fields. The primary comparison is now a
fresh CFR-based Java oracle with narrowly identified test instrumentation;
geometry tests additionally execute the original archived `Ctm.class`.
`documentation/cpp-faithful-port.md` maps every method and records platform,
ownership and numerical adaptations with their observable limits.

Language-level checks required explicit Java argument sequencing, double
trigonometry before the original float casts, wrapping int/long arithmetic and
signed fixed-point shifts. An initial source conversion incorrectly used smart
pointer dereference for allocation reset; compilation caught it. Review also
caught a CLI translation accidentally assigning the time argument as a snapshot
filename; the corrected behavior has a regression check. These were porting
errors, not changes to the recovered logic.

Decision: retain the original Ctm stack boundary behavior with checked C++
access, including exceptions at invalid depths, rather than silently fixing a
recovered oddity unused by Flora. Live time samples remain at the original
wall-clock call sites. SDL owns drawing and termination on the main thread;
`IdlePanel` retains its lifecycle entry points and 5 ms delay field. No claim
of historical thread scheduling or exact AWT rasterization is made.

Both release and ASan/UBSan full suites pass: 1,228 exact numeric/state samples,
119 exact geometry/color traces, original Ctm bytecode probes, all 22 decoded
GIFs, archive hashes, resource relocation and error paths. Maximum measured
raster difference is 0.635625%, confined to contours. CTest and real Cocoa-window
smoke tests pass for both builds, including 450 frames, injected mouse events,
focus loss, resize, minimize/restore and quit. The root launcher works from
`/tmp`; captures were inspected and preserved with provenance. Tested on macOS
arm64 only. See the release and sanitizer JSON reports under `evidence/`.

The installed Maeda skill update also covers the Java guidance and UI prompt;
its validator passes. The skill now explicitly ranks source fidelity above
unnecessary modernization and requires both method correspondence and behavioral
checks. Its four modified files live outside this repository. No publication
or changes to the existing port implementations were needed.

## 2026-10-02 — Replace WASM with the source-corresponding C++ core

User request: the existing WASM port must compile the sources from
`native-cpp-faithful` and replace the previous WASM version. The existing web
entry point, launch/build commands and distribution paths remain the delivery
surface. This supersedes the previous browser model based on `native-sdl2`.

Implementation decision: compile the recovered six classes and their shared
host adapter directly, retaining the existing STB/resource loader. Replace the
browser's `Calendar` calls with `cal2`/`cal2panel` and `IdlePanel` entry points.
Keep live clock reads in the shared source rather than injecting a timestamp
per browser frame. Update package provenance and browser validation to name and
compare against the faithful native core. Preserve historical captures; new
captures will identify this replacement explicitly.

## 2026-10-02 — Faithful WASM replacement packaged and verified

WASM now compiles the six recovered classes and shared host code directly from
`native-cpp-faithful`, without modifying those sources. `native-sdl2` supplies
only its existing resource loader and STB decoder. Browser input dispatches
through `cal2`/`IdlePanel`; drawing calls `run`/`redraw`. The browser-specific
per-frame monotonic timestamp has been removed: the shared code retains its
wall-clock read sites, and `drawdate` reads the browser-local civil date.
Visibility callbacks call `hide`/`show`, clear stale button state and suppress
hidden drawing. The unavoidable RAF scheduling adaptation is documented.

The existing distribution directory and ZIP have been regenerated in place.
Package provenance now records the actual compiled source list and hashes
from CMake, with `native-cpp-faithful` identified as the artwork source. The
validator checks this identity and rejects the old model, even though many
outputs would look identical. Fixture hooks are restricted to explicit test
mode to keep them from freezing the live shared clock.

Chrome 154.0.8037.95 and Firefox 155.0 passed against the extracted replacement
ZIP under a nested URL with spaces/Unicode: all 18 actual canvas frames and
geometry traces are identical to freshly built faithful native output, all
22 decoded GIFs match, and package/original/source hashes pass. Mouse press,
release, right button, CSS scaling, touch at device scale 2, browser-local date,
missing/corrupt resource errors, and original panel state pass. Injected
visibilitychange signals verify suspension, button clearing and resumption;
physical tab throttling and historical applet cadence are not inferred from
that test. New captures preserve their provenance without overwriting the
previous WASM reference. Safari/WebKit and physical mobile devices remain
untested for this replacement. See `documentation/wasm.md` and the updated
`evidence/wasm-validation.json`. No upload was performed.

The three native CTest checks also pass after the browser adaptation. A final
integrity check confirms that the distribution directory and ZIP are identical
to the package tested by both browsers and still match the current source hashes.

## 2026-10-02 — Matplotlib explanation requested

User request: write a Python program producing a Matplotlib visual table that
demonstrates `flora_calendar_artistic_code_analysis_EN.md`, using formulas from
`source/cfr`. The supplied analysis is an existing untracked user file and will
remain untouched and outside the implementation commit.

Implementation decision: create a French explanatory plate with petal controls,
the eight configurations, angular detour, intermediate shapes, easing, drawing
order, pointer scaling, date occlusion and integer curve subdivision. Read the
configuration literals from CFR at runtime and document translated formulas
with method/line references. Export standalone PNG, SVG and PDF files and a
machine-readable parameter/provenance record under the ignored `dist/` tree.
This is an analytical visualization, not an additional restoration port.

Source findings: `petal()` uses integer division in `i * 360 / n`, loops over
1 through 13 with `n = 14`, and blends each color with black using float
arithmetic and truncation. `eint.val()` truncates its signed quotient before
adding the destination; it must not be replaced by rounding the final real
interpolation. `Ctm` rounds transformed control points using Java's cast of
`value + 0.5f`, then subdivides in 16.16 fixed point. These details matter to
an explanation grounded in the recovered implementation.

## 2026-10-02 — Matplotlib plate generated and validated

Completed `tools/plot-flora-analysis.py`: a French 22 × 25 inch plate with nine
visual experiments and the complete eight-configuration table. It reads CFR
parameter literals and relevant constants, translates float32 easing and
geometry plus integer color/coordinate interpolation, and exports PNG, SVG,
PDF and JSON provenance to `dist/flora-analysis/`. The calendar example loads
the original external digit GIFs and fixes October 2 as its illustrative date.
The root README and `documentation/flora-matplotlib-analysis.md` give commands,
the analysis-to-panel mapping, formulas, numerical details and limitations.

Implementation choices: smooth Bézier paths isolate the drawing grammar and
the comparison with a hypothetical shortest angular path; flower panels use
the translated integer/fixed-point Ctm polygons. The source's additional full
handle revolution is preserved. The tool is explicitly an analytical plate,
not a new application port or evidence of original authorial intent.

`tools/validate-flora-analysis.py` executes the existing instrumented CFR Java
oracle and compares 16,008 complete transition states (176,088 exact scalar
comparisons) and 77 frames containing 1,001 exact polygon/color comparisons.
All passed. It also exported PNG/SVG/PDF/JSON headlessly from another working
directory into a path containing spaces and Unicode. The default PNG is
3520 × 4000 pixels and the complete plate was visually inspected. The report
is `evidence/flora-analysis-validation.json`. Matplotlib 3.10.8, NumPy 2.3.5
and Python 3.14.7 were used on macOS arm64.

Scope limits: fixed common clocks and uninterrupted transitions; no claim of
historical cadence, AWT-identical rasterization or general Java overflow outside
the bounded examples. The optional interactive window was not exercised.
Generated exports remain under the existing ignored `dist/` directory. The
user's untracked English analysis is unchanged and excluded from the milestone
commit; only this implementation, documentation and validation report are added.

## 2026-10-02 — Circular reference requested for the analytical plate

The user requested an additional Bézier diagram in a "nominal" configuration
that draws a circle, suggesting it might be exact. Decision: add a circular
reference directly beside the existing petal diagram, using the same four-curve
grammar and clearly identifying the parameters as an educational construction
absent from the eight CFR presets. Keep the existing demonstrations.

The classical quarter-circle construction has handle ratio
`kappa = 4 * (sqrt(2) - 1) / 3`. In Flora's parameterization, choose
`a = b = c = g = kappa * R`, `d = pi/2`, `e = f = R`, and `h = 2R`.
Polynomial cubic Béziers approximate, but cannot exactly trace, a nonconstant
circular arc. The new diagram will show both the control geometry and the
small radial error before Java float32 rounding and Ctm discretization.
The construction was cross-checked with Spencer Mortensen's primary exposition,
<https://spencermortensen.com/articles/bezier-circle/>; its standard construction
is used, not the different optimized approximation discussed later in that text.

## 2026-10-02 — Circular reference added and verified

Added panel 01 bis beside the existing petal diagram, showing the four colored
curves and handles, a trigonometric circle overlay, the center/radius, parameter
mapping and a small radial-error graph. The nominal example uses `R = 150`;
its classical ideal cubic maximum error is `0.0002725300074275516 * R`, or
approximately 0.027253% of the radius. It remains visibly distinguished from
the eight recovered presets and is recorded separately in the provenance JSON.

The existing panel identifiers are preserved. The plate is now 22 × 27.5 inches
(3520 × 4400 at default PNG resolution), with the configuration table beside
the numerical-texture panel. PNG, SVG and PDF were regenerated and the complete
layout inspected. The README and formula documentation describe the added
reference and why an ordinary polynomial cubic cannot exactly trace a circle.

The validation suite passes: all previous 16,008 numeric states and 1,001
polygons still match CFR Java. Added mathematical checks confirm cardinal
anchors, joined endpoints and tangents, circle contact at arc midpoints, the
nonzero radial maximum, and agreement of the constructed parameters through
`petal2()` with the ideal controls within float32 precision. All export formats
also pass the existing headless/outside-repository checks at the new dimensions.
No source presets or original assets were changed.

## 2026-10-02 — Separate transparent figure exports requested

User request: export each graphic without its caption as a separate transparent
high-resolution PNG. Implementation decision: export the ten graphical panels
at 600 dpi, with one file per panel, including the circular reference. Remove
panel titles, subtitles, explanatory footnotes and plot legends; retain axis
labels, ticks, control-point labels and the intrinsic identifiers/time labels
that make the graphics readable. The parameter table is not a graphical panel.

Reuse the actual Matplotlib artists rather than crop or enlarge the existing
PNG. Make figure and inset-axis backgrounds transparent, preserve artwork colors
and original GIF transparency, and frame exports around the graphical content.
Provide a reproducible command, an index of dimensions and a ZIP containing all
ten PNGs for convenient retrieval. Existing composite exports remain available.

Inspection found that the archived digit GIFs have no alpha channel and use
opaque black backgrounds. Transparent exports therefore unmatte temporary copies
using the maximum RGB channel as opacity, retaining the original appearance
when composited back onto black (within one 8-bit RGB level). This is confined
to the digit artists; original media and the dark petals are not modified.

## 2026-10-02 — Transparent high-resolution figures delivered

Added `--panels-only`, `--export-panels` and `--panel-dpi` to the existing
plotting program. Ten PNGs are generated at 600 dpi under
`dist/flora-analysis/figures/`, with a dimensions/hash index and the ZIP
`dist/flora-analysis/flora-figures-transparentes.zip`. Their longest dimensions
range from 2,149 to 3,733 pixels. All are RGBA with transparent margins and both
transparent and opaque pixels; the final ZIP integrity check passed.

The export renders the existing Matplotlib artists directly, temporarily
hiding captions/legends and making canvas backgrounds transparent. Figure
content is framed independently of the removed captions. Internal axes,
control-point labels and comparison identifiers remain; petal-number labels
use dark ink for legibility. Calendar digit copies are unmatted while original
assets remain unchanged. All temporary artist changes are restored afterward.

The updated validator passes the prior 16,008 exact Java numeric states and
1,001 polygon comparisons, circular-reference checks and standard exports. It
also checks all ten transparent outputs, dimensions/DPI/hashes, ZIP payloads,
clear borders and digit recomposition over black. The final 600 dpi exports
were separately checked and visually reviewed on a checkerboard; the numbered
flower was also inspected against a light background. The README and usage
documentation include reproduction commands. Generated images and ZIP stay
under the existing ignored `dist/` tree.

## 2026-10-02 — Origin of faceted export contours documented

After asking about the approximate-looking edges in panel 06, the user requested
that the explanation be documented if not already present. Existing notes
described the Ctm polygons and rounding, but did not explicitly connect the
visible facets to the unchanged 400 × 400 logical geometry at 600 dpi or record
the plotting choice `antialiased=False`.

Expanded `documentation/flora-matplotlib-analysis.md` with those two distinct
causes, the difference between raster density and geometric precision, and the
limits of enabling antialiasing alone. A short README note links directly to
the explanation. The documentation distinguishes the current polygonal flower
exports from a possible continuous-Bézier illustration mode, which has not been
implemented. This request changes documentation only; no rendering or exports
were altered. Checked the explanation against the Python functions and the
previously inspected CFR methods; `git diff --check` passed. No numerical or
rendering tests were rerun for this documentation-only change.

## 2026-10-02 — Visual-analysis workflow requested for the preservation skill

User request: extract the process developed here into the artwork-preservation
skill: analyze the graphics code from the Java decompilation closest to the
original work, identify revealing visual experiments, and generate PDF/PNG
study sheets. The installed target is `reactivate-maeda-java` under the user's
Codex skills directory, outside this Git repository.

Decision: add a concise workflow and discovery/routing guidance to its
`SKILL.md`, with a focused supporting reference and aligned UI metadata.
Generalize the method rather than copy Flora's fixed layout or parameter model.
Preserve the distinctions between evidence and interpretation, between a
constructed reference and recovered presets, and between continuous geometric
illustration and historical discretization. Require programmatic Python figures
for this analytical workflow and document export provenance and meaningful
validation. The project's figures and the user's original analysis remain
unchanged; the repository log records the skill update.

## 2026-10-02 — Visual-study method integrated into the installed skill

Updated the installed `reactivate-maeda-java/SKILL.md` with a five-part workflow:
establish source evidence, write the artistic analysis, choose revealing visual
experiments, generate from source-derived calculations in Python/Matplotlib,
and export/verify PDF and PNG. Discovery text now covers artistic code analysis
and visual study sheets as well as restoration. Existing porting and preservation
instructions remain in place; analysis requests do not imply creating a port.

Added `references/visual-code-analysis.md` with the source-to-claim evidence
chain, a mechanism-to-figure selection guide, arithmetic fidelity, constructed
comparisons, renderer choices, transparent exports and appropriate validation.
It preserves the lessons about angular detours, authorial-intent limits and
faceted high-DPI graphics without imposing Flora's constants or layout on other
works. The UI description/default prompt in `agents/openai.yaml` now include
analysis, while keeping the same skill identity and invocation policy.

The skill creator's `quick_validate.py` passes. Checked all local Markdown
references, YAML interface fields and whitespace, reviewed the before/after
entrypoint and UI diffs, and read the supporting guide for consistency with
analysis-only requests, figure requests and the existing preservation workflow.
No new plotting code or figures were generated for this instructions update.

The three skill files are installed under `~/.codex/skills/reactivate-maeda-java/`,
which is not a Git repository. The local Flora commit records this update in
the project journal only; it does not version the externally installed skill.

## 2026-10-04 — Remove the shortest-path comparison from the visual study

User request: remove the hypothetical shortest angular path from panels 03
and 04, then regenerate the PDF and isolated PNG figures. The comparison was
confusing because it was introduced for explanation and is not a transformation
that the applet's mouse inputs select.

Removed the alternate endpoint, curve and row from the plotting program.
Panel 03 retains the actual unwrapped interpolation of the handle angle;
panel 04 now centers a single row of five states from the original transition
2 → 3. Updated both captions and the plotting documentation to describe only
that transformation. The mathematical model and rendering modes are unchanged.
Regenerating the complete plate and transparent exports together keeps the
PDF, PNG, SVG, individual figures and ZIP consistent.

Regenerated with `python3 tools/plot-flora-analysis.py --export-panels` and
visually inspected the rendered PDF, including the revised row, and both
isolated figures. The PDF text contains no shortest-path labels. Figure 03 is
3606 × 2162 pixels and figure 04 is 3697 × 760 pixels, both transparent RGBA
at 600 dpi. The existing validator passes all 176,088 scalar comparisons,
1,001 polygon comparisons and export checks. Its transparent-export checks
also pass on the final 600 dpi delivery, including clear margins, manifest
hashes and identical ZIP payloads. `git diff --check` passed.

## 2026-10-04 — Extract the Bézier and easing code for figures 01 and 03

User request: extract the Bézier and easing code behind figures 01 and 03 into
a Markdown document. Added `flora-figures-01-03-code.md` in French, with the
verbatim CFR `cal2panel.petal2()` and `efloat.val()` methods (outer indentation
removed), the corresponding plotting functions, parameter mappings, formulas,
source locations and a minimal example of the angle samples. The document
distinguishes the smooth figure geometry from Ctm's polygonal rendering and
the fixed-clock easing calculation from the applet's input/state management.
Linked it from the existing plotting documentation.

Checked all three Java blocks against the CFR files and compared the extracted
Python function/class syntax trees with the plotting program. Executed the
three Python blocks together: the example reproduces all 401 angle samples
exactly, and the Bézier controls match the plotting model. All document links
resolve and `git diff --check` passes. This is a documentation extraction;
the plotting code and existing PDF/PNG files are unchanged.

## 2026-10-04 — Follow the Bézier implementation through Ctm

The user clarified the extraction by asking whether `curveto()` belongs to
Java or to the artwork, and where the actual Bézier calculation occurs.
Confirmed that `cal2panel.ai` is an instance of the archived `Ctm` class:
`curveto()` transforms the controls and invokes the recursive `BCurve()`;
only the resulting polygon fill is delegated to Java AWT. The first extract
covered control construction but omitted this numerical implementation.

Completed `flora-figures-01-03-code.md` with the CFR `curveto()`, `BCurve()`
and `fill()` methods, the call chain, and a mathematical reading of the midpoint
de Casteljau subdivision. Cross-read Procyon's separate x/y midpoint calculations.
Documented the 16.16 representation, distance threshold and distinction between
the smooth figure 01 and Ctm polygon rendering. Provenance is stated as code
shipped with the artwork, without inferring personal authorship of each routine.

Verified all six Java blocks against the CFR files, checked every local link
and ran `git diff --check`. This addition changes documentation only; no
rendering or application code was modified.

## 2026-10-05 — Source-based questions about Flora's animation

User request: write a French Markdown document under `documentation/` answering
whether shape changes, their sequence, colors and the initial shape are fixed
or random, and explain the implementation level of rotation. Every answer must
cite decompiled source files and line numbers.

Read the CFR panel, transformation and interpolation classes, and cross-check
the relevant mechanisms against Procyon. The panel contains eight literal
shape/color configurations, advances their index on mouse release, and separates
the time-driven rotation of the whole flower from the interpolated angle of
the local Bézier handles. Check initialization through the double `mvector()`
call before documenting the initial state. This is a documentation-only task.
The pre-existing untracked English artistic analysis is outside this change.

Completed [the French source-based answers](flora-formes-couleurs-rotation.md).
The initial geometry and color are the first literal configuration: the double
`mvector()` call sets both interpolation endpoints to that configuration.
The initial orientation instead depends on the wall-clock phase. Explained
the separate local handle angle, the 10-second global rotation applied through
`Ctm` before subdivision, color interpolation and the 13 actually drawn petals.

Cross-checked all eight configuration literals between CFR and Procyon and
verified the three Java extracts against CFR after removing outer indentation.
Checked local source links and line anchors, palette line numbers, the numerical
handle-angle difference and the initial scale. All twelve decompiled files
match the cited Git baseline and contain no random-generator references.
The first excerpt-check command mishandled outer indentation; correcting the
comparison made all three unchanged extracts pass. `git diff --check` passed.
Application execution and port tests are not needed for this source-reading
document; no runtime or rendering changes were made.

## 2026-10-05 — Java and faithful C++ passage for comparison

User request: select a decompiled Java excerpt and its faithful C++ counterpart
that clearly illustrate the relationship between the languages, then explain
the comparison in a French Markdown document with source files and line numbers.

Selected `cal2panel.petal2()`: both methods retain the same ten body statements,
parameter names, arithmetic and four-curve construction. The comparison will
explain the visible syntax changes, Java reference-value passing versus the
C++ reference parameter, class-member access and the explicit double argument
to the C++ trigonometric functions. Use the existing faithful port, not a new
translation or a claim about the historical origin of the artwork's sources.
The existing untracked English analysis remains outside this change.

Created [the French Java/C++ comparison](flora-filiation-java-cpp-faithful.md)
with the complete CFR and faithful C++ `petal2()` methods, a statement mapping
and explanations of class scope/public access, inheritance, object storage,
`Graphics` platform substitution and trigonometric conversions. The document
distinguishes preserved calculation steps from cross-platform bitwise identity.

Verified both twelve-line excerpts verbatim after removing outer indentation.
Applying only the documented syntax substitutions to the Java block reproduces
the C++ block exactly; both contain ten body statements. All source links and
line anchors resolve, and all cited source files match the recorded commit.
Cross-read the Procyon counterpart. `git diff --check` passes. This is a source
comparison only; application builds and rendering tests were not rerun.

## 2026-10-05 — Compact Mermaid flow of the original applet

User request: create a French Mermaid diagram of the original Java application's
initialization, user interactions, calculations and rendering, with a roughly
square layout, saved as a Markdown file under `documentation/`.

Trace the CFR control flow, cross-check the Procyon loop, and retain the
distinction between AWT event handling and the independent drawing thread.
Show fixed shape/color selection on release, time-based interpolation/rotation,
the actual 13-petal loop and the Ctm-to-AWT drawing chain. Use the installed
Mermaid CLI to check syntax and inspect the layout before saving the final
diagram. Existing user PDFs and the untracked English analysis are unrelated.

Created [the French Mermaid flow](flora-flux-application-originale.md), with
initialization and mouse events stacked in the first column, loop preparation
in the second, and petal construction/rendering in the third. The final node
explicitly returns to block 3 after sleeping, avoiding a long outer return
arrow. The first rendered draft was too tall; the revised diagram has a
1419.1 × 1303.0 SVG viewBox (width/height 1.089). All group titles, labels and
arrows were visually inspected in the final PNG generated by Mermaid CLI
11.14.0. Preview files remain in the temporary directory; the deliverable
is the requested Markdown with an editable Mermaid block.

The accompanying notes preserve first-sample interpolation timing, the
constructor's thread-start ordering, the direct-drawing fallback, rendering
order, nominal sleep versus actual frame rate, and the omitted hide/show/stop
and interrupted-loading branches. All 23 source links and line anchors were
checked against the recorded Git commit. The original sources are unchanged;
`git diff --check` passes. No application runtime tests were needed.

## 2026-10-05 — Mermaid overview for non-programmers

User request: create a second version of the flow diagram for non-programmers,
with less detail. Keep the French Markdown format, documentation destination
and roughly square layout established in the preceding request.

Prepare a separate document with everyday language, fewer stages, and no
function names in the diagram. Preserve the essential distinction between
continuous animation and mouse-controlled size/shape changes, plus the fixed
initial form and ordered shape/color sequence. Leave the detailed version and
the user's untracked PDF exports unchanged; render the simplified Mermaid
diagram to check layout and legibility.

Created [the simplified French overview](flora-fonctionnement-version-simple.md)
with eight boxes in three groups: startup, the viewer's gestures and continuous
animation. Larger text and two columns replace the detailed three-column flow.
The short explanation distinguishes movement from clicking, states the
approximately two-second transition and the eight fixed shape/color pairs,
and links to the technical version and four CFR source references.

Rendered and visually inspected the final Mermaid SVG/PNG with the installed
CLI: viewBox 782.03 × 767.00, width/height 1.020. All five Markdown links resolve
and their targets match commit `30d4002fda70e433ba23a54a2bca7df1b2dc2133`.
`git diff --check` passes. Only the new Markdown and this log are changed;
rendered previews remain temporary, and no application code or tests changed.

## 2026-10-05 — Readable bytecode counterpart of petal2

User request: produce a readable Markdown file under `documentation/` showing
the Java bytecode corresponding to `cal2panel.petal2()`, alongside the supplied
CFR reconstruction and the independent Procyon counterpart.

Read the archived `cal2panel.class` directly with the installed `javap` 25.0.2.
The method retains a `LocalVariableTable` with all parameter/local names and a
`LineNumberTable` referring to the unavailable historical source. Its code is
165 bytes long. Prepare a French annotated disassembly with source-to-offset
mapping and an explanation of the operand stack, preserving every instruction
and constant-pool reference. No recompilation is needed to obtain this evidence.
Existing untracked documents and PDF exports are outside the change.

Created [the French annotated bytecode document](flora-petal2-bytecode.md).
It includes the full CFR method, a line-to-offset mapping, the 14 named local
slots, all 102 bytecode instructions, an operand-stack walkthrough for `ax`,
and commands to reproduce the extraction. Recorded the class SHA-256, preserved
conversion order and call counts, and distinguished historical debug line
numbers from the CFR/Procyon line numbers. Linked the official javap manual and
JVM instruction specification for the reading conventions.

Compared every instruction offset, opcode and operand with both a fresh javap
disassembly and the existing archived evidence. Verified the Java excerpt
verbatim after removing outer indentation, all ten source group annotations,
the method metadata, the 14 local names, resolved constant-pool references,
the class hash and all five local links/line anchors. Both documented shell
commands execute successfully. Corrected a prose line-break typo during the
final review; `git diff --check` passes. No application runtime tests are needed
for this documentation-only extraction.

## 2026-10-05 — Extract cal2panel's constant pool

User request: extract the constant pool containing method and variable names,
following the discussion of `petal2` bytecode and local-variable slot indices.
Continue the established French Markdown format under `documentation/`.

Extract the complete pool directly from the archived `cal2panel.class`, retain
its original indices, and explain the references used by `petal2`. Show how
local-variable debug metadata links local slots to name strings in the pool;
these two index spaces must remain distinct. Preserve the archive and existing
untracked user documents. No recompilation or application changes are needed.

Created [the French constant-pool extraction](flora-cal2panel-constant-pool.md)
and linked it from the annotated bytecode document. It preserves all 520 entries
(indices 1–522, with reserved slots 259 and 263 after the two Long constants),
explains the Math.cos and ai reference chains, and maps all 14 petal2 local slots
to their actual name and descriptor indices. Includes the original resolved
LocalVariableTable, class SHA-256 and a reproducible javap/awk command.

Verified that the complete pool matches both fresh javap output and the archived
evidence exactly. An independent binary read of the class confirmed the pool
count, reserved slots, cos/ai reference chains, and every name_index and
descriptor_index in petal2's LocalVariableTable. The extraction command runs
successfully and all local links/line anchors resolve. Reviewed the explanatory
text and checked whitespace. No runtime or rendering code changed.

## 2026-12-14 — After Flora studio commission

The user asked for a snapshot of the current project, excluding files above
95 MB, followed by the separate experiment in [the commission](extrapolation.md)
and material for an article. Snapshot `c04a48a` preserves the eight new
analysis and commission files. No outgoing Git blob exceeds 95,000,000 bytes.
HTTPS push to the configured Framagit remote under `Astrofra` requires a
credential unavailable in this session. The existing remote head matched the
local tracking ref, and a non-interactive SSH check found no accepted key.

The Java reference supplies the eight presets through `doinits()`/`addval()`,
the four mirrored cubics through `petal2()`, and the display operations through
`Ctm`. The second and third presets store `2.52134` and `-3.84251` radians.
`efloat.val()` and `eint.val()` follow cubic ease-out over 2,000 ms; the
integer values use a different rounding order. `petal()` draws thirteen
polygons with integer slot angles and index-dependent shading. `redraw()`
maps pointer distance to scale. The studio will call the Java renderer and
use a fixed pointer for controlled comparisons.

First pass: parsed the preset literals from CFR and plotted the reconstructed
continuous cubic outlines in four provisional contact sheets. The 2 → 3
single petal showed two side loops while the whole flower mostly showed a
broken outer rim. Tested extrapolating 5 → 7 and 7 → 8. The latter narrowed
into a regular set of spokes and clipped at the fixed study scale. Kept 5 → 7,
where the dark space between copies opened before a broad green rim formed.
The two mirrored lower curves touch at approximately `u=1.150269`; just above
the threshold they cross the axis twice, delimiting a seam with measurable
length. This accidental seam suggested carrying a distance from one petal's
contour to the following petal's origin. The first hand-off trials produced a
ring, so the second pass will progressively turn the hand-off into a line.

Implemented the separate Java studio in `desktop/src/studio/java/`. The
reference panel supplies the actual 2 → 3 sequence, its palette and the empty
calendar background. The experimental modes share the reference `Ctm` and
`blend()` paths, supply continuous cubic controls and bound coordinates before
16.16 subdivision. The calendar launcher builds its original entry point.
The studio offers whole flowers, isolated petals, a continuous detail, manual
scrubbing, an eighth-speed toggle and a return to the live reference.

The second pass kept three specimens after inspecting the rendered contours.
The axis detour makes the symmetry-axis retracing exact at `u = 0.5`. At
`412.598948032 ms`, 13 submitted fills change zero calendar pixels. The
height-exchange route gave an alternate silhouette with the same endpoints.
The outward search brackets split contact and release at `1.150269352792` and
`1.841982950766`. The early spatial chain made a familiar ring. Straightening
the hand-off and turning the copies into register produced a row of parallel
folds while preserving the ordered green shades and the fixed view scale.

[The studio note](after-flora.md) links to the three final plates, the contact
film and the still manifest. The plotting script lays out actual Java PNGs.
Reviewed the Poppler-rendered PDF and adjusted the relay page after finding an
overlap in the first export. Checked the normal and slowed contact sequence.
The headless studio verification checks both endpoints of both detours, the
zero-pixel frame, the thirteen submissions and both sides of each contact.
Compared 19 PNGs and 18 geometry traces byte for byte with the Java launcher
built from `c04a48a`. On macOS arm64, a Swing window check exercised the click
sequence, pause, slow speed, scrubbing, exact contact, switching to the live
reference and closing. No physical display timing measurement was performed.

## 2026-12-14 — After Flora II commission

The new [commission](extrapolation_phase_2.md) asks for a separate playable
piece where a gesture changes the future construction of a contour. It asks
for two deterministic histories with matched pointer, time, and click count,
a shared gesture and an uncaptioned recording. The restoration and first
exhibition stay available through their existing launchers. The second
commission supersedes the earlier creative direction involving the dragon.

The first auditions compare pigment left on the image, the suppression of
pieces of the outline and changing how fragments are handed forward by the
pen. All three start from the four mirrored cubic curves. The midpoint
split is the operation used inside the recovered `Ctm.BCurve()` subdivision.

First static comparison used presets 2, 3 and 7. Deposition stayed close
 to the original outline and removal produced disconnected pieces in the
same silhouette. Reversing selected midpoint fragments while carrying the
pen forward produced open lines and tight knots. The blue preset (3) gave
both long, legible strokes and small curls. The runnable audition will use
that preset for all three candidates so the rendering rule is the variable.

Implemented the three moving auditions behind a separate Java launcher. The
reverse rule moves each fragment to the previous fragment's pen position,
leaving all of its relative control points intact. A cut toggles the first
fragment it hits. The sixteen instructions propagate to neighbours by XOR,
and the fixed sheet holds only ten generations. The paired replay reaches
logical tick 227 at `(134, 73)` with one press and three generations in each
history. The first cuts choose fragments 2 and 14. The shared stroke selects
fragment 1 on both pages. The earliest check at ten seconds found 25,398
pixels of difference between the two histories and exact replay agreement.

Ran Deposit, Omit and Reverse in a visible 1800 × 1169 Swing full-screen
window on macOS and captured four timed frames from each moving audition.
The deposited ink highlighted fixed shapes; omission left families of broken
silhouettes. Reverse gave the pen an open route and made the cut read as an
instruction. The selected mode keeps that rule and leaves the other two on
the audition sheet. A live drag produced a descendant, and the window check
exercised comparison, pause, reset and closing. The chronology rather than
a new palette or a petal angle is the significant visual variable.

An unexpected near-closure occurs in the twelfth generation. A and B have
ten reversed fragments each, but the measured endpoint gap is 5.395 pixels
in A and 153.034 in B. The page comparison enlarges these two paths using
identical crops. The uncaptioned export is H.264 at 1922 × 600, with 331
frames at 30 fps. The last review inspected both Poppler-rendered sheets and
the final film's decoded frames. The studio note records the platform and
physical timing limits.

## 2026-12-14 — Color on black for A and B

The user asked to keep both histories and give them a colored render on
black at the same stroke width. The drawing uses Flora's preset colors in
a shared sequence beginning with blue. The thin strokes are lifted toward
white and dim as the page fills. A and B still use the same 2.15-pixel nib.
The cuts, generations, fragment directions and replay times are unchanged.
The verification still reports the same endpoint gaps of 5.395 and 153.034
pixels. Only the pixel comparison changes, to 25,401 differing pixels at ten
seconds. Regenerate the movie and studio sheets from the color renderer.

The follow-up asks how to make the inherited contour closed and solid, and
how it can again produce a flower. The new M playback takes generation 12
of A and B at the same scale. It subtracts the endpoint drift using one
smooth cubic correction restricted to each of the sixteen fragments.
A common endpoint is written explicitly. The start and end tangents remain
unchanged. Java Area resolves self-crossings, with a thin strip along the
stroke joining the lobes before enclosed holes are filled. Each resulting
solid petal is repeated in the original thirteen of fourteen slots and
uses their order of shades. The pen width stays fixed during placement.

The first reconstruction took A into a large barbed rosette and B into a
small dense one. B starts with the larger endpoint gap; stretching the
return over its entire contour collapses much of its vertical span. Both
flowers retain their own closed geometry from the earlier history. In the
verification the joins and endpoints are exact, a test annulus loses its
hole, and the final A and B flowers have a measurable raster difference.

## 2026-12-14 — Flora Live for macOS

The user asked for a native C++ live applet for macOS that makes the
extrapolations playable with a mouse. The fidelity port remains the source
for the presets, shading order, assets and restored calendar view. The
experiment uses a continuous vector renderer on a black square. Mouse
position exposes extrapolation and two departures through parameter space.
A cut edits the inherited traversal. Holding and dragging the secondary
button changes the strength and direction of the relay while keeping the
petal parameters in place. A secondary click closes and fills the inherited
contours. The build will produce a local arm64 macOS application bundle.

Implemented the separate C++11/SDL2 bundle and generated the icon from the
running vector model. In the studio the horizontal range is `−1.12` to
`2.32`. The pointer's vertical position selects the axis detour or the
height exchange. A secondary drag can carry the seam away from the original
radial arrangement and align the petal copies in either direction. The
first crossed fragment in each primary drag edits a sixteen-bit instruction
word, which evolves every 390 ms. Closure finishes before opacity begins to
rise. Core Graphics then fills the normalized boundary loops. The sampled
live sequence produced a red flower, a perforated green rosette, a chain,
an inherited wire-like trace and a filled body derived from it.

The local classic SDL2 archive was built with a macOS 14 deployment target.
The packaged executable therefore declares macOS 14 and is arm64. The final
ZIP was extracted into a temporary directory, checked for its ad hoc signature
and 22 original GIFs, and launched by LaunchServices from outside the repo.
That native smoke passed primary click, a cut through live geometry, secondary
hand-off and seal, scroll, the restored view, and resizing. All five CTest
checks passed, including the three existing faithful-port tests. `otool -L`
showed only system frameworks and libraries. The [live notes](flora-live.md)
record controls, regeneration commands and the packaging limits.

## 2026-12-15 — Filling an incision while the button is held

The user wanted the evolving held-button gesture to produce closed, filled
petals and asked to push the extrapolation branch. A primary press now starts
a 0.8-second delay for closure. A new cut restarts the delay so its next
inherited contours can appear as outlines first. The closure and fill use
the existing correction and vector renderer while the instruction word
continues to evolve. A short drag can still leave the contours open. A held
press on an open contour can also refill it directly.

Verified a quick cut, a held cut and a stationary hold through the model.
The SDL smoke crossed a visible fragment and confirmed that the petals fill
while the primary button is still down. All five CTest checks passed. The
1.1 ZIP was unpacked and launched through LaunchServices on macOS 14.1.
The gallery captures show the transition from the inherited green outline
to the filled body during that same hold.

Homebrew now supplies SDL2 compatibility libraries in this environment.
The build script therefore falls back to the same classic SDL 2.32.6
version, built and installed under the ignored build directory from a
checksum-pinned upstream archive. The rebuilt app links only system
libraries and frameworks.

## 2026-12-16 — Scrubbing inherited shapes with the wheel

The abrupt changes came from the live studio replacing its inheritance word
on a 390-ms timer. The user asked to treat this as an exploratory dimension
under mousewheel control. After a cut, scrolling now selects a position in
the cycle of inherited words. Fractional wheel input interpolates the cubic
controls between neighbours. The target eases in with a bounded speed and
the selected shape stays in place after scrolling stops. The closure and
fill are applied after interpolation, including during a held cut. Shift
scroll changes the copy count, and ordinary scrolling still does so before
an incision.

The model test holds a filled contour for four seconds without scroll input,
checks a fractional intermediate contour, and checks reverse scrolling across
the cycle boundary. All five CTest checks pass. SDL input was also exercised
through the extracted 1.2 bundle with a held cut, forward and reverse wheel
commands, and a horizontal Shift-wheel event for the copy count.

## 2026-12-16 — Flora leaves the applet

The user asked for the restored web page to open with its existing visual
appearance, then let the extrapolated dragon leave the black canvas and bite
Japanese writing into the English description. The annotated
`extrapolation-phase-2-complete` tag marks `9db0e4f`, the end of the native
live experiment and the starting point for the browser work. The original
suggestion of Tanizaki changed to an excerpt from Banana Yoshimoto's
*Moonlight Shadow*, using the university thesis supplied by the user.

The separate `--dragon` WebAssembly build starts the profile at the running
calendar's current petal controls. After a hold, its thirteen closed
silhouettes grow into the earlier dragon study at `u = 1.39`. The two last
copies articulate its jaws. Fixed-point tessellation comes from the faithful
C++ port, while the browser projects the polygons onto a transparent
two-pixel grid across the page. The opening between the lips produces the
common binary mask for both text layers. Each closed bite deposits the
footprint of the open mouth, so the marks persist as the dragon continues
probing the paragraph.

Browser validation served extracted ZIPs from a path with spaces and accented
characters. At a fixed date and frame, the new opening matched the restored
page pixel for pixel in Chrome and Firefox. The tests exercised a short
click, a long hold, drawing beyond the black square, cumulative complementary
masks, the bundled Japanese font, the wheel, dragging, resize and reset.
In a separate Chrome playback with a controlled clock, Japanese mask coverage
reached 51%, 87% and 97% after 11, 27 and 43 seconds. Chrome also ran a touch
hold and reveal at a mobile viewport. The WebKit
runner failed during launch on this host and Safari automation is disabled.
The five native CTest checks passed. The [Flora Dragon notes](flora-dragon.md)
record the source for the Japanese excerpt, build steps and stills.

## 2026-12-16 — Publish Flora Dragon from docs/

The user requested an executable script to populate the GitHub Pages folder
with the complete WebAssembly page and approved publication on `extrapolation`.
The [script](../publish-wasm.sh) runs the existing Dragon build and checks
the package hashes before and after copying. It preserves unrelated files
and adds `.nojekyll`. The branch previously served a short test page.

Invoked the script from outside the repository, then repeated it from the
project root. All 47 files matched across runs. Chrome and Firefox fetched
32 resources under the project URL path on a local HTTP server. The downloaded
bytes matched the manifest through the first Japanese text reveal. The ZIP
tests also passed, including the Chromium touch simulation.

## 2026-12-16 — Bring the live instrument onto the page

The user wanted the native incision and refill gestures across the whole
page, a flower rotating around the original calendar center, and incidental
contact with the text. The previous browser version gave the paragraph a
sequence of targets and moved the whole drawing toward them. The user also
reported an unwanted bitmap drag starting inside the calendar.

The browser now drives the same C++ Studio as Flora Live. An initial drag
can already cut the calendar petal, while a stationary hold starts from the
pointer's position. Moving away from the center can extend the drawing.
The positions of the petal roots rotate along with their angles. The pointer
field uses the page dimensions, while the actual pen can travel outside the
native 960-pixel square. Pointer capture and drag suppression keep the stroke
active across the original frame. The HTML remains in place under a
transparent canvas. The text mask accumulates only the current petal
pixels coinciding with the paragraph, before the guide and echoes are drawn.

The [browser tests](../wasm/validate-dragon.mjs) passed in Chrome and Firefox.
They cover a compact rotating flower, a cut guide crossing unmarked text,
contact during expansion, a cut wholly outside the original square, held
refill, wheel reversal, copy count, secondary gestures, reset and the first
drag from the calendar. A touch hold also passed in Chromium emulation.
The solid fill was separately checked on nested contours, open gaps and a
ring extending beyond the viewport. The restored calendar still matched
18 reference frames in each browser. All five native CTest checks passed.

Rebuilt the [Pages folder](../docs/) with `./publish-wasm.sh` from
`877137c`. Both browsers verified all 32 resources loaded from a local
server at the project URL path, followed by a central hold, a move into
the paragraph, an incision across the frame and a refill.

## 2026-12-16 — Trace the instrument's memory

The user asked for a pixel-accurate trace in place of the Japanese passage,
with large black and white pixels made from the interaction itself. The
supplied PSD composite already contains two colours. ImageMagick exported
it locally without a pixel difference and doubled it with nearest-neighbour
sampling to a 340 × 1176 one-bit PNG. The reference stays outside the site.

Separate the two scales. The precise footprint of the live petals determines
where the page changes. Inside that footprint larger blocks show bits of
floating-point values from the current performance. The source is a bounded
record of the instrument's state. No random generator or image supplies ink.

The user clarified that every bit should come directly from the performance.
The [WASM adapter](../wasm/src/dragon.cpp) exports 16 Float32 values per
frame. The [browser](../wasm/web/trace.js) interleaves bits of the gesture
and control points. An early version overwrote the gesture during idle
rotation in under two seconds. Once the buffer fills, the final version
writes only when the gesture or its transitions change. Each sample
replaces a single row. The former Japanese excerpt and font are retired.

The user also supplied two desktop captures. The square in the first
occupies about 960 image pixels across versus 800 in the second. The logo
and type scale together. The Dragon edition therefore enlarges the two
archived tables to 120% when they fit. This yields a 480 CSS pixel square
over the same 400-pixel SDL drawing. The live pen and renderer use inverse
scales about the same pivot. The faithful calendar package remains at 100%.

Ran `./build-wasm.sh`, `./build-wasm.sh --dragon` and
`npm --prefix wasm run test:dragon`. Chrome and Firefox matched the
restoration at equivalent scale. The [validator](../wasm/validate-dragon.mjs)
checks pen coordinates, exact contact at an odd origin, recovery of the
recorded bytes from four-pixel blocks, full opacity, pause, circular wrap
and idle retention. The existing incision, refill, scroll, resize and reset
checks also passed, including a simulated touch hold in Chromium.

In a separate Chrome session at 1024 × 1000, holding the center and
sweeping slowly right exposed 27% of the paragraph. Sweeping opposite
corners brought coverage to 100%. The trace stayed byte-identical as the
flower continued rotating after the pointer settled. Local captures are
in `wasm/build-dragon/validation/trace-{calendar,partial,memory}.png`.

Ran `./publish-wasm.sh` from `6ed9d65`. The [Pages folder](../docs/)
matches the extracted site, including all 44 files in the manifest. Removed
the retired font and its notice from the previous package. Chrome and
Firefox loaded 32 matching resources each over local HTTP at the project
path. Both exercised the enlarged calendar, trace, incision and refill.
The checks on both final ZIPs passed again.

## 2026-12-16 — Draw the trace with the petal outlines

The user asked for the trace to continue into the instructions, with
smaller pixels and contact limited to the border of the dragon. The
instructions should explain the incision and the other studio gestures.
Keep the coloured fill and the two-pixel drawing grid. Reduce each memory
bit from four to three CSS pixels per side. Give the two paragraphs
separate contact masks and a single history, leaving their margin and the
return instructions clear.

The [renderer](../wasm/web/dragon.js) now tracks the pixels drawn by the
line routine. Each fill removes any hidden outlines from the current frame
before its own line is drawn. The two canvases read successive rows of the
[same gesture buffer](../wasm/web/trace.js). Wider rows continue into
the next byte after the first 128 columns. The Dragon page explains how
to enter, cut, refill, scroll and pull. The Escape reminder stays legible.

Ran `./build-wasm.sh`, `./build-wasm.sh --dragon` and
`npm --prefix wasm run test:dragon`. Chrome and Firefox passed the fixed
frame comparison through the description. The new overlap fixture checks
every pixel of both paragraphs against two visible edges and a completely
hidden smaller petal. The colour layer kept its filled interior. The tests
also checked three-pixel blocks, byte recovery, reset, reflow and a touch
hold in Chromium. A live Chrome trial at 1024 × 1060 left traces on 67.9%
of the description and 8.8% of the instructions before further sweeps took
the coverage to 100% and 99.4%. These are observations of a gesture, not
programmed thresholds. The user approved the GitHub Pages update.

Rebuilt the [Pages folder](../docs/) with `./publish-wasm.sh` from
`692b2c6`. The output matched the distribution folder. Chrome and Firefox
verified 32 resources each over local HTTP at the project path, checked
the new instructions and exercised incision, refill, both traces and Escape.

## 2026-12-16 — Stabilize rotating petals outside the calendar

The user reported flicker as the dragon grows past the frame and suggested
that the draw order might be changing. In fixed-step trials of the shipped
WebAssembly build, the RGB sequence stayed in the same order. A wider search
over 192 cuts and generations exposed a different failure. With the pointer
at (260, 0) in studio coordinates and cut word 256, one rotating copy jumped
from 6,299 to 5,411 filled cells in a single 1/60 s step. The screen-space
gap search sometimes classified a whole loop differently after rounding.
There was smaller edge jitter even on uncut petals. The Ctm subdivision
and both coordinate rounding steps took place after rotating each copy.

The [studio geometry](../wasm/src/silhouette.hpp) now subdivides the
Bézier curves in petal coordinates. For a sealed incision it splits the
segments at intersections and walks the exterior boundary once per
scene. All copies share that boundary. The original drawing order stays
intact. The adapter sends coordinates with eight fractional bits and the
browser rounds only on the final two-pixel grid. The calendar retains
Ctm. Entry and exit redraw the calendar immediately to avoid a frame with
two sets of petals or none.

Ran `./build-wasm.sh`, `./build-wasm.sh --dragon` and
`npm --prefix wasm run test:dragon`. In the [90-frame regression
test](../wasm/validate-dragon.mjs), the greatest frame-to-frame change in
filled area for one of the 13 copies fell from 896 to 31 cells on the
refilled cut. For an intact flower at (480, 480) it fell from 198 to 74.
Chrome and Firefox returned the same new results. These counts measure
rasterized area before clipping, not display refresh or subjective flicker.
A separate replay of 192 twelve-frame sequences kept every incision word
and colour order, with the largest step falling from 888 to 68 cells.

The [standalone C++ check](../wasm/validate-silhouette.cpp) passed ten
geometries in both directions under AddressSanitizer and UndefinedBehaviorSanitizer,
including nested loops, a subpixel opening and collinear edges. A live
Chrome trial confirmed immediate removal and return of the calendar petals
and an unchanged overlay through 15 paused frames. The original calendar
comparison, touch hold, two text masks, incision, held refill and wheel
tests also passed.

Ran `./publish-wasm.sh` from `2f49af1` to prepare [docs/](../docs/).
The verified folder matched the distribution. Chrome and Firefox each
loaded 32 resources with matching hashes at the local project URL and
exercised the calendar, incision, refill, both text masks and Escape.

## 2026-12-16 — Continue the trace into the restoration note

The user asked for the final paragraph to join the memory trace and for
the bit size to drop by one step. The three body paragraphs share one
history with 2 × 2 CSS pixels per bit. The italic note, including the
original-page link, can now be covered. The link becomes legible again on
hover or keyboard focus. The separate copyright line remains untouched.

The keyboard check exposed SDL consuming Tab on the canvas. The Dragon
page now lets the browser move focus from the flower to the link and back.
Rebuilt both ZIPs and ran `npm --prefix wasm run test:dragon` in Chrome
and Firefox. The tests compared every contact pixel in the three masks,
reconstructed Float32 bytes from the 2 × 2 cells, and checked buffer wrap,
reflow, link focus, reset, rotation and incision. Chrome also passed touch
entry. In a separate pointer sweep the note went from 10.2% to 98.3%
coverage. The captures are `fine-trace-{partial,memory}.png` under
`wasm/build-dragon/validation/`.

Rebuilt `docs/` from `db174d1` with `./publish-wasm.sh` and verified all
44 manifest entries. Chrome and Firefox each loaded 32 matching resources
from the local project URL. The 480-pixel calendar, incision, held refill,
three traces, link and Escape all passed in the packaged site.

## 2026-12-16 — Link “Original page” to Maeda Studio

The user supplied the public Calendar #3 URL. Both WebAssembly packages
now take it from the archived page's requested URL in the manifest. The
server returned HTTP 200 with all four parameters intact. Each package
still includes a byte-identical copy of the archived HTML.

Rebuilt both ZIPs and ran `npm --prefix wasm run test:dragon` in Chrome
and Firefox. Both browsers resolved the public URL on opening, while
the trace covered the note, and after Escape.

Rebuilt `docs/` from `5214469` with `./publish-wasm.sh`. Verified the
package hashes and intercepted the outgoing navigation after contact.
A mouse click in Chrome and Tab followed by Enter in Firefox both
requested the exact Maeda Studio URL.

## 2026-12-18 — Fill the Dragon on release

User tests showed that visitors could cut a petal but had trouble finding
the way back to a solid flower. Tagged `645a4ed` as
`flora-dragon-before-release-to-fill` before integrating the new gesture.
The tag includes the user's separate calendar in `docs/original/`.

The Dragon page distinguishes a short click from a hold at 400 ms. A drag
of four CSS pixels starts the pen at the press point without waiting.
A stationary hold previews the outlines. Only crossing an edge changes
the inherited contour. Release or cancellation starts closure and the
same petal fills within 180 ms of animation time. Right-click still lets
visitors explore outlines. The native studio retains its hold timer.

Rebuilt both WebAssembly packages and ran `npm --prefix wasm run test:dragon`.
Chrome and Firefox passed the opening comparison, stationary holds,
fast cuts, sustained cuts beyond the calendar, release, loss of focus,
wheel, secondary gestures, three masks and reset. The largest area deltas
over 90 rotating frames remained 31 cells after a cut and 74 for the intact
flower. Emulated Chrome touch covered taps, incision, release and touch
cancellation. Rebuilt the macOS studio and ran its `--verify` checks.

Rebuilt the Pages site with `./publish-wasm.sh` from `527183c`. Both
manifest checks passed. Chrome and Firefox exercised a sustained cut,
release, a preset change, all three trace areas and Escape in the packaged
Dragon, then opened the separate calendar and changed its flower.
The `docs/original/` tree is identical to the pre-change tag.

## 2026-12-18 — Restore the calendar morph on a short Dragon click

The calendar already animates a mouse release. After the page took over,
the studio switched pairs instantly and left an echo. The web studio now
morphs both endpoints over the calendar's `gdur` of 2000 ms. It uses the
cubic timing of `efloat` and `eint`, preserves the signed angular path and
keeps the continuous coordinates used by the Dragon. Rapid clicks sample
the current parameters before selecting the next pair. The incision and
wheel history, fill, rotation and pointer field stay live during the morph.

Chrome and Firefox verified the brightest petal's RGB and a Bézier control
at five instants, interruption without a jump and a click on a cut petal.
The rotation checks still measured maximum changes of 31 and 74 cells.
Chrome also passed the emulated touch tests. A separate Chrome mouse
sequence captured the transition from green to blue in
`wasm/build-dragon/validation/morph-*.png`. The native studio passed
`--verify` and retains its previous controls.

Rebuilt the Pages package with `./publish-wasm.sh` from `ce3ce92`.
The generated site matches `docs/`. Both manifest checks and the complete
Dragon browser suite passed on the rebuilt package. The separate original
calendar is unchanged from `flora-dragon-release-to-fill`.

## 2026-12-18 — Align three Freesound sword attacks

The user supplied three recordings for fast incisions in the page-wide
Dragon. Checked their Freesound pages and recorded the creators, original
titles, licenses and edits in the README and `audio/CREDITS.txt`.
The original files stay in `audio/`. Only the prepared mono samples go
into the web package.

The main metallic attacks occur at 485.5 ms (marchelonia), 80.5 ms
(ethanchase7744) and 48.5 ms (Taira Komori). A 24 kHz conversion softened
the second attack. At 32 kHz, all three 8-bit WAV files first reach
5 dB below their maximum quarter-millisecond RMS in the window beginning
at sample 64 (2 ms). RMS over the following 10 ms is 0.228 for each.

## 2026-12-18 — Give the first fast crossing a sound

The studio reports the segment that changes the petal, even when it
arrives on release. The Dragon measures that segment in calendar pixels
and plays the three recordings together at 240 pixels per second or
faster. Each gets 5% of the gain plus a random share of the remaining
85%. A new cut fades out the previous mix. Only the Dragon package
includes the player, WAV files and sound credits.

The native Flora Live verification and the Chrome and Firefox Dragon
suite passed, including emulated touch in Chrome. The browser checks
observe three distinct buffers with one start time, a different mix on
the next cut, and silence on clicks, misses and slow cuts. Also checked
an intersection on release, a missing WAV and unavailable Web Audio
in both browsers. Three successive cuts recorded from Chrome peaked
at −8.8, −13.5 and −12.8 dBFS.

Playwright WebKit crashed at startup. A separate macOS WKWebView with
playback enabled decoded all three edits, skipped a slow event and
scheduled the three buffers together for a fast one. This check covers
the player only. Real iOS touch and autoplay remain untested.

## 2026-12-18 — Package the incision sounds for Pages

Ran `./publish-wasm.sh` from `26009f8`. All 49 Dragon files and 41
original calendar files passed their SHA-256 checks. The original tree
matches `ce71aed`. Serving `docs/` locally reproduced the fast and slow
cuts, release, click morph, trace and reset in Chrome and Firefox.
Emulated touch played a single mix and restored the fill on release.

## 2026-12-18 — SlashTheDragon wordmark

The user requested “SlashTheDragon” in TikTok Sans in place of the lower-left
Shiseido mark. The archived GIF measures 107 × 22 with 16 greys. After
comparing widths and weights at calendar resolution, I chose Regular at
width 76 and optical size 18. The [generator](../tools/prepare-wordmark.py)
renders at eight times the target size before reducing the type to 103 × 17
pixels of ink. Two runs with Pillow 12.1.0 produced identical GIF bytes.

The Dragon loader mounts that GIF at the path expected by the restored code.
`cal2panel::redraw` still places the mark at (8, 370) before the date and
petals. The archived images, native programs and separate calendar keep
the original. The Chrome and Firefox tests in `npm --prefix wasm run test:dragon`
matched both wordmarks to their source pixels and the rest of the opening
frame to the restoration. Interaction, sound and emulated touch checks passed.

## 2026-12-18 — Package the new Dragon signature

Rebuilt both ZIPs and ran `./publish-wasm.sh` from `6b4588c`. Both
manifests passed. The 50-file Dragon package matches `docs/` and the
41-file original site is unchanged from `flora-dragon-incision-sounds`.
The browser suite passed again. At double display density Chrome and
Firefox loaded 22 GIFs per edition and reproduced the expected signature
on entry, in the studio and after Escape.

## 2026-12-18 — Vertical touch control and Safari audio

The user reported silent incisions in iPhone 13 mini Safari and a dragon
that stayed in the calendar. They requested a nonlinear reach calibrated
on shape changes, with no adjustment for each frame of rotation. The
previous release was already published under astrofra at `cfbe3bf`.

In a 375 × 812 emulated touch viewport the old stroke stayed at a radius
of 102 calendar pixels. The last paragraph ended 421 pixels from the pivot.
The pen updated the incision alone and the field depended on hover.
The new touch path tests each cut before steering the field. Its lower
limit follows the last paragraph. The [studio](../native-cpp-faithful/src/live/model.cpp)
caches open and closed radii for the destination shape, including copy
offsets. A coarse 33-sample profile missed narrow seams. I used 257
samples and included each neighbour when estimating the required gain.
The time-based handoff, morph, fill and angular motion remain independent.

The [sound player](../wasm/web/incision.js) requests the playback audio
session and primes the device from touch events. A first cut can wait up
to 350 ms for activation. Hiding the page clears pending cuts and suspends
the output. A simulated touchend-only unlock produced a single synchronized
mix and discarded an expired cut. The macOS WKWebView probe reported
playback mode and three synchronized buffers before and after suspension.
It used programmatic playback permission. Hardware output, the silent
switch and Safari activation on a physical iPhone remain unverified.

The native Flora Live verification and `npm --prefix wasm run test:dragon`
passed. Chrome emulated a 375 × 812 touch screen at 3× density. Each
of the eight forms reached the last paragraph during a turn after a
vertical stroke. The radius varied by less than 0.01 calendar pixel
at fixed input in the rotation measurements. Existing Chrome and
Firefox interaction, sound and rendering checks passed.

## 2026-12-18 — Reuse the Code Police iOS unlock

The user pointed to the Code Police preservation project. Its commit
`ac57cc42dec1197b379156c325c5021d4384279c` and `documentation/ios-audio-unlock.md`
record a successful test on an iPhone 13 mini. Flora uses Web Audio
directly. The first pass sent its silent frame before the resume promise
resolved. The revised player follows Code Police's order and waits for
the running device before priming it. Only audio waits. The canvas
reports the context state and a blocked touch offers a retry after 800 ms.

The Chrome touch test held the resume promise pending until an explicit
tap. The button unlocked the device once without moving to another preset
or playing an incision. The macOS WebKit probe reported two transitions
from suspended to running, one silent frame each and synchronized triples
on both sides of suspension. A vertical drag in the phone viewport reached
all three trace areas. These checks complement the historical Code Police
result. They do not establish hardware playback on iPhone for Flora.

## 2026-12-18 — Package one-finger control and audio retry

Ran `./publish-wasm.sh` from `53349e1` and tested the extracted ZIPs.
The SHA-256 manifests, Chrome, emulated phone including suspended audio,
and Firefox checks passed. The staged site matches the Dragon build.
The original calendar tree is unchanged from `cfbe3bf`.

## 2026-12-18 — Restore the start of the unsheathing sound

The user heard an abrupt attack in `unsheathe.wav`. The previous edit
began at 483.5 ms in marchelonia's recording. A clear scrape starts at
394.75 ms, well before the louder transient at 485.5 ms. I moved the
edit point to 392.75 ms and kept the 2 ms fade before first contact.
The [generator](../tools/prepare-incisions.py) now treats the first
contact and the impact used for gain matching as separate cues.

The new WAV recovers 2,904 samples at 32 kHz. From the main impact
onward its PCM matches the previous version byte for byte. Both other
WAV files are unchanged. Repeating the conversion produced identical
SHA-256 hashes. The local listening comparisons use the same gain
before and after, first in isolation and then with a fixed 70/20/10 mix.

## 2026-12-18 — Package the longer blade sound

Ran `./publish-wasm.sh` from `0767eaf`. Only the unsheathing WAV and
the two build records changed in the site. Both SHA-256 manifests and
the Chrome and Firefox Dragon tests passed. macOS WebKit decoded the
177,488-frame sample and scheduled it with the other two blades on the
same clock before and after audio suspension.

## 2026-12-18 — Ease horizontal changes in Flora Dragon

The user chose option 4 of the local comparison. At the bottom of the
page, one pixel of horizontal input could move a contour point by 78 px
while the displayed scale changed by less than 0.1%. The petal tangent
and the distance between copies changed together. Slowing only the
pointer delayed the passage through that region.

The calendar handoff now weights horizontal deformation over 150 ms.
The model evaluates recent X positions at the current Y and blends the
four cubics, scale and spacing before subdivision. This keeps rotation,
cuts, closure and click morphs live. Calibration still measures settled
shapes. The original calendar and the standalone studio keep their controls.

I replayed 440 CSS pixels at 60 and 360 px/s at 60 Hz with the pointer
at the foot of the last paragraph. Across eight pairs, the largest
frame-to-frame displacement among 1,664 contour points after removing
rotation fell from 102 to 24 px and from 222 to 33 px respectively.
All 19,272 sampled frames across three heights, the two sweeps and a
single jump matched the prototype at the recorded precision. The browser
regression checks four points on the first petal, final convergence and
the original 65 ms vertical response.

All five native tests and the Chrome, emulated phone and Firefox Dragon
checks passed. Playwright WebKit failed at launch on this Mac, so a
system WKWebView ran the same motion probe. Its median time per WASM
frame during a continuous sweep was 0.154 ms, down from 0.773 ms in
the prototype. Those measurements exclude page drawing and come from
the Mac. A physical iPhone remains untested.

## 2026-12-18 — Package horizontal inertia for GitHub Pages

Ran `./publish-wasm.sh` from `ccdc9d3`. The resulting module matches
the WASM binary tested in both browsers. The site in `docs/` matches
the distribution byte for byte. Both SHA-256 manifests pass and
`docs/original/` is unchanged from `6390e45`.
