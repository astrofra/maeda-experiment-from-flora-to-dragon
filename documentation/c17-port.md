# Independent Java to C17 port

## 2026-10-01 — Request and source boundary

The user requested a second native port, in C17, directly from `desktop/src`,
using the same SDL version as the C++ application. The purpose is to study the
transformation from Java's object-oriented structure to procedural C. The user
explicitly excluded inspiration from any previous C port.

This implementation reads the seven files in `desktop/src/main/java/` as its
behavioral source. No previous C implementation or C++ application source is
read or translated. The existing root README, native CMake configuration,
launcher, CMake cache, STB provenance and language-neutral scenario data were
inspected for environment and validation interoperability only. The working
tree and index were clean at the start. The installed native configuration uses
classic SDL **2.32.6**, linked statically. The C port will require that exact
version by default. STB is a third-party C decoder, not artwork logic; its
unchanged, licensed upstream header may be reused.

## Source observations and implementation decisions

- `cal2panel` owns eight presets, five float interpolators and six integer
  interpolators. Although `npetals` is 14, the loop draws **13** petals.
- `efloat.next` and `eint.next` set `cx` to the new target immediately. The
  first subsequent `val` returns the previous sample without updating `cx`.
  Repeated releases and interrupted morphs must retain this behavior.
- The geometry uses binary32 arithmetic, double trigonometry, integer degree
  division, Java truncation toward zero and recursive 16.16 Bézier subdivision.
  C must explicitly handle Java wrapping and signed right shifts.
- The Java reference samples a coherent epoch-based monotonic clock per frame.
  Rotation and easing depend on elapsed milliseconds, not increments per frame.
  Its Swing timer requests a redraw every 5 ms. No fixed-step movement model
  needs to be invented; interrupted morphs still depend on the last sampled `cx`.
- AWT draws images and the date before petals, then a dark-gray border. Original
  GIF files remain external, copied unchanged from `archive/assets/ims/`.
- New code belongs in `native-c17/`; existing implementations remain intact.
  C structs hold data only. Free functions receive explicit state, time, drawing
  buffers and asset arguments; there is no inheritance or function-pointer
  emulation of Java classes. Resource ownership and failures become explicit.
- Geometry/color traces and decoded assets will be checked against fresh Java
  runs. Raster coverage is a separate measurement, not presumed identical.

This document is maintained during implementation. Results below must describe
checks actually run, not planned checks.

## Runnable implementation milestone

Apple Clang 15 compiled every application and decoder translation unit as C17.
Application code uses `-Wall -Wextra -Wpedantic -Werror -ffp-contract=off`.
`--version` confirmed SDL headers and runtime 2.32.6. CTest passed both the SDL
event-queue probe and invalid leap-date rejection. A Cocoa window rendered and
closed after a bounded live run, and produced `/tmp/flora-c17-live.ppm`.

Fresh Java fixtures and C fixtures for `tools/scenarios.txt` matched every
polygon coordinate and color across all 18 captured states. The decoded-media
atlases were pixel-identical. Initial scan conversion differs from AWT at
0.076875–0.94375% of pixels in these frames; this is measured raster coverage,
not a geometry discrepancy. The full reproducible report is the next milestone.

The first live event probe failed because the synthetic coordinate test ran
after installing logical-size filtering on a real window. Moving the isolated
queue probe before window creation made both dummy and Cocoa checks pass.
The application's live handler still receives SDL logical coordinates.

## Validation milestone

Reproduce the release report with `python3 tools/validate-c17.py`; the independent
validator never reads or runs any earlier native artwork implementation. The
seven unchanged Java inputs and eight C source/header files are identified by
SHA-256 in [the report](../evidence/c17-comparison.json). The implementation
milestone is `7faf2a6`. Generated evidence stays under each build's `validation/`
directory; six selected images are preserved in [reference/c17](../reference/c17/).

| Check actually run | Result |
| --- | --- |
| Original eighteen scenarios | Every polygon coordinate and color exact |
| 65 additional frames | Exact geometry/colors: all presets, duration boundaries, dates, off-canvas mouse, repeated releases, epoch-sized clock |
| 36 captures across four callback schedules | Exact Java/C behavior for the same event and sampling schedule |
| 1,206 interpolator samples | Float raw bits, integer values, endpoints, cached current value, start time and completion flag exact |
| All 22 original GIFs | Archive/deployed hashes match; decoded Java/C atlas pixel-identical; single-frame, no transparency |
| Raster coverage, all 119 frames | Maximum 0.981875% different pixels; none outside the measured contour band |
| SDL version | Headers and runtime both 2.32.6 |
| Strict C17 | All compiled translation units are `.c`, including STB and the numeric probe |
| CTest | SDL motion/release/wrap/suspend/resume/Escape/quit event probe and invalid-date rejection pass |
| Error paths | Missing/corrupt GIF, ten invalid command lines and four malformed scenarios rejected |
| Relocation | Binary and external assets run from a temporary path containing spaces and Unicode, with unrelated working directory |
| Live Cocoa | Bounded launch, presentation and shutdown at scales 1 and 2; relocated live copy also passes |
| ASan + UBSan | Entire comparison and failure suite passes; numeric and frame results match release exactly |

