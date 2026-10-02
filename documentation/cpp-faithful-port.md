# Flora: a C++ port with source correspondence

## Requirement and evidence

On 2026-10-02 the user identified a preservation failure: native ports could
produce matching pictures while removing `addval()` and replacing the recovered
program's organization. The new requirement is to retain the closest possible
correspondence to the code as evidence of John Maeda's artistic choices.
Functional robustness and output similarity are required alongside that
correspondence. They are not substitutes for it.

This implementation is a new, separately launchable proposal in
[`native-cpp-faithful/`](../native-cpp-faithful/). It leaves the previous C++, C,
Java variants available for comparison. The later requested WASM replacement
now compiles this faithful core directly; see [the browser adapter](wasm.md).
The previous WASM version remains in Git history. This port is translated from
[`source/cfr/`](../source/cfr/), with Procyon and the archived bytecode used for
cross-checks. These are reconstructions, not recovered original source files;
no inference about artistic intent is claimed as an established fact.

The C++ artwork retains the six recovered class names, all fields (including
unused ones) and all **64 explicitly decompiled methods/constructors**. Implicit
zero-argument constructors for `cal2` and `IdlePanel` remain implicit in C++;
Java's field zero initialization is written explicitly in the headers.
Methods are not replaced with empty namesake wrappers around the earlier model.
In particular, `addval()` allocates the arrays and easing objects, initializes
through two calls to `mvector()`, appends parameters and increments `nmorphs`.
`doinits()` contains the eight recovered `addval()` calls in their original order.

## Run and layout

```sh
./run-cpp-faithful.sh
./run-cpp-faithful.sh --scale 2
./run-cpp-faithful.sh --date 2026-10-02 --time 0 --frames 1 --snapshot /tmp/flora-faithful.ppm
ctest --test-dir native-cpp-faithful/build --output-on-failure
python3 tools/validate-cpp-faithful.py
```

Requirements: CMake 3.24+, C++11 compiler, SDL2 development package. Comparison
additionally requires a JDK supporting `--release 21`, Python 3 and Pillow.
The executable is `native-cpp-faithful/build/bin/flora`, with the 22 original GIFs
in `assets/ims/` beside it. Keep that directory when relocating the executable.
There is no JVM in the application and no generated media array.

`run-cpp-faithful.sh` uses the existing launcher's classic SDL2 selection policy.
`SDL2_DIR` and `FLORA_STATIC_SDL2` remain available overrides. CMake builds every
translation unit in C++11 mode; float contraction is disabled in artwork code.
The port uses the repository's existing STB decoder and resource loader from
`native-sdl2/src/assets.*`, `stb_image.cpp` and `vendor/stb/`. It does not compile
that port's `flora.cpp`, `Path`, `Calendar` or tween classes. Software polygon
scan conversion and the SDL host skeleton were reused as platform infrastructure.

The six class pairs in `src/` are the translated artwork. `host.*` supplies
clock/date and graphics services. `java_semantics.hpp` implements Java numeric
operations with defined C++ behavior. `main.cpp` owns SDL resources and dispatches
input; its loop calls `IdlePanel::run()` and delays by the recovered `sleep` field.

## Method correspondence

Every name listed below has its corresponding definition in the linked C++ file.
Header declarations retain the fields and class relationships. The validator
also checks the complete method-name multiset, including overloaded constructors;
this is an inventory check, not a proof of semantic equivalence.

| Recovered Java | C++ counterpart | Methods retained |
| --- | --- | --- |
| [cal2.java](../source/cfr/cal2.java) | [cal2.cpp](../native-cpp-faithful/src/cal2.cpp) | `init`, `handleEvent`, `paint` |
| [IdlePanel.java](../source/cfr/IdlePanel.java) | [IdlePanel.cpp](../native-cpp-faithful/src/IdlePanel.cpp) | `start`, `stop`, `run`, `redraw`, `hide`, `show`, `handleEvent` |
| [cal2panel.java](../source/cfr/cal2panel.java) | [cal2panel.cpp](../native-cpp-faithful/src/cal2panel.cpp) | constructor, `mvector`, `addval`, `morph`, `petal2`, `petal`, `blend`, `doinits`, `drawdate`, `mouseUp`, `redraw` |
| [efloat.java](../source/cfr/efloat.java) | [efloat.cpp](../native-cpp-faithful/src/efloat.cpp) | both constructors, `rewind`, `next`, `set`, `val` |
| [eint.java](../source/cfr/eint.java) | [eint.cpp](../native-cpp-faithful/src/eint.cpp) | both constructors, `rewind`, `next`, `set`, `val` |
| [Ctm.java](../source/cfr/Ctm.java) | [Ctm.cpp](../native-cpp-faithful/src/Ctm.cpp) | constructor, `MultMat3x3`, `identityctm`, `CopyMat3x3`, `MakeTranslationMatrix`, `MakeScaleMatrix`, `MakeRotationMatrix`, `MakeSkewMatrix`, `rotctm`, `skewctm`, `transctm`, `scalectm`, `init`, `push`, `pop`, `rotate`, `skew`, `translate`, `scale`, `moveto`, `addpt`, `curveto`, `lineto`, `strokeandfill`, `fill`, `stroke`, `BCurve`, `x`, `xsc`, `ysc`, `y` |

