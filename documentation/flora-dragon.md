# Flora Dragon

The page opens on the restored Calendar #3. On viewports at least 646 CSS
pixels wide, the archived tables appear at 120%. The 400 × 400 calendar
then occupies a 480 × 480 square. The pen uses the inverse display scale
so a cut always crosses the point under the pointer.

A short click cycles the original petals. Hold the button for a moment,
start a cut directly on the flower, or
focus the canvas and press Enter to play across the page. A hold near the
center starts with a compact flower. Near the right edge the green petals
begin to separate. Enter starts close to the `u = 1.39` dragon study.

## Play across the page

| Gesture | Result |
| --- | --- |
| Move the pointer freely | Vary the extrapolation horizontally and the curve deformation vertically. Size increases with distance from the center. |
| Click in the studio | Choose another pair of presets. |
| Drag across a petal | Reverse the first fragment the cut crosses. Release quickly to keep its outline open. |
| Keep holding after a cut | Closure begins after 0.8 seconds and the closed petals fill. A stationary hold can also refill a previous cut. |
| Right-drag | Pull the ring into a chain horizontally and adjust spacing vertically. |
| Right-click | Toggle closure and fill. |
| Scroll | Scrub forward and backward through inherited contours. Before the first cut it changes the copy count. |
| Shift + scroll | Change the number of copies from 3 to 57. |
| Space | Pause or resume rotation, transitions and recording. |
| R | Reset the studio and restore the English text. |
| Escape | Return to the original calendar and English text. |

## When a petal meets the paragraph

The WebAssembly build runs the [Flora Live](flora-live.md) C++ studio. Its
first frame inherits the running calendar's petal, size, color and rotation.
The ring and its displaced origins turn together about the center of the
400 × 400 calendar. While the pointer moves freely, the page edges define
the limits of the parameter field. During a drag, the pen and the petal
geometry use the same coordinates relative to the calendar, including beyond
the native studio's 960 × 960 bounds.

The browser draws the contours above the HTML on a transparent two-pixel
grid. The original Ctm tessellator subdivides the cubics. The browser uses
the even-odd rule for intact petals. After an incision, it also fills enclosed
loops by following gaps between scanlines, including beyond the viewport.

Only a live petal can mark the description. At each frame
[the trace](../wasm/web/trace.js) checks the occupied pixels before the
pen and echoes are drawn. A touched pixel permanently becomes opaque.
Every untouched pixel stays transparent above the original English text.
The HTML still sets the line breaks and remains readable to assistive
technology. The paragraph has no influence on the flower's motion.

## Reading the memory

Try holding the center, moving slowly toward the right edge, then bringing
the flower back inside its square. The bits remain where the petals crossed
the text. Sweep the corners of the page to expose more. When every pixel
has been touched, the paragraph is entirely black and white.

[The WebAssembly adapter](../wasm/src/dragon.cpp) captures a 64-byte record
from each live scene. The first eight Float32 values describe the pointer
in studio coordinates, scale, opening, fill, incision word, copy count and
preset pair. The other eight hold control point coordinates and an angle.
The browser copies these bytes into a circular buffer with one record per
four-pixel row. It fills the rows on successive frames, then overwrites
the oldest record at most twelve times a second while the gesture or its
transitions change. Rotation alone can expose more of the bitmap without
erasing the last gesture.

Each square of 4 × 4 CSS pixels displays one bit. Neighbouring columns
alternate bits from a gesture value and a geometry value. The top quarter
reads the most significant byte of each float. Successive quarters read
the remaining bytes in descending order. Stable exponents form vertical
strokes. Small changes in control points break them into dots. Only the
part of a square actually touched by a petal becomes visible.

The samples stay in memory on this page. There is no random source,
texture file, persistent storage or telemetry upload. R and Escape clear
the history.

## Build and preview

```sh
./build-wasm.sh --dragon
./run-wasm.sh --dragon
```

The build produces `dist/wasm/flora-dragon.zip`. Extract the ZIP and serve
all its contents over static HTTP or HTTPS.

```sh
./build-wasm.sh
npm --prefix wasm ci
npm --prefix wasm run test:dragon
```

The validator extracts both ZIPs under a path containing spaces and accented
characters, then compares their initial screenshots at a fixed date and
animation frame at the same display scale. It checks rotation about the
calendar, overflow, exact contact, binary pixels, ring wrap, idle retention,
incisions outside the frame, held refill, wheel input, secondary gestures,
scrolling, resizing and reset.
Reference stills are in `wasm/build-dragon/validation/`.

## GitHub Pages

Run `./publish-wasm.sh` to rebuild Flora Dragon, verify the package, and
copy the complete site into `docs/`. The script uses `rsync` and `shasum`.
It checks the published files against the same SHA-256 manifest and adds
`.nojekyll` for direct static serving. Commit and push the updated `docs/`
on `extrapolation` to deploy the [project page](https://astrofra.github.io/maeda-experiment-from-flora-to-dragon/).
