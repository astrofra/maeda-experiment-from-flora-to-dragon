# Flora Dragon

The browser opens on the restored Calendar #3 page. An ordinary click changes
the applet's petal as before. Hold the flower for about a second, or focus the
canvas and press Enter. The flower swells through the edge of its black square
and descends onto the description. Drag to steer its mouth. While the dragon
is active, scroll over the square to vary the extrapolation continuously from
`u = 1.20` to `u = 1.60`. Escape brings back the English text and the calendar.

## What makes the bite

The C++11 model takes the flower's current controls, color, size and rotation
at takeoff. It expands toward the red-to-green extrapolation from the
[dragon study](extrapolation.md), opening at `u = 1.39`. The crossing in each
petal displaces the next copy. Copies 12 and 13 rotate in opposite directions
around their own roots, giving the profile its two jaws. The WASM geometry
uses the restored applet's integer Bézier tessellator.

The browser draws the contours above the page in a transparent canvas with a
two-CSS-pixel grid. It samples the space between the lips while the mouth is
open. When they snap shut, the intersected cells in the description become
Japanese. English and Japanese share one rectangle with complementary binary
masks. The line breaks and height of the English copy still govern the layout.
The gaps accumulate on the page even when the dragon moves on. That ties the
replacement to an opening in the creature's geometry, in the same way that
the original crossings in the petal had already become a way to move its
successive copies.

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
animation frame. It checks the first overflow, binary masks and persistence
across bites, scrolling and resizing, wheel input, steering and reset.
Reference stills are in `wasm/build-dragon/validation/`.

## GitHub Pages

Run `./publish-wasm.sh` to rebuild Flora Dragon, verify the package, and
copy the complete site into `docs/`. The script uses `rsync` and `shasum`.
It checks the published files against the same SHA-256 manifest and adds
`.nojekyll` for direct static serving. Commit and push the updated `docs/`
on `extrapolation` to deploy the [project page](https://astrofra.github.io/maeda-experiment-from-flora-to-dragon/).
