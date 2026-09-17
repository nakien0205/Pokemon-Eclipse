# Pokemon release burst - blocky pixel artwork v2

Date: 2026-09-16
Method: built-in image generation followed by a targeted framing/background edit.
Artifact: PokemonReleaseBurst-pixel-v2.png
Status: revised artwork for owner review; not imported or implemented.

## Owner-directed flow

1. Ball reaches its release spot.
2. Play the small flash based on the previous concept's top-left image.
3. Play the expanding burst based on the previous concept's top-middle image.
4. Play the new large explosion.
5. From that explosion, energy slowly forms the current incoming Pokemon, matching that Pokemon's actual field sprite.

The owner requested blocky pixel art. The previous swirl and fading-particle designs are not retained. The first two source designs are retained in concept and redrawn in the requested style. The third is the new peak explosion, shown at the right of the sheet.

## Dynamic formation requirement

The later formation must derive its shape from the current Pokemon's actual sprite, including the appropriate front/back view. It cannot use one fixed creature silhouette or one baked formation animation shared by all Pokemon. The shared three-stage burst artwork ends at peak explosion. Runtime formation, durations, sprite-mask treatment, alignment and handoff to normal idle remain implementation work; no runtime behavior was changed in this artwork task.

## Artifact limits

The latest sheet uses an intentional black review background after the generator painted a checkerboard despite the alpha request. It is not a transparent texture. Complete outer rays are visible. Frame extraction, exact anchor alignment, pixel-grid consistency and runtime playback are not validated.

## Initial prompt

Use case: style-transfer
Asset type: three consecutive Pokemon release VFX keyframes in chunky pixel art.
Input image 1: previous 6-panel concept sheet. Keep ONLY the designs in its TOP-LEFT and TOP-MIDDLE cells. Discard the other four designs completely. Redraw the first two with the new pixel art style and add one NEW larger explosion as the next frame.
Output: a single wide horizontal strip of exactly THREE equal square cells, ordered left to right. All share the same centered anchor and consistent pixel scale. No labels, no text, no dividers.
Frame 1: faithfully translate the reference TOP-LEFT small compact cyan-white starburst into blocky pixel art; bright white core, narrow stepped rays and sparse square motes. Total effect diameter about 30% of cell width.
Frame 2: faithfully translate the reference TOP-MIDDLE larger outward-radiating burst into blocky pixel art; broader white center with outward radial rays and detached bright pixel fragments. Diameter about 55% of cell width.
Frame 3 NEW: a BIG explosive release of white-hot cyan energy, a dramatic clear continuation of frame 2 at peak expansion. An irregular dense white central blast with layered jagged pixel-cluster lobes, strong outward radial spikes, chunky cyan outer edges and scattered square energy fragments. Diameter about 85% of cell width. This must read as a powerful explosion, substantially larger and fuller than frame 2, not a thin star, not a swirl, not smoke, not a solid ball. All artwork stays inside its cell with margins.
Style: deliberately LOW-RESOLUTION BLOCKY PIXEL ART, roughly 64x64 logical pixels per frame enlarged with nearest-neighbor. Large visibly square pixel clusters, staircase diagonals, hard square edges, limited palette of pure white, pale ice-blue, bright cyan, medium blue. Flat discrete color bands. ZERO smooth gradients, ZERO blur, ZERO antialiasing, ZERO soft painted bloom. Preserve the white-hot center and cyan color language from the reference.
Background: actual transparent alpha outside the colored pixel clusters; never paint checkerboard squares. No scene or floor.
Flow is arrival flash -> expanding burst -> big explosion. STOP AT THE BIG EXPLOSION. The later energy formation will dynamically match the current Pokemon sprite in the game, so NO Pokemon shape, NO generic creature silhouette, NO forming figure, and NO fourth stage in this image.
No physical ball, ball shell, hinge, debris, trainer, creature, typography or watermark. Artwork for visual review.

## Final refinement prompt

Refine this exact three-stage cyan-white pixel-art release sheet. Preserve all three designs, their sequence, palette, coarse blocky pixel clusters and the dramatic size increase. Fix framing: fit each complete effect inside its own equal square cell, with at least 10% empty margin on every side. Especially reconstruct the clipped top and bottom rays of the third explosion and shrink that third effect only enough to show its entire silhouette and every detached particle. Keep the third explosion distinctly larger than the second. Align centers horizontally at the same vertical position. Replace EVERY checkerboard square outside the effects with perfectly uniform pure black #000000 as a clean preview background. No checkerboard anywhere. The background is intentionally black for this visual-review draft. Exactly one horizontal row of three cells, no borders, no text, no added stages, no ball or Pokemon. Preserve sharp pixel edges and discrete color blocks; do not add soft blur, smooth gradients or antialiasing.