Useful reading paths:

- Construction: `cal2::init` → `cal2panel` → `doinits` → eight `addval` calls;
  the first `addval` calls `mvector` twice. The first call places the preset in
  `cx`; the second copies that target into `a`. Removing either changes the
  initial easing state.
- Release: `IdlePanel::handleEvent` → `cal2panel::mouseUp` → `morph` → `mvector`
  → eleven `next` calls. `next` immediately writes the target into `cx`; a second
  release before drawing therefore starts from the prior target.
- Drawing: `redraw` → `drawdate` → `petal` → `petal2` → `Ctm::curveto` →
  `BCurve` → `fill`. The `i = 1; i < npetals` loop still draws thirteen petals.
- `val` retains `t`, `dur`, `a`, `b`, `cx`, `donep` and the `tostartp` branch.
  The first call returns `a` without changing `cx`; `set` does not silently
  rewind the clock or reset `donep`.

## Necessary adaptations and their effects

| Recovered location | C++ treatment and reason | Effect or limitation |
| --- | --- | --- |
| All class fields and object allocations | Fixed-width Java `long`; explicit zero initialization; `unique_ptr` for owned easing/offscreen objects; vectors for arrays; borrowed immutable image pointers | Portable lifetime management. Numeric widths and default values retained. Image-pointer arrays are copied after synchronous loading; the running artwork never mutates their membership. |
| `cal2.init`: Applet, layout, `getImage`, MediaTracker, `add` | SDL window with 400 × 400 logical surface; shared external GIF loader; `panel` owns the original child class | Same media files and placement. Resource failures terminate with a filename instead of partial asynchronous applet initialization. Loading diagnostics and browser integration are replaced. |
| `cal2.handleEvent`, `paint` | Event route to sole panel; original empty `paint` retained | AWT event propagation is replaced by SDL dispatch. The panel still performs artwork drawing. |
| `IdlePanel.start/stop/run/hide/show`, `cal2panel` constructor | `engine` is a host running flag, `visible` replaces thread suspension. `run(Graphics&)` performs one iteration; `main` owns the repeated calls, SDL presentation and the original 5 ms delay | No unsafe worker painting, thread priority or `Thread.stop`. The constructor still calls `start` in its original position, but drawing cannot race image-field initialization. Hide/minimize pauses redraw; show/restore resumes. Wall time continues while hidden. |
| `IdlePanel.handleEvent` | Original event IDs 501/502/503/506, `mx`, `my`, `mbutton`, then a replacement for AWT's `mouseUp` dispatch | Motion, drag, press and release retain their triggers. Focus loss clears stale button state in the host. SDL maps resized input to the logical surface; Escape closes the window. |
| Every `System.currentTimeMillis` site in the artwork | `host::currentTimeMillis`, sampling `system_clock` at every original call in live mode | Preserves wall-clock phase and sensitivity to civil-clock adjustments; no unrecorded monotonic or per-frame-clock rewrite. Test mode freezes the clock only when explicitly selected. Live sub-frame timing remains machine-dependent. |
| `cal2panel.petal` color constructor, `drawdate` separator call | Separate ordered color evaluations; move `x += 8` immediately before the call | C++11 argument order is unspecified. These small expansions preserve Java's left-to-right evaluation and each original clock read. |
| `cal2panel.petal2` and Ctm rotations | Explicit double arguments to C++ trigonometry; float results cast at the original points | Java `Math.sin/cos` use doubles even for a float argument. Prevents accidentally selecting a C++ float overload. Cross-platform math-library differences remain possible. |
| `drawdate`: `Date`, strings, ImageObserver | Local civil date bridge, `std::string`, opaque original GIF blits; image observer argument retained but unused | Same month/day digits, spacing and separator. No asynchronous repaint callback is needed. |
| `redraw`: offscreen `Image` and `Graphics` | Owned software frame plus lightweight graphics context, original draw order retained | Buffer is 400 × 400 like the archived applet. Desktop resizing scales that logical surface rather than changing the composition. |
| `Ctm.fill/stroke/strokeandfill`, AWT Graphics | Host polygon filler, line drawing and blits | Geometry, drawing order and colors match controlled Java output; AWT pixel-edge coverage is not exactly reproduced. Unused stroke methods remain callable and tested for path consumption, but their full AWT raster equivalence is not claimed. |
| `Ctm.addpt` arrays and growth | Vectors retain the original threshold, 256-element growth chunk, point insertion order and diagnostic text | Ownership/copying is handled by the container. No fixed limit silently truncates a path. |
| `Ctm.push/pop` | Original logic retained, with bounds-checked `ctms.at()` | The recovered overflow at `cp == 15` and underflow leaving `cp == -1` are not silently repaired. Subsequent invalid access throws a C++ exception where Java throws an array exception. Valid Flora nesting is unchanged; original bytecode probes cover these boundaries. |
| `Ctm.BCurve` | Expand decompiler compound assignments, keeping CFR variable names and the explicit subdivision shown by Procyon/bytecode | Same operations and recursion; no new curve approximation. Java signed shifts and wrap are explicit helpers, including negative fixed-point coordinates. |
| `eint.val`, `efloat.val`, `redraw` distance, Ctm coordinate casts | `java_semantics.hpp` defines 32/64-bit wrap, arithmetic shifts, long division and float-to-int saturation/NaN behavior | Avoids undefined C++ operations while retaining Java numeric results. Wider, non-wrapping arithmetic is not substituted for original wrapping arithmetic. |
| `addval` array overflow | Throw `out_of_range` before an invalid append | Replaces Java's array exception; the eight original additions remain unaffected. |
| Inspection and deterministic fixtures | Public inspection fields, test clock/date, geometry trace, finite-frame/snapshot modes | Restoration/test infrastructure, explicitly separate from the artistic methods. They do not establish historical execution timing. |

