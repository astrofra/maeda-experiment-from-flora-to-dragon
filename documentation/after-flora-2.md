# After Flora II — What the Flower Leaves Behind

[Watch the two histories](../reference/after-flora-2/two-histories.mp4). History A is on the left. The recording runs for eleven seconds and has no captions or audio.

```sh
./run-java.sh --studio-2
```

Drag across a line and release to write a change into the next contour. A click near a line makes a short cut. The red stroke fades before the next contour appears. Press **A** or **B** for either replay, **C** for both, and **R** to return to a fresh playable page. **Space** pauses, **F** toggles full screen, **F1** shows the shortcuts, and **Esc** leaves full screen or closes the window.

## Studio note

The seed is the blue petal from the restored Java calendar. Its four mirrored cubic curves each undergo two midpoint splits, following the construction used in `Ctm.BCurve()`. I kept the continuous cubics for the pen strokes. The original subdivision uses a fixed-point polygon approximation. [Source for the contours](../desktop/src/main/java/cal2panel.java) · [Recovered drawing operation](../desktop/src/main/java/Ctm.java)

A crossing toggles the first visible fragment touched by the gesture. When the pen reads a fragment backwards, it puts that fragment’s new start under the current nib. The pen then continues from the other end. This moves the remainder of the contour while retaining the shape of the individual fragment. At each birth a reversal also writes into two neighbouring positions. Paired writes cancel. The inherited instructions fit in sixteen bits, the page keeps ten contours, and the incision fades in under half a second.

Both histories use the same sequence of Flora colors on black. The palette starts with the blue seed, and the colors are lifted toward white to stay legible in thin strokes. A contour has the same 2.15-pixel stroke in both histories.

The first auditions put more ink on selected fragments or lifted the pen over them. I dropped the ink version after the moving comparison because the marks still read as annotations on the same flower. Reversal made the gesture feel like editing the pen’s route. I did not expect the twelfth contour to come so close to closing in A. Both histories reverse ten fragments in that generation. The ends land 5.4 pixels apart in A and 153.0 in B. [Studio contact sheets](../reference/after-flora-2/studio-contact-sheets.pdf)

At logical tick 227 the pointer is at `(134, 73)` in both histories, with one press and three descendants each. The shared stroke crosses fragment 1 in both. At ten seconds the first contour is off the page and the incisions have faded. The color renders differ at 25,401 pixels. Replaying A gives the same pixels again.

## From line to flower

Press **M** to watch the twelfth contour of each history close and take on a surface. The two paths use the same scale and the same nib. [Animation](../reference/after-flora-2/rematerialization.mp4) · [Four stages](../reference/after-flora-2/rematerialization.png)

The closure distributes the endpoint offset across the existing curves. If the end is displaced from the start by `d`, a point at normalized path parameter `s` is moved by `−d(3s² − 2s³)`. The start stays in place, the end returns to it, and both endpoint tangents stay intact. The implementation applies the correction to the cubic controls. The contour can still cross itself. A vector fill resolves the crossings, joins the lobes along the stroke and fills enclosed holes.

Each solid shape becomes a petal. It is repeated in thirteen of the original fourteen angular slots, with the original progression of shades. A gives a long, jagged corolla. B gives a small, tight one at the same scale. The surface keeps the geometry inherited from the earlier cuts.

## Reproduce the recording

```sh
./run-java.sh --studio-2 --verify
python3 -m pip install -r tools/requirements-flora-analysis.txt
python3 tools/export-after-flora-2.py
python3 tools/export-after-flora-2.py --rematerialize
```

The export also needs `ffmpeg`. It renders all three audition routes and writes the movie and contact sheets under `dist/after-flora-2/`. The matching histories run on a 60-tick clock. The movie captures every second tick. The full-screen Swing auditions and a live drag were exercised on macOS 14.1 arm64 with JDK 25 targeting Java 21. I reviewed timed frames from those full-screen windows. Other platforms and physical display latency were untested.
