# Flora Dragon

The page opens on the restored Calendar #3. On viewports at least 646 CSS
pixels wide, the archived tables appear at 120%. The 400 × 400 calendar
then occupies a 480 × 480 square. The pen uses the inverse display scale
so a cut always crosses the point under the pointer.

The Dragon carries the [SlashTheDragon wordmark](../wasm/web/slash-the-dragon.gif)
at the lower left. It uses [TikTok Sans](https://fonts.google.com/specimen/TikTok+Sans)
Regular at width 76, rendered into a 107 × 22 GIF with 16 grey levels.
The WebAssembly loader puts this image in the calendar's wordmark slot,
so the petals can cover it. The [original calendar](https://astrofra.github.io/maeda-experiment-from-flora-to-dragon/original/)
keeps the Shiseido artwork.

A short click or tap morphs the shape and color over two seconds. Hold the flower for
400 ms to see its outlines. Drag across a petal to cut it, then release
to fill the new shape. You can also start dragging immediately or focus
the canvas and press Enter to play across the page. A hold near the
center starts with a compact flower. Near the right edge the green petals
begin to separate. Enter starts close to the `u = 1.39` dragon study.

## Play across the page

| Gesture | Result |
| --- | --- |
| Move the pointer freely | Vary the extrapolation horizontally and the curve deformation vertically. Size increases with distance from the center. |
| Click or tap in the studio | Morph to the next pair of presets. Click again to continue from the current shape and color. |
| Hold still | Preview the outlines without changing the preset or cutting a petal. |
| Drag across a petal | Reverse the first fragment the stroke crosses. The outline stays open for as long as you hold. |
| Drag down with one finger | Grow the dragon toward the last paragraph while drawing the cut. Lift to keep that size and refill. |
| Release | Close and fill the altered petals. The cut and the selected generation survive. |
| Right-drag | Pull the ring into a chain horizontally and adjust spacing vertically. |
| Right-click | Switch between persistent outlines and filled petals. A new incision fills on release. |
| Scroll | Scrub forward and backward through inherited contours. Before the first cut it changes the copy count. |
| Shift + scroll | Change the number of copies from 3 to 57. |
| Space | Pause or resume rotation, transitions and recording. |
| R | Reset the studio and restore the English text. |
| Escape | Return to the original calendar and English text. |

The page treats movement of at least four CSS pixels as a drag. The pen
starts at the original press point so the first crossing counts even during
a quick stroke. Release starts closure immediately. It takes at most 180 ms
of animation time to fill. Cancelling a touch, losing pointer capture
or switching windows also ends the temporary outline.
The native macOS studio keeps its original hold-to-fill controls.

## Horizontal motion

Near the bottom of the page, a small sideways movement can bend the
petal and separate its copies in the same frame. The Dragon now eases
these changes over time. Pause the pointer and the flower settles on
the same shape and size as before.

The [model](../native-cpp-faithful/src/live/model.cpp) keeps the 65 ms
pointer response on both axes. It gives the geometry produced by recent
horizontal positions an exponential weight with a 150 ms time constant.
Each position uses the current height, morph and opening. The model
averages the four cubic curves at their displayed scale and the spacing
between copies, then applies the current incision and rotation once.
The pen follows the actual pointer and cuts the visible contour.

## Reaching the bottom of the text

A finger has no hover phase. Each touch segment first tests the current
contour at the actual pen coordinates. The same point then steers the
next frame. On a desktop, moving the mouse without pressing still steers
the dragon. The lower limit of this control is the bottom of the last
paragraph, even on a phone with empty space below the page.

The studio measures the radius of the open and closed contours at 257
horizontal positions along that lower limit. It does this on entry,
explicit changes to the shape, cuts, generations, copies or arrangement,
and changes in page dimensions. It interpolates those measurements
during a morph. The extra magnification grows quadratically with downward
movement. Shapes that already reach farther keep their lateral range.

The measurement is independent of the rotation angle. A tip reaches the
last line as it turns through the bottom of its orbit. The size stays
steady while the dragon turns. Drawing, hit testing and the bitmap trace
use the same enlarged petals around the calendar center.

## The sound of a cut

Sweep quickly through a petal to hear the three blades together. A slow
stroke makes the same incision in silence. A click, a stationary hold or
a sweep through empty space makes no sound.

The studio reports the first intersection of each stroke, including one
on release. The [web player](../wasm/web/incision.js) uses the speed of
that segment in the 400 × 400 calendar. At 240 pixels per second or faster
it schedules all three attacks on the same audio clock. Each blade gets
at least 5% of the mix. Two random split points divide the remaining 85%.
Another cut fades out the previous mix.

All [three recordings](../audio/CREDITS.txt) have 2 ms of lead-in before
first contact. In `unsheathe.wav` that contact is a scrape. Its louder
metallic impact follows 90.75 ms later. The generator matches levels on
the main impacts so the scrape keeps its natural dynamics. Only the
8-bit, 32 kHz mono WAV edits ship with the Dragon. Drawing still works
when the browser cannot play audio.

On iOS, tapping the flower once can unlock sound before the first slash.
If Safari still blocks playback after 800 ms, tap **Tap to enable sound**.
The button disappears when audio starts and leaves the flower alone.
The page requests the media playback session where available and waits
for the device to resume before playing a single silent frame. This
addresses WebKit's [silent switch behaviour](https://bugs.webkit.org/show_bug.cgi?id=251532)
and [gesture restrictions after a drag](https://bugs.webkit.org/show_bug.cgi?id=212117).
Returning from another app reactivates audio on the next gesture.
The calendar's `data-audio-state` attribute reports the Web Audio context
state in Web Inspector. It cannot confirm what comes out of the speaker.

## The click transition

The calendar still uses its recovered interpolators. In the Dragon, the
[studio](../native-cpp-faithful/src/live/model.cpp) uses the calendar's
two-second duration and cubic easing on both ends of the pointer range.
Halfway through, the parameters have travelled seven eighths of the way
to their targets. The tangent angle follows its full signed path. RGB
channels follow the integer rounding in [eint](../source/cfr/eint.java).

The studio builds each frame from the changing petal parameters before
applying the incision and closure. You can move, cut or scroll through
generations during the morph. A second click samples the current pair
and starts a new transition. Only incisions leave a fading outline.

## When a petal crosses the text

The WebAssembly build runs the [Flora Live](flora-live.md) C++ studio. Its
first frame inherits the running calendar's petal, size, color and rotation.
The ring and its displaced origins turn together about the center of the
400 × 400 calendar. While the pointer moves freely, the page edges define
the limits of the parameter field. During a drag, the pen and the petal
geometry use the same coordinates relative to the calendar, including beyond
the native studio's 960 × 960 bounds.

The original calendar uses its recovered Ctm tessellator. In the studio,
the [geometry code](../wasm/src/silhouette.hpp) samples each cubic before
rotation. Every copy uses the same vertices in the same drawing order.
Intact petals keep their even-odd fill. For a sealed incision, the studio
splits crossing segments and follows the outer boundary of the petal.
This fills enclosed loops while keeping even narrow openings connected
to the outside. Rotating a petal cannot change which loops are enclosed.

The [WebAssembly adapter](../wasm/src/dragon.cpp) projects the stroke and
fill with eight fractional bits per coordinate. The browser samples both
on the final two-pixel grid. The stroke stays sharp and the geometry can
move in smaller increments before a pixel changes.

Only the visible outlines of live petals mark the description, instructions
and italic restoration note. The [renderer](../wasm/web/dragon.js) records the exact
pixels of each outline. A filled petal hides any earlier lines beneath it
in the current frame. The pen and fading echoes are drawn afterward.

Each paragraph has its own persistent [contact mask](../wasm/web/trace.js).
Touched pixels remain opaque as the outline moves away. The spaces between
the paragraphs and the copyright line stay clear. The trace can cover the
“Original page” link to [Maeda Studio](https://maedastudio.com/1997/cal3/index.php?category=all&next=exists&prev=exists&this=flora_calendar).
Hover over the link or focus it with Tab to read it again.
HTML still sets the line breaks and remains readable to assistive technology.
The position of the text has no influence on the flower's motion.

## Reading the memory

Try holding the center, moving slowly toward the right edge, then bringing
the flower back inside its square. The bits remain where the edges crossed
the text. Sweep the corners of the page to reach the instructions and the
italic note below them. Repeated passes build up a black and white image
across all three paragraphs.

[The WebAssembly adapter](../wasm/src/dragon.cpp) captures a 64-byte record
from each live scene. The first eight Float32 values describe the pointer
in studio coordinates, scale, opening, fill, incision word, copy count and
preset pair. The other eight hold control point coordinates and an angle.
The three paragraphs use successive rows of a single circular buffer with
one record per two-pixel row. It fills on successive frames, then overwrites
the oldest record at most twelve times a second while the gesture or its
transitions change. Rotation alone can expose more of the bitmap without
erasing the last gesture.

Each square of 2 × 2 CSS pixels displays one bit. Neighbouring columns
alternate bits from a gesture value and a geometry value. The top quarter
reads the most significant byte of each float. Successive quarters read
the remaining bytes in descending order. After 128 columns the row
continues with the next byte of each float. Stable exponents form vertical
strokes. Small changes in control points break them into dots. Only the
part of a square touched by a visible outline appears.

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

The GIF is checked in. To regenerate it, run `python3 tools/prepare-wordmark.py`
with Pillow installed. The script downloads and verifies a pinned copy of
[TikTok Sans from Google Fonts](https://github.com/google/fonts/tree/dd7137463f65b214676ecbc34ae6a12564700a4f/ofl/tiktoksans)
(© 2024 TikTok Inc., SIL Open Font License 1.1). Only the bitmap ships.

```sh
./build-wasm.sh
npm --prefix wasm ci
npm --prefix wasm run test:dragon
```

The validator extracts both ZIPs under a path containing spaces and accented
characters, then checks each wordmark against its source GIF pixel by pixel.
It compares the rest of the opening page through the description at a fixed
date, animation frame and display scale. It samples a green to
blue morph at half-second intervals and interrupts the following morph.
It checks rotation about
the calendar, overflow, visible and hidden edges, all three paragraph masks,
access to the original page, binary pixels, ring wrap, idle retention,
incisions outside the frame, stationary holds, release after quick and
sustained cuts, touch cancellation, wheel input, secondary gestures,
scrolling, resizing and reset. The sound checks observe the Web Audio
nodes for two fast cuts and verify that slow cuts and misses stay silent.
Reference stills are in `wasm/build-dragon/validation/`.

The rotation test compares the colour order and filled area of all 13
copies over 90 consecutive frames at 60 Hz. It covers an intact flower
outside the calendar and a refilled incision that used to flicker.
To check the boundary calculation independently, run these commands
after the Dragon build.

```sh
c++ -std=c++11 -Inative-cpp-faithful/src -Inative-sdl2/src \
  wasm/validate-silhouette.cpp -o wasm/build-dragon/validate-silhouette
wasm/build-dragon/validate-silhouette
```

## GitHub Pages

Run `./publish-wasm.sh` to rebuild Flora Dragon, verify the package, and
copy the complete site into `docs/`. The script uses `rsync` and `shasum`.
It checks the published files against the same SHA-256 manifest and adds
`.nojekyll` for direct static serving. Commit and push the updated `docs/`
on `extrapolation` to deploy the [project page](https://astrofra.github.io/maeda-experiment-from-flora-to-dragon/).
