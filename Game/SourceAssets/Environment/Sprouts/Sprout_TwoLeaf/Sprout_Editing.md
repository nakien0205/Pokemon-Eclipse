# Two-leaf pixel sprout

Updated 2026-09-18. Ready for owner visual review; acceptance is pending.

Open `Sprout_TwoLeaf.blend`. Its asset collection contains exactly three
independently selectable, unparented meshes: `Sprout_Stem`, `Sprout_Leaf_Left`,
and `Sprout_Leaf_Right`. Each leaf's origin is at its connection to the stem.
The left leaf rises more steeply; the right leaf extends more horizontally.
Each part has its own palette materials, UVs, and unit scale. Edit material
Base Color values or assign colors per face in Edit Mode. The leaf shapes and
pixel regions are authored mesh geometry, without a texture or script dependency.

The owner's supplied photograph defines the upright stem and two opposite oval
leaves. The photo itself, soil, lettering, and watermark are not used in the
asset. In-session ChatGPT Web / High addendum researcher
`01a0b4d8-c603-7062-818f-4fc2fb0f394f` found no confirmed exact sprout match in
USUM or Gamma Emerald. This is an original Solarus interpretation of the owner's
reference with the accepted stepped geometry and discrete palette treatment.

The [USUM route reference](https://bulbapedia.bulbagarden.net/wiki/Alola_Route_1)
was checked for context. The [Gamma Emerald developer material](https://undreamedpanic.itch.io/gamma-emerald-demo)
supports dimensional pixel art, not this exact sprout design.

Deliverables: editable `.blend`, separate-object `.fbx`, `_Preview.png`, and
`Sprout_Validation.json`. Preview lights and camera are separate and excluded
from the FBX. The three meshes passed closed-edge, positive-volume,
non-degenerate-face, UV, unit-scale, and independence checks. FBX reimport
preserved the three parts, vertex/face counts, bounds, palettes, face colors,
and UVs. The source reopened and its preview was rendered again. The live
Blender view was inspected at a useful review distance.

Unreal import, final in-game scale, animation, collision, placement, gameplay,
PIE, and Git publication remain separate work.