The sanitizer run uses `FLORA_SANITIZE=ON` in `native-c17/build-sanitize` and
is recorded separately in [c17-sanitizers.json](../evidence/c17-sanitizers.json).
It instruments C application and decoder code, not the prebuilt SDL archive or
the operating system. `otool -L` shows only macOS system libraries/frameworks:
this build does not require a separately installed SDL runtime or a JVM.
The root launcher was also invoked successfully from `/tmp` by absolute path.

The raster tolerance checks a width-3 polygon boundary dilated by a 3×3 maximum
filter, and requires fewer than 1.5% different pixels per image. The report
retains exact measured counts. This tolerance is a validation choice informed
by the preliminary AWT comparison; it is not a proof of universal visual
equivalence. The scan converter samples pixel centers with an even-odd rule.
There is no attempt to hide the raster difference by altering Java geometry.

### Timing result and interpretation

Schedules request renders at 30, 60 and 144 Hz, plus a seeded irregular schedule
with a long stall. Both programs receive identical timestamps and releases.
Uninterrupted interpolation agrees at common timestamps; after an interruption,
different schedules can produce different geometry because Java's `next()`
uses the last sampled `cx`. For example, the four schedules produce different
traces at the release at 2000 ms; C matches Java exactly within each schedule.
All converge again at 5000 ms. This is inherited behavior, not evidence of a
C-specific numerical discrepancy. The port deliberately does not replace it
with an event-time resampling algorithm.

These are controlled-clock comparisons. Live runs confirm host integration,
not actual 30/60/144 Hz presentation on physical displays. No historical applet
cadence claim or performance benchmark is made. Linux and Windows are untested.

## Reading the object-oriented to procedural transformation

| Java source structure | C transformation | Consequence for the study |
| --- | --- | --- |
| `cal2panel extends IdlePanel extends JPanel` | `Flora` data, an explicit SDL loop, `flora_render` and `event` | GUI inheritance/callback lifecycle becomes visible control flow |
| Eleven `efloat`/`eint` objects with methods | Five `FloatEase` and six `IntEase` records; free functions taking pointers | Encapsulation becomes a module convention, with explicit mutation |
| Static `FloraClock.time`, `now()`, `date()` | `now`, month and day passed to rendering/interpolation | No global mutable artwork clock; deterministic execution is explicit |
| Parallel preset arrays, capacity 14, eight entries | An immutable table of eight `Preset` records | Constants grouped by shape; no runtime allocation for presets |
| `Ctm` stack and growable x/y arrays | Local base matrix copies and an owned growable `Point` array | The two stack levels actually used by Flora need no generic stack |
| AWT drawing and `ImageIO` resources | CPU scan converter, SDL texture and owned STB RGBA images | Rendering and media ownership are explicit; rasterizer is a confounder |
| Garbage collection, exceptions and `finally` | `free`, SDL destruction, boolean results and cleanup paths | Lifetime/error-path code is part of the C adaptation cost |

The starting Java model is already mostly numerical/procedural inside methods.
Its only application inheritance relationship is the panel abstraction; the
interpolators and transform are composition. Therefore this experiment does not
measure removal of a deep polymorphic object model. C still uses structured
records; procedural code does not require flattening state into globals.

Unused Java members and generic methods (calendar arrays, unused dates, skew,
stroke, line and scale-query operations, the unused `startmorph`/`drawtime`
bookkeeping) are omitted. Constructor work becomes `flora_init`, while resource
loading is a separate fallible operation. The drawable behavior is the scope;
this is not a drop-in C library reproducing every unused `Ctm` method.

The adaptation includes 778 physical lines across C sources/headers, excluding
STB, tests and build scripts, versus 887 in the seven Java inputs. These raw
counts include comments and blank lines and cover different infrastructure
(Java framework versus a C scan converter and command-line harness). They are
descriptive only, not a complexity, readability or performance score. A future
comparison with the older port should hold input traces, toolchain, flags, SDL,
media and raster tolerance constant, and separately examine structure,
maintenance effort, execution costs and behavioral deviations. No conclusions
about the older implementation were drawn or used to design this one.
