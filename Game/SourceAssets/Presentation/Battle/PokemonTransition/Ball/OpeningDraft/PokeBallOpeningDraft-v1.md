# Poke Ball opening artwork draft

Created: 2026-09-16
Method: built-in image generation with the approved PokeBallRotationSource.png as reference.
Artifact: PokeBallOpeningDraft-v1.png
Status: unfinished visual-review draft; not approved or imported into Unreal.

Six opening poses, read left to right across the top row, then the bottom row.

Known issues: the open frames duplicate the circular front button across both shell halves. The background is a painted checkerboard, not genuine transparency. Exact frame scale and anchor consistency are not validated.

A correction request failed with an image-service output moderation block (category: other), request ID 7f9ca486-b943-4fb6-9825-d5615d54ef64. No corrected output was returned.

## Original generation prompt

Use case: stylized-concept
Asset type: pixel-art Poké Ball opening sprite sheet, first artwork draft for Pokemon Solarus.
Input image 1 is a style and object-identity reference ONLY: the project's approved closed-ball rotation sheet. Create a NEW opening sheet; do not alter the reference.
Primary request: exactly six sequential frames in a clean 3-column by 2-row equally spaced grid, read left to right then top to bottom. The same classic red-top white-bottom Poké Ball opens on its rear hinge. Frame 1 closed; frame 2 seam just separates; frame 3 quarter-open; frame 4 half-open; frame 5 almost fully open; frame 6 fully open. The red upper hemisphere rotates backward/up around the rear hinge, revealing a simple light-gray inner shell; the white lower hemisphere stays completely fixed in position, size, and orientation across all six frames. The halves stay connected at the rear hinge. Preserve the small circular front button design and physically coherent hinge motion.
Style: match reference's chunky crisp pixel art, heavy black stepped outlines, red top, white/light-gray bottom, charcoal rim, restrained stepped shading and top-left highlight. No smooth vector edges, no photorealism.
Composition: same fixed slight elevated three-quarter front view in every frame, button facing camera slightly left as in the first reference ball; no spinning or camera changes. Constant lower-shell anchor and ball scale within each cell. Reserve enough headroom in ALL cells for the fully opened lid. Each frame fits fully in its own cell with generous equal margins. Clear separated silhouettes, no contact between cells.
Background: genuinely transparent alpha background; do not draw or copy a checkerboard, white backdrop, grid lines, labels, numbers, or ground shadows.
Scope: shell artwork only. No glow, bloom, energy, particles, beam, Pokémon, trainer, scenery, text, logo, or watermark. This is a reviewable first art draft, not a finished engine import.

## Unsuccessful correction prompt

Edit this six-frame Poké Ball opening sheet. Preserve its six opening poses, 3-column by 2-row layout, chunky pixel-art style, palette, rear hinge, and red lid/white lower shell identity. Correct the hardware: each Poké Ball has exactly ONE circular front button, attached to the red upper lid; erase the duplicated button from every white lower shell and replace it with the uninterrupted black rim and white shell shading. Keep the lower shell fixed at identical relative position and size in every cell. Remove the entire checkerboard background and all gray/white squares outside the ball silhouettes: output genuine transparent alpha, NOT a drawn checkerboard, no backdrop. Shell artwork only, no effects, text or labels.
