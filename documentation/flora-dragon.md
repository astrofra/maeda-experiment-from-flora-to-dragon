# Flora Dragon

The page opens on the restored Calendar #3. A short click cycles the original
petals. Hold the button for a moment, start a cut directly on the flower, or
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
| Space | Pause or resume rotation and transitions. |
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

Only a live petal crossing the description can change the text. Its occupied
cells accumulate in a binary mask before the cut guide and afterimages are
drawn. English and Japanese share a rectangle with complementary masks. The
English line breaks still set its height. The paragraph has no influence on
the motion of the flower, and the page keeps its scroll position.

The Japanese sentence is from Banana Yoshimoto's *Moonlight Shadow*
(`ムーンライト・シャドウ`). It describes Hitoshi carrying a small bell.
[Yuka Mizuta's Osaka Kyoiku University thesis, chapter 2](https://www.osaka-kyoiku.ac.jp/~kokugo/nonami/99soturon/mizuta/mizuta.html) ·
[Shinchōsha edition of *Kitchen*](https://www.shinchosha.co.jp/book/135913/)

## Build and preview

```sh
./build-wasm.sh --dragon
./run-wasm.sh --dragon
```

The build produces `dist/wasm/flora-dragon.zip`. Extract the ZIP and serve
all its contents over static HTTP or HTTPS. The Japanese typeface is a bundled
WOFF subset for the sentence and its attribution, at weight 400, from
[Noto Serif JP](https://github.com/google/fonts/tree/8b0a1d0f5983c89bc2b93f1b5fb55f9e252744b5/ofl/notoserifjp).
The font license and checksums are in the ZIP.

```sh
./build-wasm.sh
npm --prefix wasm ci
npm --prefix wasm run test:dragon
```

The validator extracts both ZIPs under a path containing spaces and accented
characters, then compares their initial screenshots at a fixed date and
animation frame. It checks rotation about the calendar, overflow, contact-only masks,
incisions outside the frame, held refill, wheel input, secondary gestures,
scrolling, resizing and reset.
Reference stills are in `wasm/build-dragon/validation/`.

## GitHub Pages

Run `./publish-wasm.sh` to rebuild Flora Dragon, verify the package, and
copy the complete site into `docs/`. The script uses `rsync` and `shasum`.
It checks the published files against the same SHA-256 manifest and adds
`.nojekyll` for direct static serving. Commit and push the updated `docs/`
on `extrapolation` to deploy the [project page](https://astrofra.github.io/maeda-experiment-from-flora-to-dragon/).
