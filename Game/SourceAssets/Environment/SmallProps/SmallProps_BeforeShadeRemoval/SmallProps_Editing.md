# Small props — source handoff

Updated 2026-09-18. Ready for owner visual review after the requested pixel correction; not owner-accepted.

## Editable sources

Each folder contains its matching `.blend`, separate-object `.fbx`, and `_Preview.png`:

| Folder / asset | Independently editable parts |
| --- | --- |
| `Sign_TrainerTips` | 8 meshes: support, board, face, heading panel, pixel lettering, three information lines |
| `Item_PokeBall` | 5 meshes: upper shell, lower shell, equator band, button rim, button |
| `Stair_WoodStraight` | 18 meshes: six riser bodies and twelve tread planks |

Open the standalone source to edit. Select parts directly in its asset collection. Edit colors through the named `PixelPalette` material slots; Edit Mode face selection controls the pixel pattern. Parts have independent transforms, unit scale, and no parent. Pixel lettering is mesh geometry, not a live font field; the `Text` custom property records its wording but does not regenerate it.

`SmallProps_Review.blend` contains a combined review scene and snapshots of the individual source scenes. Its display copies are independent meshes, not collection instances. It is not a live link: changing it does not update the standalone files. `SmallProps_Review.png` shows all three together.

## Pixel correction

The owner rejected the initial smooth-looking treatment and explicitly directed inspection of Flowers and Bushes. The orchid preview, rounded/cluster bush previews, and linked read-only petal/leaf data were inspected. Their pixel treatment uses stepped mesh contours, discrete flat face colors, colored rims, and small palettes; inspected materials have no image textures.

The props now use the same mechanism. The sign has stepped corners, colored borders, pixel lettering, and cell-based wood details. The ball uses a grid-sampled solid spherical form, stepped circular button, and discrete shade/highlight regions. The stairs use flat rectangular mesh cells for wood grain and border colors. Their exact shapes and palettes remain Solarus interpretations.

No image textures or baked textures are required: palette materials and face assignments are stored in the sources and FBX. Preview lighting remains independent. This is geometry-based pixel styling, not a screen-resolution postprocess.

## Research boundary

In-session ChatGPT Web / High researcher: `01a0b38a-8bbb-74c1-9d9e-2006b6d1e13c`. Its corrected report and complete Gamma Emerald study were read before initial authoring. The owner selected all three props and USUM forms with Gamma Emerald's chunky 2.5D treatment, then supplied the flower/bush style correction.

[USUM Route 1 walkthrough](https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/walkthrough/melemele-island/route-1-your-first-pokemon) supports the instructional sign at a junction, nearby Poké Ball-shaped ground pickup, and early-route stairs. Exact construction, dimensions, sign materials, and stair plank arrangement were not visually established by the research. Wood was the selected Solarus direction.

[Gamma Emerald developer page](https://undreamedpanic.itch.io/gamma-emerald-demo) supplied the general 2.5D study: elevated oblique view, simplified substantial forms, broad color/value regions, restrained surface detail, directional light/shadow, and silhouette readability. No matching sign, pickup ball, or stair example was confirmed. These assets are not claimed as recreations of Gamma Emerald props. The owner-named flower/bush sources supplied the more specific pixel geometry standard.

## Save/export and verification

Select only the standalone asset collection when exporting FBX. Export meshes with applied units, forward `-Y`, up `Z`, animation disabled, and separate objects. Preview ground/camera/light must remain excluded. Refresh review copies and previews after edits.

All three corrected sources were reopened, then rendered. All 31 source meshes passed closed manifold geometry, positive signed volume, non-degenerate faces, UV presence, unit scale, and independent-object checks. FBX reimports preserved 8/5/18 meshes, bounds within 0.0000001 m, palette colors, face palette assignments, and UV layers. Preview objects were absent from exports. Evidence: `SmallProps_Validation.json`.

Original versions are recoverable in `SmallProps_BeforePixelCorrection/`. `SmallProps_PreAuthoring.blend` preserves the initially unsaved Blender workspace. `.blend1` files are Blender backups, not authoritative sources.

## Deferred

Owner visual acceptance, Unreal import, final in-game scale, map placement, pickup/sign interaction, stair traversal/collision, animation, PIE, and Git publication remain separate work. These are static source assets only. No flowers, bushes, or other existing asset families were edited.
