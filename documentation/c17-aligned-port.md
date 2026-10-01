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
