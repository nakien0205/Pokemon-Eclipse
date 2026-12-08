# Small props — source handoff

Updated 2026-09-18. Six sources retained at the owner's request: three restored pixel-shaded originals and three flat-color alternates. The owner accepted the six-asset source family as completed; this does not authorize Unreal import, map placement, or PIE.

## Editable sources

Each folder contains its matching `.blend`, separate-object `.fbx`, and `_Preview.png`:

| Restored pixel-shaded folder | Retained flat-color folder | Independently editable parts per variant |
| --- | --- | --- |
| `Sign_TrainerTips` | `Sign_TrainerTips_FlatColor` | 8 meshes: support, board, face, heading panel, pixel lettering, three information lines |
| `Item_PokeBall` | `Item_PokeBall_FlatColor` | 5 meshes: upper shell, lower shell, equator band, button rim, button |
| `Stair_WoodStraight` | `Stair_WoodStraight_FlatColor` | 18 meshes: six riser bodies and twelve tread planks |

Open the standalone source to edit. Select parts directly in its asset collection. The restored originals use face-material palettes; each `_FlatColor` part uses one named `BaseColor` material uniformly on every face. Parts have independent transforms, unit scale, and no parent. Pixel lettering is mesh geometry, not a live font field; the `Text` custom property records its wording but does not regenerate it.

`SmallProps_VariantsReview.blend` is the current six-asset comparison, with restored pixel-shaded props on the left and retained flat-color props on the right. Its display copies are independent meshes, not collection instances. It is not a live link: changing it does not update the standalone files. `SmallProps_VariantsReview.png` shows all six together. The older `SmallProps_Review.blend/png` remains a historical three-flat-color snapshot.

## Pixel correction

The owner rejected the initial smooth-looking treatment and explicitly directed inspection of Flowers and Bushes. The orchid preview, rounded/cluster bush previews, and linked read-only petal/leaf data were inspected. Their pixel treatment uses stepped mesh contours, discrete flat face colors, colored rims, and small palettes; inspected materials have no image textures.

The first pixel pass added stepped corners, pixel lettering, a grid-sampled spherical ball, and discrete shade/highlight regions. The owner then rejected the dark shading pixels on all three. Painted shadow, highlight, rim, and wood-grain color patterns were removed for the subsequent flat-color pass. Each component in that pass has one uniform base color; the ball uses pure red, white, and neutral black. Stepped geometry and independent parts were preserved. The owner subsequently requested both versions be kept: the pixel-shaded originals are restored and the flat-color pass is retained under `_FlatColor` names. The shapes remain Solarus interpretations.

No image textures or baked textures are required: base-color materials are stored in the sources and FBX. Preview lighting remains independent and still produces normal lighting/shadows on the 3D surfaces; those are not painted shading pixels. This is geometry-based pixel styling, not a screen-resolution postprocess.

## Research boundary

In-session ChatGPT Web / High researcher: `01a0b38a-8bbb-74c1-9d9e-2006b6d1e13c`. Its corrected report and complete Gamma Emerald study were read before initial authoring. The owner selected all three props and USUM forms with Gamma Emerald's chunky 2.5D treatment, then supplied the flower/bush style correction.

[USUM Route 1 walkthrough](https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/walkthrough/melemele-island/route-1-your-first-pokemon) supports the instructional sign at a junction, nearby Poké Ball-shaped ground pickup, and early-route stairs. Exact construction, dimensions, sign materials, and stair plank arrangement were not visually established by the research. Wood was the selected Solarus direction.

[Gamma Emerald developer page](https://undreamedpanic.itch.io/gamma-emerald-demo) supplied the general 2.5D study: elevated oblique view, simplified substantial forms, broad color/value regions, restrained surface detail, directional light/shadow, and silhouette readability. No matching sign, pickup ball, or stair example was confirmed. These assets are not claimed as recreations of Gamma Emerald props. The owner-named flower/bush sources supplied the more specific pixel geometry standard.

## Save/export and verification

Select only the standalone asset collection when exporting FBX. Export meshes with applied units, forward `-Y`, up `Z`, animation disabled, and separate objects. Preview ground/camera/light must remain excluded. Refresh review copies and previews after edits.

All three corrected sources were reopened, then rendered. All 31 source meshes passed closed manifold geometry, positive signed volume, non-degenerate faces, UV presence, unit scale, and independent-object checks. FBX reimports preserved 8/5/18 meshes, bounds within 0.0000001 m, palette colors, face palette assignments, and UV layers. Preview objects were absent from exports. Evidence: `SmallProps_Validation.json`.

Original versions are recoverable in `SmallProps_BeforePixelCorrection/` (local only (git-ignored)). `SmallProps_PreAuthoring.blend` preserves the initially unsaved Blender workspace. `.blend1` files are Blender backups, not authoritative sources, and are local only (git-ignored).

The painted-palette versions are recoverable in `SmallProps_BeforeShadeRemoval/` (local only (git-ignored)). During shade removal, exact before/after signatures confirmed preserved vertices, faces, transforms, and UV coordinates on all 31 parts. All three sources were reopened again; FBX reimports preserved the 8/5/18 separate parts and the uniform base color on every face. Individual and combined previews were refreshed.

For the six-variant retention pass, the current three sources, FBXs, and previews were copied into `_FlatColor` folders and all nine copies were SHA-256 checked before restoring anything. The nine pixel-shaded files were restored from `SmallProps_BeforeShadeRemoval/` with matching SHA-256 checks. Flat-color scene/collection names and preview paths were updated for their independent folders; mesh, material, and transform signatures remained unchanged. All six standalone sources were reopened and checked for expected independent part counts and their correct color treatment. The new six-asset review was saved and rendered. No backup was deleted.

## Deferred

Owner visual acceptance, Unreal import, final in-game scale, map placement, pickup/sign interaction, stair traversal/collision, animation, PIE, and Git publication remain separate work. These are static source assets only. No flowers, bushes, or other existing asset families were edited.
