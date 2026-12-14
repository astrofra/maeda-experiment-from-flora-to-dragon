# John Maeda’s *Flora Calendar*: Artistic Choices in the Reconstructed Java Code

The reconstructed code contains several formal choices that directly shape the artistic experience: the construction of the petals, the way they transform, the organisation of colour, and the relationship between gesture and time. One particular feature of the angular interpolation is especially relevant to the restoration of the work.

This analysis is based on a static reading of the seven supplied Java files and an examination of two screenshots of the web reconstruction.

**A note on attribution.** `cal2panel`, `Ctm`, `efloat`, and `eint` are described as adaptations of a CFR decompilation. `FloraClock`, `FloraReference`, and `IdlePanel` clearly include reconstruction infrastructure. The mechanisms present in these files can therefore be analysed precisely, but their definitive attribution to Maeda would require comparison with the original bytecode or the restoration log.

## 1. The petal as a small drawing grammar

In `cal2panel.java`, the `petal2()` method constructs each petal from **four cubic Bézier curves**. The second half reuses the coordinates of the first while reversing their horizontal component, giving the contour bilateral symmetry.

Eight parameters control this construction: positions, Bézier handle lengths, and the orientation of certain tangents. They produce rounded, swollen, elongated, or pointed contours from the same underlying structure.

This is an identifiable formal choice: **defining a family of shapes through variations on a shared drawing structure**. The two screenshots demonstrate the breadth of this vocabulary, from the rounded pink flower to the spiky green figure.

In `doinits()`, eight configurations each associate a geometry with a colour. Clicking cycles through them in a fixed order. The work therefore contains a composed repertoire of shapes and colours, with calculated transitions between them. No random selection is involved in this mechanism.

## 2. A striking feature: some transformations take an angular detour

The parameter `d`, passed to `petal2()` under the name `rot`, sets the orientation of the Bézier handles that shape the contour.

Between the second and third configurations, it changes as follows:

| Configuration | Angle stored in the code |
|---|---:|
| Second shape | `2.52134` radians, approximately **144.46°** |
| Third shape | `-3.84251` radians, approximately **−220.16°** |

These orientations are close when expressed within the same revolution: their shortest angular difference is approximately **−4.62°**. However, `efloat.java` interpolates the numerical values directly. The handles consequently travel through **−364.62°**, almost one additional full revolution.

This produces a substantial event within the drawing: the control points rotate around their anchor point while their distances and the other dimensions also change.

**The transformation’s trajectory has a form of its own, which cannot be inferred from its two endpoints alone.**

These files do not establish whether the detour was deliberately sought, discovered through experimentation and retained, or simply accepted. Its effect is nevertheless encoded in the calculation. A restoration that automatically chose the “shortest angular path” would alter this transformation, even if it reproduced the initial and final shapes perfectly.

This is probably the most productive distinctive feature in this set of files for an analysis of restoration.

## 3. The impression of depth comes from drawing order

In `petal()`, the same petal is repeated around the centre. Its colour depends on its index in the loop:

```java
this.blend(col, Color.black, (float)i / (float)(n - 1))
```

The first petals are dark; subsequent petals become progressively brighter and are drawn over the preceding ones.

The impression of volume and spiralling therefore rests on three connected operations:

- Repeating a silhouette with a rotation.
- Progressively increasing its brightness.
- Superimposing the silhouettes in that order.

The screenshots convey this effect clearly: the image almost resembles a fan of thick surfaces, although the program fills flat polygons. **Execution order constitutes a compositional decision**, since it determines both what appears in front and what appears illuminated.

One small peculiarity should be retained in the analysis: `npetals` is set to 14, but the loop runs from 1 to 13. It therefore draws **thirteen petals**, at positions calculated using a divisor of 14. The variable name does not exactly describe the resulting figure. There is, however, no evidence that this discrepancy carries a symbolic meaning.

## 4. The speed of transformation is also shaped

The `efloat` and `eint` classes change the parameters over two seconds using a cubic easing function. In simplified notation:

$$
p(u) = p_{\mathrm{end}} + (p_{\mathrm{start}} - p_{\mathrm{end}})(1-u)^3
$$

