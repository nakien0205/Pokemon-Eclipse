# Coast source kit

Created 2026-09-18. Ready for owner visual review; not yet owner-accepted.
The owner requested both clean and wet-sand/foam shoreline treatments.

## Open and edit

Open `Coast_Review.blend` for the side-by-side `Coast_TreatmentComparison`
scene. Select `Coast_Review` in Blender's Scene selector for all fourteen
variants. These arranged objects are review snapshots; edit the individual
asset files below for authoritative changes. The review file also retains the
original per-asset scenes as an authoring checkpoint.

Each variant folder contains `{variant}.blend`, `{variant}.fbx`, an individual
`{variant}_Preview.png`, and named PNG textures. Textures are also packed inside
the Blender sources. Use Material Preview or Rendered mode to see them.

| Family | Individual sources |
| --- | --- |
| Straight | `Shoreline_Straight_Clean`, `Shoreline_Straight_WetFoam` |
| Convex curve | `Shoreline_ConvexCurve_Clean`, `Shoreline_ConvexCurve_WetFoam` |
| Concave curve | `Shoreline_ConcaveCurve_Clean`, `Shoreline_ConcaveCurve_WetFoam` |
| Corner | `Shoreline_Corner_Clean`, `Shoreline_Corner_WetFoam` |
| Pier edge | `Shoreline_PierEdge_Clean`, `Shoreline_PierEdge_WetFoam` |
| Beach | `Beach_Sand_Open`, `Beach_Sand_GrassEdge` |
| Water | `Water_Nearshore`, `Water_Open` |

Each `*_Asset` collection owns only the exported source meshes. Each
`*_PreviewOnly` collection holds camera, light, connector markers, and context
water/ground. Preview context is excluded from FBX. The grass-edge source is a
sand boundary; its green inland surface is only context, not a replacement for
the existing grass family. Pier edge is a short, capped coast segment beside
which a separately authored pier can be placed; no pier is included.

## Independent parts

Clean shoreline: one `*_SandBody` mesh.

Wet/foam shoreline: separate `*_SandBody`, `*_WetSandBand`, and `*_FoamBand`
meshes, each with an independent material and texture. No parents, live
modifiers, or shared transforms bind these parts together. Hide either band,
edit vertices, change materials, or move it independently. Wet sand is a
surface overlay and intentionally overlaps the underlying sand body.

Each corresponding clean/wet pair has identical sand vertices, scale, and
origin. Swap entire pairs at the same transform. Do not overlay both sand
bodies at once. The sand top slopes down to the water edge.

## Dimensions and assembly

Blender units are meters. Water top is local Z=0. Sand depth is 0.28m and the
inland top is Z=0.12m. Standard shoreline segments span 6m, with 1.8m of sand
inland from the coast. Pier-edge segments span 3m. Corner is a quarter-turn
with a 3m shoreline radius. Curves use a 0.75m inward/outward offset, returning
to straight connector directions at both ends.

Preview connector empties mark the start and end of each shoreline. Align
connector position and orientation when assembling. UVs use a 4m repeat on
sand and water; arbitrary rotated assembly may require UV adjustment to keep
pixel patterns continuous. No automatic terrain-stitching behavior is included.

Beach pieces are approximately 6m by 4m. Water pieces are 6m by 4m with a thin
closed underside. `Water_Nearshore` transitions from turquoise at local -Y
toward the open-water palette at +Y. Both water surfaces are static source
geometry with pixel ripple marks; there is no wave or foam animation.

## Materials and export

Select an object's material in Shader Editor. Its named Image Texture feeds
Principled Base Color using Closest filtering. All textures are 128x128 PNGs.
Roughness and the base-color texture are editable independently per material.
Review lighting belongs to the preview collection; it is not baked into FBX.

After edits, save the Blender file and export only the `*_Asset` meshes.
Current FBX settings: selected meshes, -Y forward, Z up, unit scaling applied,
triangulated faces, face smoothing, custom properties, no animation, Copy paths
and embedded textures. Refresh the corresponding preview after changes.
Blender `.blend1` files are prior-save recovery copies, not authoritative assets,
and are local only (git-ignored).

## Research boundary

The in-session ChatGPT Web / High research subagent completed before authoring.
Its complete Gamma Emerald style study and asset-example finding were read.

USUM research supports pale traversable sand beside Kukui's lab, a curved coast,
and a direct connection to the Melemele Sea. References:

- [Alola Route 1](https://bulbapedia.bulbagarden.net/wiki/Alola_Route_1)
- [Professor's Lab walkthrough](https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/walkthrough/melemele-island/route-1-the-professors-lab)

The Gamma Emerald report identified coastal examples around Dewford and Route
109. It recommended angled 2.5D views, simplified geometry, readable proportions,
restrained pixel texture detail, saturated material regions, directional light,
and edge contrast from silhouette/value/shadow. References:

- [Official Gamma Emerald page](https://undreamedpanic.itch.io/gamma-emerald-ea)
- [Developer interview](https://www.youtube.com/watch?v=HymB8NJzSFQ)
- [Third-party coastal walkthrough](https://gammaemeraldfangame.com/wiki/walkthrough/part-3/)

The modular shapes, dimensions, wet-sand band, foam geometry, water gradient,
and texture patterns are Solarus interpretations. The references do not prove
Gamma Emerald's mesh topology, material graphs, or modular construction.

## Verification and deferred work

`Coast_Validation.json` records reopening all fourteen sources, validating 24
asset meshes, reimporting all fourteen FBX files, and reopening the review file.
Checks cover closed edges, positive volume, non-degenerate faces, unit scales,
independent objects, UVs, loaded textures, matching dimensions, and identical
clean/wet sand bodies. Each individual preview was rendered from its reopened
source. The comparison and complete catalogue were visually inspected.

`Coast_Validate.py` runs those checks through Blender in background mode and
refreshes previews/evidence. It is a validation utility, not a rebuild recipe.
It can normalize an initial library-style source to a normal Blender document.

Owner visual acceptance, Unreal import/material setup, terrain assembly, map
placement, water/foam animation, collision, gameplay, and PIE remain separate.
