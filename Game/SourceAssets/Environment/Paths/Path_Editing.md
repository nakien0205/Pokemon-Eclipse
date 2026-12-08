# Path source kit

Created in live Blender 5.2 on 2026-09-18. Ready for owner visual review.

## Editable sources

Each named folder contains its authoritative `.blend`, separate-mesh `.fbx`,
and `_Preview.png`:

| Asset | Form |
| --- | --- |
| Path_Straight | 4-unit length, 2-unit walking width |
| Path_GentleCurve | 45-degree bend, 4-unit center radius |
| Path_Corner | 90-degree bend, 2-unit center radius |
| Path_Junction | Three 2-unit connections |
| Path_WidthTransition | 4-unit length, width changes from 2 to 2.8 units |
| Path_Slope | 4-unit run, smooth 0.8-unit rise |

These are authored Blender units, not measurements taken from the reference games.
Standard connectors have a 2-unit surface plus a 0.11-unit shoulder on each side.
The wide exit and elevated slope exit require correspondingly sized/positioned
neighbors. Surfaces have 0.055-unit thickness. Curves can be rotated to connect;
mirroring requires attention to transforms and normals before export.

The surface and each earth shoulder are separate selectable mesh objects.
Edit their vertices in Edit Mode; edit the earth surface, shoulder, and cut-side
materials independently. The repeating 128 x 128 pixel earth texture is packed
into every source and also saved as `Path_EarthBaseColor.png`. Surface UVs use
local planar coordinates; connector geometry matches, but rotated pieces may
need UV adjustment for a continuous texture pattern.

`Path_Review.blend` contains the combined six-piece review and the individual
asset scenes. The combined review uses separate mesh copies. Make lasting edits
in the individual sources, then refresh exports and review copies; edits to one
file do not update another file automatically. `Path_Preview.png` shows, from
left to right: straight, gentle curve, corner; junction, width transition, slope.
Preview cameras and lights are separate and excluded from FBX exports.

## Research basis

The required in-session ChatGPT Web / High researcher completed before authoring.
Its full Gamma Emerald study and asset-example finding were read first.

USUM references support the natural walking-path role, bends, branching,
convergence, and uphill traversal around Hau'oli Outskirts and early Route 1:

- https://bulbapedia.bulbagarden.net/wiki/Alola_Route_1
- https://www.wikidex.net/wiki/Afueras_de_Hauoli
- https://www.pokebip.com/page/jeux-video/pokemon-ultra-soleil-ultra-lune/guide-des-lieux/route-1

Gamma Emerald supplies the presentation reference: elevated oblique readability,
simplified geometry, readable proportions, stylized broad texture details,
color/value boundaries, and real-time illumination. The researcher reported
visible dirt-path examples; actual topology, tile dimensions, and material
construction were not established:

- https://undreamedpanic.itch.io/gamma-emerald-ea
- https://undreamedpanic.itch.io/gamma-emerald-demo

These six modules, dimensions, original earth texture, shoulder construction,
colors, and preview lighting are Solarus interpretations for owner review.

## Verification

- All six final full Blender sources reopened with the correct active scene.
- Packed texture pixel data and UV layers were present after reopening.
- All 19 asset meshes passed closed-edge, non-degenerate-face, positive-volume,
  and unit-scale checks.
- All six FBX files were imported into temporary Blender scenes; mesh counts,
  dimensions, UVs, and texture availability matched the sources.
- Individual previews were rendered from reopened sources. The combined review
  was inspected in Blender through computer use and the viewport capture.

Owner visual acceptance remains pending. Unreal import, map placement, gameplay,
and PIE are separate tasks. No Git publication was performed.

## Surface refinement — 2026-09-18

All six standalone sources now include three shallow stepped dirt bumps, six
small rough dirt accents, and five small stones each. Their pixel edges and
discrete colors follow the owner's bush, flower, tree, and pixel-shaded prop
references. This refinement is ready for owner visual review; it is not covered
by the earlier acceptance of the plain Path family.

In each standalone source, expand `Path_SurfaceRefinement` in the Outliner.
The `Bumps`, `Roughness`, and `Stones` child collections can be hidden separately.
Every accent is its own mesh with a local pivot: select it to move, rotate,
scale, or edit vertices. Repositioning does not automatically conform it to a
different slope. Materials remain editable in Material Properties. Bumps use
the existing packed earth texture with matching planar UVs; dirt accents and
stones use their own color palettes. The base road and shoulders are unchanged.

The details follow each source's actual surface height, including the slope.
Visible relief reaches about 0.032 units for bumps, 0.011 for dirt roughness,
and 0.077 for stones. Their bases overlap the road by 0.007 units. These are
authored visual details; collision and traversal have not been implemented.

`Path_Review.blend` and `Path_Preview.png` include all six refined pieces. The
individual scenes within the review file also include the details. Standalone
sources remain authoritative; review copies do not update automatically.

`Path_BeforeSurfaceRefinement/` (local only (git-ignored)) preserves the pre-refinement Blender backups,
exports, and previews. `Path_SurfaceDetail.py` is the deterministic rebuild
recipe used inside live Blender; `build_surface_details()` replaces only the
generated detail collection in the current standalone Path scene.
`Path_SurfaceDelivery.py` saves, reopens, exports, renders and verifies that
scene. Regeneration replaces manual edits to generated detail objects, so save
a copy before rerunning the recipe.

### Refinement evidence

The fresh in-session Path study confirms dirt routes, bends, uphill traversal,
grass boundaries and larger rocks in early Route 1. It does not establish a
standard scatter of tiny road stones. These bumps and stones are the owner's
requested Solarus interpretation. The saved Gamma Emerald study was reused.

- [USUM Hau'oli Outskirts traversal](https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/walkthrough/melemele-island/route-1-your-first-pokemon)
- [Alola Route 1](https://bulbapedia.bulbagarden.net/wiki/Alola_Route_1)
- [Route 1 terrain and rocks](https://www.serebii.net/pokearth/alola/route1.shtml)

Each variant's `_SurfaceValidation.json` records the current checks. All six
sources reopened; all 103 meshes passed closed-edge, non-degenerate-face,
positive-volume and UV checks. All 19 original road/shoulder meshes match the
backup in geometry, transforms and UVs. The 84 detail objects sit on the road
surface. Six FBX reimports preserve mesh counts, bounds, UV presence, material
slots and face-material assignments. Individual and combined previews were
rendered from the saved sources.

### Straight-road subtle edge-shading — owner accepted — 2026-09-18

The owner rejected the warm brown raised-dirt color trial and requested small
shading instead. The straight piece's three bumps and six dirt accents now use
the road's original textured material on their tops, with the independent
`Path_Straight_ReliefEdgeShade` material on the shadow-facing vertical edges.
Geometry, stone colors, base road material and all other variants are unchanged.
The standalone source, FBX, preview and both straight-road views in
`Path_Review.blend` include this adjustment. The owner accepted the result as
good enough, completing this Path surface-refinement pass.
The straight source reopened and its FBX reimport passed the existing checks.

This material edit is applied to the saved Blender assets. The earlier generic
`Path_SurfaceDetail.py` rebuild recipe predates this trial and will reset its
colors if rerun; preserve these material assignments when regenerating.