Here, $u$ progresses from 0 to 1 over the transition.

The transformation starts quickly and then slows as it approaches its destination. Halfway through its duration, it has already covered approximately **87.5% of its numerical displacement**.

Dimensions, handle orientation, and the red, green, and blue colour components all use this principle. **Shape and colour transform together, with the same temporal articulation.**

The movement can be interpreted as having a quality of unfolding or softening. These are perceptual interpretations; the verifiable fact is that the movement has a precise profile that contributes to its character. Replacing this interpolation with a linear transition would noticeably change the experience.

## 5. The viewer’s gesture controls the flower’s appearance

In `redraw()`, size depends solely on the pointer’s distance from the centre:

```java
float sc = 0.1f + (float)Math.sqrt(dist) / (float)r.width;
```

The scale is capped at `0.6`.

The flower remains centred. Moving the pointer towards the centre makes it shrink; moving away makes it grow. Releasing the mouse button triggers the next transformation.

This arrangement assigns simple roles to the different elements of the interaction: pointer movement controls the figure’s extent, clicking triggers its transformation, and rotation continues automatically at one revolution every ten seconds.

This closely matches Maeda’s account in his 1995 essay **“Reactive Graphics”**: strengthening the viewer’s involvement with a temporal form through its immediate response to user input. The connection is supported by Maeda’s own writing, although the essay does not discuss this particular program directly. [1]

## 6. The calendar allows the flower to obscure the date

This is the feature most directly connected to the work’s meaning.

In `redraw()`, `drawdate(g)` is called **before** `petal(g)`. The flower can therefore cover the numerals, as it does in the supplied screenshots. There is no mechanism to keep the date in the foreground.

Moreover, the eight floral configurations are not selected according to the month or season. In this code, the displayed date and the succession of shapes follow separate rules.

This arrangement acquires particular significance in light of Maeda’s presentation of the work. He explains that these calendars were made for aesthetic reasons, with the intention of allowing users to waste time rather than save it. The text visible in the supplied screenshots also appears on his original page. [2]

The following interpretation is therefore defensible: **aesthetic activity can encroach on the space reserved for calendar information**. The code establishes the possibility of occlusion; Maeda’s statement supports the broader interpretation. That statement alone does not prove that every instance of the numerals being obscured was expressly intended.

## 7. The drawing engine contributes to the image’s material qualities

`Ctm.java` implements geometric transformations and the conversion of curves into polygons. Control-point coordinates are converted to integers before Bézier subdivision, whose calculations use a fixed-point representation.

These operations determine the contours actually displayed, their approximations, and their small changes during movement.

It would be excessive to treat every numerical rounding operation as an artistic intention. Nevertheless, **these technical choices contribute to the work’s observable appearance**. A smoother modern vector renderer could preserve the general geometry while changing its visual texture.

For an article, the analysis should distinguish **clearly identifiable compositional choices**, **the perceptible effects of implementation**, and **the artist’s intention, which requires additional evidence**. *Flora* offers a concrete case in which reconstructing the code reveals something that screenshots cannot convey: the ways shapes emerge, overlap, and transform are integral to the artistic object.

## Sources and materials

The code observations refer to the supplied reconstructed Java files:

- `cal2panel.java`: petal construction, shape configurations, colour progression, interaction, date display, and drawing order.
- `Ctm.java`: geometric transformations, curve subdivision, and polygon rendering.
- `efloat.java` and `eint.java`: parameter interpolation.
- `FloraClock.java`, `FloraReference.java`, and `IdlePanel.java`: reconstruction infrastructure, timing, reference output, and display/input handling.

Two supplied screenshots of the web reconstruction were used to relate the code to the visible composition.

1. John Maeda, [“Reactive Graphics,” essay 2 of 3 for *MdN Magazine*, May/June 1995](https://maedastudio.com/1995/mdn2/index.php?category=all&next=1995/mdn3&prev=1995/mdn1&this=reactive_graphics).
2. John Maeda, [*Calendar #3 “Flora”*, original project page](https://maedastudio.com/1997/cal3/index.php?category=all&next=1997/cal4&prev=1997/cal2&this=flora_calendar).
