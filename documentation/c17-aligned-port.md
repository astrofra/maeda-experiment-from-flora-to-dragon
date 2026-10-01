# C17 port with the C++ module boundaries

## 2026-10-01 — Request and controlled comparison

After discussing the independently chosen decomposition of `native-c17`, the
user requested a **new** C port with the same decomposition and responsibilities
as `native-sdl2`. This supersedes the earlier source-isolation constraint for
this new variant only: C++ application sources are now the explicit reference.
The independent Java-derived C port remains unchanged for comparison.

The repository and index were clean at the start. The implementation decision
is to add `native-c17-aligned/` and `run-c17-aligned.sh`, preserving existing
ports and archives. The new sources are translated from the C++ implementation,
not made by concatenating the earlier C files. The build uses the same classic
SDL 2.32.6 installation and STB revision as the native reference.

## Responsibility contract established before implementation

| C++ source | C17 counterpart | Responsibilities retained |
| --- | --- | --- |
| `flora.hpp` | `flora.h` | Date, Point, FloatTween, IntTween, Frame, Path, Calendar, fixture API |
| `flora.cpp` | `flora.c` | Dates, interpolation, matrix/Bézier operations, scan conversion, calendar composition, fixture files |
| `assets.hpp` | `assets.h` | Sprite/Assets representations, shared image access |
| `assets.cpp` | `assets.c` | Resource path, GIF decoding, one lazily loaded asset collection |
| `main.cpp` | `main.c` | Options, SDL lifecycle, input handler, smoke events, interactive loop |
| `stb_image.cpp` | `stb_image.c` | One implementation unit for the unchanged third-party decoder |

There are exactly four application/dependency compilation units, as in C++.
No separate easing, raster, path, date or fixture module is introduced.

Classes become data records with prefixed free functions; their contained state
and ownership stay in the corresponding records/modules. C++ constructors and
RAII become explicit initialization and cleanup, vectors become owned dynamic
buffers, streams become `FILE*`, and exceptions become checked return values
with caller-owned error messages. The lazy media collection remains module-owned
and gains explicit shutdown. These are documented C adaptations, not a claim
that source text or allocation machinery can remain identical across languages.

The integer scanline coverage, 64-bit Bézier intermediates, interpolation
operation order, input behavior and `SDL_Delay(5)` after each frame are preserved
from C++. This model uses elapsed time, not per-frame movement. It is intentionally
not switched to the different scheduler/rasterizer used by the independent C
port. Differential tests will compare actual C++ and C frame bytes and geometry;
Java remains an additional behavior reference.

Results below are added only after running the checks.

## Runnable implementation milestone

Apple Clang 15 compiled all four production translation units as strict C17,
with floating-point contraction disabled and warnings treated as errors for
application code. `--version` reported SDL headers/runtime 2.32.6. The baseline
18 captures, their geometry traces and the decoded-asset atlas are byte-identical
to fresh output from the existing C++ executable.

Both CTest checks passed (SDL smoke and invalid date), followed by a real Cocoa
smoke run. The inherited 450-frame smoke schedule exercised mouse movement,
release/morph, focus loss, resize, minimize, restore and quit with the same
assertions as C++. No first-port C algorithm was substituted into this version.

The C++ source has 262 physical lines in `flora.cpp`; the translation currently
has 434 in `flora.c`. Explicit allocation, checked I/O, dynamic line reading and
error propagation account for additional infrastructure within the same module.
These counts include comments/blank lines and are descriptive, not a performance
or complexity result.

## Differential validation milestone

The release report is [c17-aligned-comparison.json](../evidence/c17-aligned-comparison.json).
Reproduce it with `python3 tools/validate-c17-aligned.py --save-references`.
The implementation source milestone is `e6b694a`. The report records hashes of
every C/C++ application source/header and the unchanged Java sources, together
with the actual toolchain and SDL selection. Production uses a C-only CMake
project; a separate test project compiles the original C++ sources as an oracle.

