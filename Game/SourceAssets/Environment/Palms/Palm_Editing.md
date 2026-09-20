# Coastal palm design review — 2026-09-18

Status: first authored designs, ready for owner visual review. Not owner-accepted.

## Sources

- `Palm_DesignReview.blend` / `.png`: side-by-side review.
- `Palm_CoconutUpright/Palm_CoconutUpright.blend`: tall, gently curved coconut palm.
- `Palm_ShorelineSwept/Palm_ShorelineSwept.blend`: low outward sweep rising into a palm crown.
- Each asset folder also contains its own `.fbx` and `_Preview.png`.

The new family is independent of the existing `Environment/Trees` files. The
old tree file was clean before switching workspaces and was not saved or edited.
The initial attempt to write an isolated empty scene triggered a Blender 5.2
partial-library-write crash. Work resumed in a clean factory-startup session;
the final sources use normal saves and have been reopened successfully.

## Editing

Select the named `_Root` empty to move an entire tree. Expand the asset collection
for individual trunks, coconuts, and stalks. Each frond has its own collection
and `_Pivot` at its attachment point. Select that pivot to pose the whole frond;
the midrib and each left/right leaflet remain separate editable meshes.

Each tree has 17 fronds, 510 leaflets, five coconuts and five fruit stalks.
There are 539 asset meshes per tree. Leaflets have thickness and colored back
surfaces. The trunk, leaves and coconuts use named material palettes with
face-color assignments. No external image textures are required. UV layers
are included, but the current visible color treatment comes from materials.

`Palm_PreviewOnly` contains the review ground, camera and lights. It is excluded
from FBX exports. The standalone sources place the tree root at the origin.

The sources were authored directly in the live Blender scene.
`Palm_SourceDelivery.py` extracts standalone files from the saved review,
renders their previews, exports FBX, and verifies source reopen and FBX reimport.
It does not recreate geometry or read existing tree-family assets. Edit the
review source before rerunning it: it overwrites this new family's delivery files.

## Visual authority and research

The owner's two beach photographs supply the tree forms: an upright slender
ringed trunk with drooping feather fronds, and a strongly swept shoreline trunk.
The accepted Solarus bushes, flowers and pixel-shaded small props supply the
local style baseline. Stepped edges, deliberate light/dark regions and thick
editable leaves translate those references into these models.

The required in-session ChatGPT Web / High research completed before this
turn's Blender authoring. Its Gamma Emerald study was read in full. USUM
Route 1 imagery supports tall palms with narrow trunks and spreading, arched
crowns used at tropical route edges. Exact Hau'oli Outskirts palm placement
was not confirmed strongly enough to claim it as a specific rule.

Gamma Emerald creator imagery supports an oblique overhead view, simplified
forms, emphasized silhouettes, saturated color families, broad material
regions, restrained fine detail and directional shadows. No sufficiently
clear creator-confirmed coconut-palm example was found. These palms are a
Solarus interpretation of the owner's photographs, not reproduced Gamma
Emerald tree assets.

Research sources:

- https://www.gamerguides.com/pokemon-ultra-sun-moon/guide/introduction/preface/ultra-sun-vs-ultra-moon
- https://www.pokemon.com/uk/pokemon-video-games/pokemon-ultra-sun-and-pokemon-ultra-moon
- https://undreamedpanic.itch.io/gamma-emerald-ea
- https://undreamedpanic.itch.io/gamma-emerald-demo

## Verification and handoff

`Palm_Validation.json` records the two reopened standalone sources and FBX
reimports. All 1,078 asset meshes pass closed-edge, nondegenerate-face,
positive-volume and UV-presence checks. FBX reimport preserves mesh names,
counts, UV presence, palette colors and bounds to within 0.000002 Blender units.
The combined review source was reopened and inspected in the live editor.

Owner visual feedback is the next gate. Unreal import, map placement, collision,
animation and gameplay remain separate work.
