# Flora Live

A native macOS experiment after John Maeda’s *Flora Calendar*. The studio starts with the red petal from the restored calendar. A mouse movement can send its shape beyond green, an incision can change the order in which the pen reads its fragments, and the altered contours can become filled petals again. The canvas is black and the pen stays 2.15 logical pixels wide.

## Play

Open `Flora Live.app` from `dist/native/macos-arm64/`, or extract `Flora Live.zip` and open the application from its new location. The supplied build targets Apple Silicon and macOS 14 or later.

| Mouse input | What changes |
| --- | --- |
| Move horizontally | Scrub along the line between two presets and continue past either endpoint. |
| Move vertically | Above the middle, bend toward the zero-width axis. Below it, exchange the two heights and swing the tangent. |
| Click | Choose another pair from the original repertoire. |
| Drag across the drawing with the primary button | Cut the first contour fragment the gesture crosses. The reversal passes into later generations. |
| Keep the primary button held | After 0.8 seconds the altered petals begin to close and fill. |
| Drag with the secondary button | Pull the ring into a chain horizontally. Change the spacing vertically. |
| Secondary click | Open the contours or close and fill the altered petals. |
| Scroll after an incision | Move forward or backward through the inherited contours, with a continuous transition between generations. Scrolling also works while holding the primary button. |
| Shift + scroll | Change the number of copies from 3 to 57. Before the first incision, ordinary scrolling also changes the copy count. |

Tip for exploring the most recognizable seam. Move toward the green side, slightly right of where green first appears. Secondary-drag right and down, scroll up, and then cut across a bright edge. Keep holding to fill the outlines and scroll in either direction to explore the inherited forms. Release within 0.8 seconds of the cut to keep working with the outlines. Moving into the upper half can make that same family flatten into thin curves. Position also changes size through its distance from the center.

**Tab** switches to the restored calendar. **R** resets the studio, **F** toggles full screen, **Space** pauses the studio and **Esc** exits. The **?** button or **H** opens the guide. The restored calendar view uses the original assets and mouse release behavior. Secondary click on a trackpad uses the macOS secondary-click gesture.

## Build and verification

```sh
./build-flora-live.sh
```

The build needs CMake and Apple’s C++ toolchain. It uses an installed static SDL2 when available. Otherwise it downloads, verifies and builds [SDL 2.32.6](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.6) inside the build directory. Set `SDL2_DIR` to select an existing static build. The script assembles the `.app` and ZIP, copies the twenty-two recovered GIFs as resources, renders the icon from the studio, and signs the bundle ad hoc. The executable loads only system frameworks and libraries at runtime. The distributed build is arm64 and was tested on macOS 14.1. It is locally signed and has not been notarized.

```sh
app='./dist/native/macos-arm64/Flora Live.app/Contents/MacOS/Flora Live'
"$app" --verify
"$app" --smoke-test
mkdir -p dist/flora-live/gallery
"$app" --gallery "$PWD/dist/flora-live/gallery"
```

## What the mouse inherits

The faithful C++ panel supplies its eight presets, the recovered palette, and a separate calendar view. The experiment evaluates the four mirrored cubics continuously and divides them into sixteen fragments. A cut reverses one fragment relative to the arriving pen position. In each successive generation a reversal passes to the next and third fragment addresses. Two writes to the same address cancel by XOR. The wheel travels in either direction through the resulting cycle. The renderer interpolates the corresponding Bézier controls between generations and then applies the continuous closure. The selected generation stays in place when scrolling stops. A new cut branches from the nearest generation. The live state retains the bounded cycle of sixteen-bit words and at most five afterimages.

The seam between two crossings becomes a distance passed from one copy to the next. Dragging with the secondary button adds an offset even in a shape without a crossing. Opening the layout aligns the copies and redirects their succession into a chain. A sustained primary press or a secondary click distributes the endpoint offset along the inherited path with a cubic correction. Core Graphics resolves the filled loops and their enclosed holes when closure is complete. These procedures extend the phase-one [parameter studies](after-flora.md) and the phase-two [gesture histories](after-flora-2.md) in a single live instrument.
