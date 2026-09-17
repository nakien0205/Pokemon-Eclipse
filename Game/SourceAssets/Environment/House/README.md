# USUM player house exterior variants

Created directly in Blender on 2026-09-17 for owner review.

## Files

- `USUM_House_Variants.blend`: comparison and both editable house scenes.
- `USUM_House_Proportional.blend`: standalone proportional version.
- `USUM_House_Compact.blend`: standalone compact and exaggerated version.
- `House_Comparison.png`: proportional on the left, compact on the right.
- `House_Proportional_Front.png` / `House_Proportional_Rear.png`: proportional previews.
- `House_Compact_Front.png` / `House_Compact_Rear.png`: compact previews.
- `House_Validation.json`: inspection of the reopened comparison file.

In Blender, choose `House_Proportional` or `House_Compact` from the Scene selector
to edit the individual parts. `House_Comparison` uses collection instances for
previewing the two houses together. Preview cameras, lights, and backdrop are in
separate Preview collections and are not building geometry.

## Scope and direction

Exterior buildings only; no enterable interior, vehicle, surfboard, vegetation,
or furniture. The porch, stairs, railings, garage opening, and window tower are
architectural parts. Rear and hidden elevations are original interpretations
authorized by the owner, consistent with the front.

The proportional version follows the visible reference's overall architectural
relationships, not surveyed dimensions. The compact version reduces width and
depth, exaggerates roof height relative to the walls, and enlarges windows
relative to the facade. Absolute scale against the game trainer remains an
Unreal placement decision.

Architecture reference:
https://archives.bulbagarden.net/wiki/File:Player_House_USUM.png

Style reference:
https://undreamedpanic.itch.io/gamma-emerald-ea

Geometry and pixel textures were authored for these variants; no source-game
model or texture was imported. Each variant has its own materials and packed
image copies. The loose PNG textures are the common original authored swatches.

## Verification

Both front and rear renders were inspected. The comparison file was saved and
reopened in live Blender. Each house has 287 independently editable mesh parts,
3,458 triangles, UVs on all meshes, and four packed texture images. The reopened
mesh inspection found no non-manifold edges or zero-area faces. Standalone file
inventories contain the corresponding scene, meshes, materials, and images.

Owner visual acceptance was recorded on 2026-09-17. Unreal import, collision
authoring, map placement, and PIE verification were not part of this Blender
asset pass.
