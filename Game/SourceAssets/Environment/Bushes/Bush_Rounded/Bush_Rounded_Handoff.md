# Layered round bush revision

2026-09-18. Ready for owner visual review, not yet accepted.

## Files

- `Bush_Rounded.blend`: standalone source with editable leaves and preview rig.
- `Bush_Rounded.fbx`: 324 separate leaf meshes, materials, and UVs; preview rig excluded.
- `Bush_Rounded_Preview.png`: complete bush render.
- `Bush_Rounded_LeafSides.png`: one leaf shown from its front and back.

## Construction

The rejected oval-shell design was replaced with nine staggered circular layers
centered on X=0, Y=0. Dark leaves begin near ground level, stand upright, and
bend outward. Upper layers narrow toward the crown. The 198 outer leaves are separate
objects; no solid core or oval shell remains. Leaf origins are at their bases.
The irregular outline comes from overlapping leaf tips and differing heights.

The interior now contains 126 additional overlapping leaves in seven staggered
tiers, grouped in `Bush_Rounded_InteriorLeaves`. Their shaded green palettes
fill the empty views through the bush while preserving the original outer
leaf geometry and transforms. Interior leaves are independently editable and
retain 12 mm thickness and matching colors/veins on both sides.

Every leaf has 0.012 m of local-depth thickness. This is geometry, not a
backface shader trick. The two broad faces have matching colors and vein
markings, and the edges have the outline material. These are editable mesh
material assignments; no external texture image is required.

The retained bright/dark direction is approximately one third bright upper
foliage and two thirds dark lower foliage in the saved review view. The palette
assignment measured 33.52% bright before the thickness increase; thickness can
slightly change projected coverage. Interior foliage also affects the visible
ratio; the earlier measurement describes the outer leaves only. This is not
an all-angle color ratio.

## Verification and preservation

The source was reopened and saved as a normal Blender workspace. All 324 leaves
have UVs, closed manifold geometry, positive volume, and 12 mm thickness.
38,016 outer and 24,192 interior paired front/back surface cells were checked
for matching materials.
The lowest vertex is at Z=0. The complete render and the front/back close-up
were inspected. Unreal import and owner visual acceptance remain separate.

The original `Bush_LeafCluster` source, FBX, and preview hashes are unchanged.
The existing flower corrections were preserved without mesh or palette changes
in `../../BushFlowers/BushFlower_Review.blend`; their individual source files
and exports were not updated during this bush-only correction.
The standalone `Bush_Rounded.blend` is authoritative for the interior-fill
revision. The separate review workspace and combined gallery were not refreshed
with the added interior leaves.

A recoverable pre-revision workspace is stored at
`../../BushFlowers/BushFlower_BeforeLayeredBush_20260918_110139.blend`.
The pre-interior bush is preserved locally as
`Bush_Rounded_BeforeInterior_20260918_110935.blend`.
