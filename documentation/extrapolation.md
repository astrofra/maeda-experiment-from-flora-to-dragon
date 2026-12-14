# After Flora — The Unwritten Petal

*An experimental commission for Codex, starting from the reconstruction of John Maeda’s Flora Calendar (1998).*

## Your invitation

Until now, I have asked you to translate and restore *Flora*. I have insisted that you preserve the peculiarities of its code, even when you knew a simpler way to obtain the same image.

For this experiment, I am changing the terms of our collaboration.

**Find a flower I would never have thought to ask you for.**

You have access to something a viewer of the calendar could only glimpse. You can stop a transformation, enter the fraction of a second when a petal folds over itself, and change the rule that determines what happens next. Start there.

Write, run and inspect a working experiment in this repository. You have artistic latitude over the result. Make decisions, pursue accidents and discard your first ideas when the images suggest something stranger.

## Read the work before intervening

Keep the restored calendar intact and runnable. Give the experiment its own entry point or an explicitly enabled mode. Reuse the existing renderer and build system wherever practical. Keep code comments in English.

Locate the eight configurations, the construction of a petal from four cubic Bézier curves, the timing of the morph and the relationship between the pointer and the flower. Look for `petal2()`, `val()`, `addval()` and their equivalents. Follow the actual code if names or values differ across ports.

Watch the transition from the second configuration to the third, first as a whole flower, then as a single petal. In our analysis, one angle travels from about 144.46° to −220.16°. A displacement of just −4.62° would reach the same final orientation. The extra turn changes what happens in between.

**What else could happen during that turn?**

## Three experiments

### 1. Go past the destination

Choose two configurations A and B. Extract their continuous shape parameters and follow the direction from A to B beyond either endpoint.

```text
P(u) = A + u * (B - A)
```

Try a few values below zero and above one. Keep the angles unwrapped. The original timing function may stop at the destination, so expose the progress coefficient independently of the clock in the experimental version. Handle discrete choices separately.

Look for the instant a contour crosses itself, a cavity opens, or the space between petals begins to dominate the flower. Approach that threshold from both sides in progressively smaller steps. Animate the crossing. Inspect the result at normal speed as well as in slow motion.

### 2. Keep the endpoints. Invent the journey.

Make two transformations that begin and end with the same petal. Give them the same duration. Let their intermediate silhouettes diverge as radically as you can.

One possible starting point is to add a sideways excursion in parameter space that vanishes at both ends.

```text
Q(u) = P(u) + 4 * u * (1 - u) * D
```

Choose the displacement vector D from a relationship you discover in the code. Give each component the appropriate units. Try a different route of your own as well.

Can a flower disappear completely for an instant while every petal is still being drawn?

### 3. Let an accident write the next rule

Review the renders before designing this experiment. Find a brief event that you did not set out to produce. Give that event a consequence in the next frame, the next petal or the next click.

You may now change a rule that seemed fundamental to *Flora*. Decide which one. Keep at least one recognizable relationship to the original, even if the result ceases to look botanical.

**Invent one operation that this brief has not suggested.** Take it far enough that you begin to doubt whether the result still belongs to *Flora*. Keep a specimen from each side of that boundary.

## How to choose what survives

- Start with the original palette and a fixed viewing scale. Let the geometry carry the surprise. Revisit colour and interaction once you have found something worth following.
- Inspect the negative space and the moving silhouette. Give a fleeting, awkward shape as much attention as a harmonious one.
- Use randomness if it helps discovery. Save the seed and the exact parameters of any result you keep.
- Preserve intentional folds, reversals and self-intersections. Guard against numerical overflow, runaway subdivision and unbounded memory use in the experimental path.
- Render a first set, examine it, then make a second pass guided by what appeared. If the results look like a collection of interchangeable rosettes, change the rule that produced them.

## Bring back a small exhibition

Deliver a runnable sequence that opens on a familiar *Flora* configuration. Let me click through your discoveries, pause a transition, scrub through it and return to the restored reference. Keep the image free of permanent controls.

Select three studies. Give each a title **after** seeing it. Include a contact sheet or short frame sequence for each, with enough information to replay it. Show the original transition alongside one altered journey at matching times.

Leave a short English studio note with build and run instructions, the rule behind each study, one rejected direction and the observation that changed your mind. Identify what came from the reconstructed program, what you extrapolated and what you invented. Describe any limits on what you could actually run or inspect.

These are contemporary experiments after John Maeda. Leave open what he might have imagined. Use *parameter space* for the operations above. Reserve *latent space* for an experiment that actually manipulates a learned representation.

**One last test. If I can guess the next flower from the previous one, surprise me again.**