## Validation and limits

[`tools/validate-cpp-faithful.py`](../tools/validate-cpp-faithful.py) builds and
runs CTest, checks the method inventory, and creates its Java oracles under the
ignored build directory. It never rewrites archived sources or classes.

The frame oracle compiles fresh CFR `cal2panel`, `Ctm`, `eint` and `efloat`, with
only clock/date injection, a trace before `fillPolygon`, and a headless Panel
bridge replacing thread startup and unrealized `createImage`. These exact
transformations are in the validator, and generated-source hashes are in the
report. This comparison is independent of the existing Java desktop changes.
It also executes the unmodified archived `Ctm.class` for matrix bits, skew,
transforms, point-cache growth, fixed-point wrapping and stack boundary probes.

Release validation on macOS arm64 passed:

- 64 explicit methods/constructors accounted for across six classes.
- 1,228 exact interpolation samples, including constructors, `next`, `rewind`,
  `set`, `val`, internal state, integer overflow and a backwards wall-clock jump.
- 119 exact ordered geometry/color traces: all eight shapes, interruption,
  multiple releases, time boundaries, dates, mouse positions and controlled
  30/60/144 Hz plus irregular callback schedules.
- All 22 decoded GIFs match Java ImageIO; all 31 archived-file hashes match the
  manifest. Relocation with spaces/Unicode and missing/corrupt GIF errors pass.
- Maximum raster difference: 1,017 / 160,000 pixels (0.635625%). All mismatches
  lie in the contour band. The existing comparison helper allows less than
  1.5% and a width-3 polygon boundary dilated by a 3 × 3 filter; exact geometry
  and colors remain mandatory. The actual measured difference is smaller.

Machine-readable results: [release](../evidence/cpp-faithful-comparison.json)
and [AddressSanitizer/UndefinedBehaviorSanitizer](../evidence/cpp-faithful-sanitizers.json).
Both complete suites passed. Release and sanitizer binaries also passed actual
Cocoa-window smoke tests: 450 frames, injected motion/release, focus loss,
resize, minimize/restore and quit. This is an automated event-queue test, not a
manual trackpad test. The root launcher was checked from `/tmp`. Three logical
frame captures were visually inspected and preserved under `reference/cpp-faithful/`;
see [capture provenance](../reference/index.md). Source hashes identify the tested
code, and build outputs remain excluded from Git.
To reproduce the sanitizer run with a selected classic SDL2 package:

```sh
cmake -S native-cpp-faithful -B native-cpp-faithful/build-sanitize \
  -DSDL2_DIR="$SDL2_DIR" -DFLORA_STATIC_SDL2=ON -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer' \
  -DCMAKE_EXE_LINKER_FLAGS='-fsanitize=address,undefined'
python3 tools/validate-cpp-faithful.py \
  --build-dir native-cpp-faithful/build-sanitize \
  --report evidence/cpp-faithful-sanitizers.json
native-cpp-faithful/build-sanitize/bin/flora --smoke-test
```

Only macOS arm64 is tested; Windows/Linux are build targets, not verified runtimes.
Neither these fixtures nor a live SDL smoke test establish the speed or thread
interleavings of the historical JVM/browser. Artist intent remains an object of
interpretation, supported by preserving the observable code rather than by
claiming to reconstruct the author's thought process.

## Skill update

The installed `reactivate-maeda-java/SKILL.md` now begins with a high-priority
artistic-integrity/source-fidelity rule: preserve method/class boundaries,
names, fields, control flow and operation order; isolate platform substitutions;
record justified deviations; review structure and behavior. Java and C++
references now follow that rule, including their clock guidance. The skill's
UI prompt names this priority too. These installed skill files are outside this
project repository. The unrelated pre-existing skill-vault working changes are
not included in this project's commit.
