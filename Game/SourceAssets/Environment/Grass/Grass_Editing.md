# Pixel grass source handoff

Updated 2026-09-18. Ready for owner visual review; acceptance is pending.

## Open and edit

Open `Alola_grass.blend`. The scene selector contains three deliverables:

| Scene | Editable content |
| --- | --- |
| `Grass_Tall` | `Grass_TallUpright` (13 blades) and `Grass_TallSpread` (11 blades), retaining the original two tall-grass variations |
| `Grass_Short` | One seven-blade low clump |
| `Grass_PatchPreview` | A review arrangement of 20 tall clumps and nine short clumps; 309 separate blade objects |

The file opens on the patch. Select blades directly in the viewport or Outliner.
Every blade is a closed, thick mesh with its own transform and root pivot, unit
scale, UVs, and stepped contour. No parenting or hidden geometry generation is
required. The five `Grass_Pixel_*` materials supply discrete face colors; edit
their Base Color or reassign selected faces in Edit Mode. These shared palette
materials intentionally coordinate the grass colors; make a material single-user
if a particular blade needs a unique palette. Preview geometry is an independent
snapshot: editing patch blades does not update the source clumps, or vice versa.

The tall scene places the two variants side by side for editing. FBXs center each
clump's base at the origin; they omit the display offsets. Source sizes are in
meters. Final in-game scale remains a later import decision.

## Deliverables

- `Alola_grass.blend`: authoritative editable source for all three scenes.
- `Grass_TallUpright.fbx`, `Grass_TallSpread.fbx`, `Grass_Short.fbx`: separate-object exports.
- `Grass_Tall_Preview.png`, `Grass_Short_Preview.png`, `Grass_PatchPreview.png`: rendered previews.
- `Alola_grass_preview.png`: refreshed compatibility copy of the patch preview.
- `Grass_Validation.json`: per-mesh and FBX reimport evidence.

The patch is a review scene, not a fourth standalone grass variant. Its cameras
and lights live in `*_PreviewOnly` collections and are excluded from exports.
The separate added sprout is at `../Sprouts/Sprout_TwoLeaf/`.

## Backup

`Grass_BeforePixelRebuild_20260918_211112/` (local only (git-ignored)) preserves the previous files, verified
by SHA-256 before replacement. `Grass_CurrentSession.blend` also preserves the
then-open Blender session after saving it. `RetiredFromActiveFolder/` holds the
original recipe and texture moved out of the active folder after matching their
backup hashes. They describe the old grass and are not rebuild dependencies for
this revision. `.blend1` files are automatic backups, not authoritative sources, and are local only (git-ignored).

## Research and design boundary

In-session ChatGPT Web / High researcher:
`01a0b4d3-3ab3-7653-bda9-95e5e0c2ea0b`.

[USUM Route 1](https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/walkthrough/melemele-island/route-1-gotta-catch-em-all)
and [the Professor's Lab area](https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/walkthrough/melemele-island/route-1-the-professors-lab)
support dense tall-grass strips and fields with readable boundaries.
[Gamma Emerald's developer page](https://undreamedpanic.itch.io/gamma-emerald-ea)
supports dimensional pixel art and real-time lighting. Exact blade topology and
palette rules were not confirmed. The owner selected stepped mesh cells,
discrete shading, and a clear tall/short distinction. The existing accepted
`Bush_LeafCluster` preview supplied the local broad-shape/color-block reference.
Short grass as a separate module and these exact designs are Solarus choices.

## Verification

All 340 grass meshes, including independent preview copies, passed closed-edge,
positive-volume, non-degenerate-face, UV, unit-scale, and independence checks.
All three grass FBXs reimported with matching part counts, vertices, faces,
palettes, face colors, and UV presence; maximum bounds difference was under
0.00000003 meters. The source reopened with all three expected scenes and mesh
counts, and previews were rendered again from that reopened source. The live
editor view was inspected and saved at a useful review distance.

Unreal import, collision, animation, map placement, gameplay, PIE, and Git
publication were not performed.
