# Rock and cliff source kit

Created 2026-09-18 in live Blender 5.2.0 LTS. Ready for owner editing and visual
review. This is source-asset delivery; Unreal import and gameplay are not part of
this pass.

## Files and editable parts

Each variant folder contains its matching `.blend`, `.fbx`, `_BaseColor.png`,
and `_Preview.png`. Each cliff also has `_TopLayer_BaseColor.png`.

| Variant | Editable asset meshes | Material ownership |
| --- | --- | --- |
| `Rock_BoulderSmall` | One low, faceted stone | Stone palette |
| `Rock_BoulderBreakable` | Five closed fracture chunks with individual center pivots | Stone palette |
| `Cliff_LedgeStraight` | Stone body and top layer | Separate body and top-layer materials/textures |
| `Cliff_LedgeCorner` | Stone body and top layer; convex 90-degree turn | Separate body and top-layer materials/textures |
| `Cliff_LedgeEnd` | Stone body and top layer; rounded termination | Separate body and top-layer materials/textures |

Open the matching variant `.blend` to edit its standalone source. Every mesh
is directly selectable and has unit scale. The origin empty groups placement;
parts retain their own transforms. Stone textures are editable 128 x 64 PNG
palettes, also packed into the Blender files. Materials use nearest-neighbor
sampling, flat face normals, and high roughness.

`RockCliff_Review.blend` shows all five together and also contains separate
origin-centered asset scenes. Within this review file, the displayed copies
share mesh/material data with those asset scenes but have separate placement
transforms. The standalone files are separate saved snapshots: changes made in
the review file do not automatically update them or the FBX exports. Choose one
editing source and refresh the other deliverables after changing it.

`RockCliff_Preview.png` is the combined rendered preview. The `_PreviewRig`
collections contain only viewing helpers: camera, lights, and studio floor.
These helpers are hidden in the editing viewport and excluded from FBX exports.
The floor is not an environment-kit ground asset.

`RockCliff_PreAuthoring.blend` preserves the previously unsaved empty Blender
workspace. Blender-generated `.blend1` backups are kept local only (git-ignored).

## Scale and connection points

One Blender unit represents one meter. The small stone was authored around
1.15 x 0.90 x 0.66 m; the breakable stone around 1.60 x 1.28 x 1.18 m before
opening its fracture gaps. Their irregular silhouettes make final bounds vary
slightly. All cliff tops reach Z = 1.29 m.

The straight piece runs from X = -1 to X = +1, with exposed face toward -Y.
The end piece connects at X = -1. The corner begins at (0, 0) and ends at
(1.2, 1.2), turning 90 degrees. Its end profile is the start profile rotated
90 degrees. Both body and top-layer connector profiles match the straight
piece; keep connector vertices fixed when changing interior rock shapes if
seamless placement is needed.

## Research and visual interpretation

The in-session ChatGPT Web / High research finished before authoring, and its
complete Gamma Emerald study was read. USUM informs obstacle and rocky-boundary
roles; Gamma Emerald informs the elevated-view readability, simplified masses,
broad faces, restrained pixel detail, and matte stone treatment.

The report confirmed a Gamma Emerald small-rock example, but did not confirm
a cliff asset example. The modular cliffs, exact dimensions, palette, and
fracture construction here are Solarus interpretations. No game asset was
extracted or imported.

Research references:

- [USUM Ten Carat Hill walkthrough](https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/walkthrough/melemele-island/optional-ten-carat-hill) — connected rocky boundaries and Tauros-blocking boulders.
- [Hau'oli Outskirts location reference](https://www.wikidex.net/wiki/Afueras_de_Hauoli) — supporting location and traversal evidence.
- [Gamma Emerald creator demo page](https://undreamedpanic.itch.io/gamma-emerald-demo) — creator screenshots and 2.5D/pixel-art context.
- [Gamma Emerald rock reference](https://img.itch.zone/aW1hZ2UvMzUzNDMzOS8yMTA1MDM0OC5wbmc%3D/original/3gBp4u.png) — small-rock appearance identified by the research subagent.

## Verification

All five final standalone Blender files and the combined review were reopened.
Live Blender inspection and the rendered combined preview confirmed that all
five variants are visible. Each variant also has a rendered preview.

All 12 asset meshes have zero non-manifold edges, zero degenerate faces,
positive signed volume, UV layers, and unit scale. All eight stone palette
images are packed. Body and top-layer connection profiles match across the
straight, corner, and end pieces.

Each FBX was imported into a temporary Blender validation scene. Counts were
1 / 5 / 2 / 2 / 2 asset meshes respectively; UVs and all textures loaded.
The maximum source/export bounding-coordinate difference was below
0.000001 m. Preview helpers were absent from exports. Temporary imported
objects were removed, and the saved review was reopened afterward.

Owner visual acceptance and any subsequent adjustments remain pending.
