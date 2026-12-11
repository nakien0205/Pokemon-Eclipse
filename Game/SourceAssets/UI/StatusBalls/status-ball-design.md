# Status ball design rules

Pixel-art rules for the status balls. They come from the owner's hand edit of
the poison ball (2026-12-08), which replaced the agent's version as the main
file. Apply them to every status ball.

## Canvas and palette

- Native 64x64, one image pixel per grid cell, transparent background. Scale
  up only with nearest filtering.
- Use only the ball's palette (see `StatusBall_Poison_Pixel_grid.txt`). No
  anti-aliasing. Exported files must hold exact palette values; snap any
  colour that drifts by ±1 RGB on export before saving.
- Light comes from straight above (owner decision 2026-12-09, from the
  paralysis ball). Shading is left/right symmetric: the lower shell and the
  status material must match when flipped horizontally. Only the status
  emblem (skull, lightning bolt) may break the symmetry. Poison and Burn were
  made under the older top-left rule; Paralysis, Freeze and Sleep keep their
  source shading (owner choice). None of them have been redone.

## Shading

- The side away from the light never uses the light tone (`J`). The shadow
  side runs base (`I`) -> shadow (`H`) -> fold shadow (`G`) at the very edge.
- Each area uses 2-3 tones, not the whole ramp side by side.
- Contact shadow (`F`) is only for deep pockets and drip tips.
- Overlapping slime layers read through shape contrast: a clear dark pocket
  (`F`/`G`) right next to a clear lit lobe (`I`). Not through speckled
  gradients.

## Recipes

- Bubble / round object: exactly 3 tones. Highlight `M` at top-left, body
  `I`/`J`, a shadow rim `H` at bottom-right. No `G` or `F`.
- Slime drip: body `I`, a vertical `M` highlight streak about 2 pixels long,
  tip `F`.
- The skull sits on the slime: slime runs continuously under the jaw. Black
  starts only around the button; the skull never floats over a black gap.

## Lower half

- Every status ball uses the same lower half, pixel for pixel: the Freeze
  ball's white shell, band and button, with shell colours `O` #F5F4F9, `P`
  #E5D6EB, `L` #C3B2DA, `R` #A693C5. Only status material that hangs over it
  (drips, flames) may differ. It is never animated.

## Geometry

- Circles (button disc, ring, bubbles) are drawn clean and symmetric, e.g. the
  button disc is 11x11 with rows 5-7-9-11-11-11-11-11-9-7-5. Never copy a
  lopsided shape from an AI reference; use the reference for layout only.
- Outer curves step smoothly; remove single-pixel bumps.

## Outline

- A black (`B`) outline is 2 pixels thick: thicken 1-pixel runs, thin 3+ pixel
  runs (no 3x3 block of `B`).
- Where two outlines meet, they share one 2-pixel outline. Keep the round
  silhouette of the object in front (bubble, button); cut the excess black
  from the shape behind it.
- Exception: the black equator band around the button is a surface of the
  ball, not an outline, and may be thicker. Its edge against the white shell
  still follows the 2-pixel rule.
