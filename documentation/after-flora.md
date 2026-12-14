# After Flora — The Unwritten Petal

A small exhibition of contemporary experiments after John Maeda’s *Flora Calendar*. It starts with the restored violet flower and follows three rules proposed in the [commission](extrapolation.md). The experiments use parameter space and have no random inputs.

## Run the exhibition

```sh
./run-java.sh --studio           # JDK 21 or newer
./run-java.sh                    # Restored Java calendar
```

Click the image to advance through the sequence. **Space** plays or pauses. Drag horizontally or use **← / →** to scrub. Hold **Shift** with the arrows for finer steps and use **S** to play at one-eighth speed. **J** jumps to the fold or to the halfway point in parameter space. **P** switches between the whole flower and the isolated petal. In the close-up it switches between the whole flower and the magnified seam. **R** opens the live restored calendar and returns to the paused study. **0** returns to the opening specimen. **F1** shows the shortcuts and **Esc** closes the window.

The 400 × 400 study frames use a fixed pointer at `(352, 200)`, a scale of `0.48`, and the restored index-based shading. In the calendar comparisons the date is October 2, 2024 and the ten-second rotation shares the same clock in all three journeys. The live calendar uses the local date and follows the pointer.

## 1. Green Has a Seam

The path runs from red (preset 5) to green (preset 7). The eight geometric parameters continue along `A + u(B - A)` from `u = −0.30` to `1.86`. The shape uses the native units of the original controls, including radians for the unwrapped handle angle. The palette stays red or green beyond the corresponding endpoint. Thirteen copies are still spaced on the original fourteen-slot grid.

A small, connected green stem pinches where the lower right cubic meets its mirror. In the continuous contour, contact occurs at `u = 1.150269352792`. Two crossings separate from that contact, then come together again at `u = 1.841982950766`. The close-up holds the same magnification on both sides. The large flower shows the recovered polygon approximation, whose visible pinch can arrive at a different sample because its control points are rounded before subdivision. [Plate 1](../reference/after-flora/01-green-has-a-seam.png) · [Normal and slow passage](../reference/after-flora/green-has-a-seam.mp4)

## 2. At the Width of a Line

The restored violet-to-blue transition unwinds the tangent angle by about **−364.62°**. The two endpoint orientations are only **−4.62°** apart on the shortest path. At around 360–580 ms the isolated petal shows lateral loops that read as small breaks and projections on the perimeter of the whole flower.

The axis detour adds `4u(1-u)D` to the straight path through parameter space. `D` cancels the three horizontal parameters `loarm`, `x` and `hiarm` at `u = 0.5` and turns the tangent to `−π/2`. The mirrored cubics retrace the symmetry axis. At **412.599 ms** the renderer receives all thirteen polygons, and the resulting image matches the empty calendar pixel for pixel. The second detour exchanges the side-anchor and tip heights at mid-progress, with an independent angular swing of `π sin(2πu)`. Both routes share the two-second ease-out and match the Java reference pixel for pixel at both ends. [Plate 2](../reference/after-flora/02-at-the-width-of-a-line.png)

## 3. The Seam Walks Out

The first render that changed my mind was a green flower with a black gap running through its center. The study lets the distance between the two crossings set how far each petal moves the origin of its successor. While that gap is closed, all copies share the original center. With the gap open, the hand-off follows the outgoing slot angle, then gradually straightens into rightward steps with an alternating vertical offset. The chain's origins are centered as a group. The copies turn toward a shared orientation while keeping the original scale and shade order. A few tips briefly pass the right edge of the fixed canvas. By `u = 1.59`, the ring has opened into a row of parallel folds.

I also tried carrying green (7) past yellow (8). It produced thin, evenly spaced spokes, some of which hit the frame at the chosen scale. The red-to-green seam gave the contour a more consequential role. My first hand-off trials produced another ring, which prompted the change in direction. [Plate 3](../reference/after-flora/03-the-seam-walks-out.png)

## Reproduce the figures

```sh
./run-java.sh --studio --verify
./run-java.sh --studio --render silence 0.2062994740159002 flower /tmp/flora-silence.png
./run-java.sh --studio --batch reference/after-flora/frames.tsv /tmp/flora-frames
python3 -m pip install -r tools/requirements-flora-analysis.txt
python3 tools/plot-after-flora.py --film   # Optional film requires ffmpeg
```

The batch manifest gives the exact normalized playback phase, study and view for each still. The plotting program builds the plates from the actual Java frames and writes exports under `dist/after-flora/`. The [three-page PDF](../reference/after-flora/after-flora-studies.pdf) collects the plates. PNG plates are 2304 × 1565 pixels. Whole flowers use Java’s original integer polygons without antialiasing. The seam detail magnifies the continuous cubic curves with antialiasing and marks the two computed crossings.

The eight presets, the four mirrored cubics, the cubic ease-out, the colour order and the pointer law come from the reconstruction. Extrapolation, the two detours and the hand-off are contemporary choices. The runnable sequence, interaction checks and sampled raster results were verified on macOS 14.1 arm64 with a Java 21 target and a JDK 25 runtime. The continuous contact times and the captured appearance describe these studies and do not establish Maeda’s intentions or the timing on a historical display. [Reconstructed source](../source/cfr/cal2panel.java) · [Java studio model](../desktop/src/studio/java/AfterFloraModel.java)