The validator imports scenario generation and the Java image metric from
`tools/validate-c17.py`, and uses the existing Java numeric probe. It does not
execute or reuse the independent C application's algorithms. This keeps the
comparison inputs and measurement method consistent across the two experiments.

| Check performed | Observed result |
| --- | --- |
| Source inventory and compile commands | Four C units, two headers, corresponding one-for-one to C++ |
| 18 baseline frames | PPM bytes, geometry/color traces and media atlas identical to C++ |
| 65 extended frames | Identical to C++ across all presets, transition boundaries, months, off-canvas mouse, repeated releases and epoch-sized time |
| 36 captures at 30/60/144 Hz and irregular/stalled timestamps | Identical to C++ for each shared schedule; Java geometry/color traces also exact |
| 1,206 numeric samples | Float raw bits and integer results exact across C, C++ and Java |
| All 22 GIFs | Original/runtime hashes match; all three decoded atlases agree |
| Java raster difference over all 119 frames | Maximum 0.635625%; no differences outside the established contour band |
| SDL integration | Both C and C++ 450-frame smoke checks passed; C also passed with a real Cocoa window |
| Resource lifetime/error paths | Missing/corrupt first and last assets rejected; partial loads cleaned up; output-write failure reported |
| CLI/scenario validation | C/C++ agree on 11 invalid CLI cases, three valid CLI cases and six invalid scenarios |
| Scenario I/O | Long dynamically allocated comment and final line without newline processed |
| Relocation | Copied binary and external GIFs run from spaces/Unicode path with unrelated working directory, including a live scale-2 window |

The launcher was also run successfully by absolute path from `/tmp`. `otool -L`
shows only macOS system libraries/frameworks for the static-SDL C executable,
with no JVM, external SDL runtime or C++ runtime dependency.

The first validator run exposed an incorrect assumed path for the C++ oracle
binary: the reference CMake uses the top-level `CMAKE_BINARY_DIR`. The validator
was corrected to use `cpp-oracle/bin/flora`; application code was unaffected.

### Interpretation and remaining differences

This variant removes the earlier file-boundary and rasterizer differences from
the comparison. Easing stays in `flora.c`; fixtures also stay there rather than
moving into `main.c`. The shared image collection remains owned by `assets.c`.
`Calendar` still contains the framebuffer and interpolation records, and each
petal constructs and destroys a temporary `Path` with initial capacity 256.

Necessary adaptations are explicit: C uses named functions with state pointers,
explicit lifetime management, caller-owned error text, C standard I/O, and SDL's
monotonic performance counter in place of `std::chrono`. The single-threaded
local-date routine copies values from C `localtime`. The native-only variant
does not implement the C++ source's Emscripten resource-path branch.

The diagnostic `--version` and distinguishing window title are additions.
The C fixture parser checks numeric token boundaries and allocation/I/O failures
explicitly; equivalence is claimed for the documented scenario format, not for
every malformed string accepted incidentally by C++ stream extraction.

Matching the source responsibilities does not equate the standard libraries,
allocator internals or error-handling cost. No speed or memory benchmark was
performed. Image identity is established for the measured scenarios on macOS
arm64, not proven for all possible inputs or other platforms. The supplied
30/60/144 Hz timestamps are controlled scenarios, not display-refresh measurements.
As in the C++ source, sleep occurs after rendering, elapsed animation time keeps
advancing, and interrupted morphs depend on the last sampled interpolation state.

### Sanitizer completion

The entire suite also passed in a Debug build with AddressSanitizer and
UndefinedBehaviorSanitizer: [c17-aligned-sanitizers.json](../evidence/c17-aligned-sanitizers.json).
Frame, trace and numeric results agree exactly with the release build. The C
sources and STB are instrumented; the prebuilt SDL archive and macOS frameworks
are not. A separate 450-frame Cocoa smoke run of the instrumented executable
also passed. These checks detected no memory-access or undefined-behavior error
in the executed paths; they are not an exhaustive proof or a leak analysis.
