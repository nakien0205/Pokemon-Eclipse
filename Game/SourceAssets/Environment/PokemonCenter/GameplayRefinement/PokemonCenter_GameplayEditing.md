# Pokemon Center — gameplay facade refinement

2026-09-20. The owner accepted the Sketchfab-based backbone and directed that
comparison to stop. This separate gameplay-reference refinement awaits owner
visual acceptance. Source-only work; no Unreal, map, collision, interior,
gameplay, PIE, staging, commit or publication.

## Open and edit

Open `PokemonCenter_GameplayRefined.blend`, scene `PCSV_Exterior`.
The adjacent FBX contains 337 independent building meshes / 11,400 triangles.
Five PNGs show Front, ThreeQuarter, Side, Rear and Top views of this same asset.
Front is -Y; Z is up; meters per unit is 1. Dimensions remain authoring estimates.

Every mesh retains its own transform, local pivot, UVs and material slots, with
no parent coupling. Existing `PCSV_` names are retained for comparison/editing.
The new detail collections are:

- `PCSV_GameplayWindowDividers`: brown mullions and pale glass highlights.
- `PCSV_GameplayWallCourses`: subtle cream lines on the two front wall facets.
- `PCSV_GameplayDoorMotif`: white lower half-ball arcs/centers, split by leaf.
- `PCSV_GameplayCanopyTrim`: red outer skin, brown post feet, cream fan seams,
  and pale badge backing/rim.

The original window bays, doors, canopy, emblem, steps, signs, roof, crown and
blue panels remain separate collections/objects. Select related named parts
together to move a door assembly; this pass does not add animation or parenting.
`PCSV_ReviewOnly` holds studio helpers, hidden in the modeling view and excluded
from FBX. Enable its objects when editing camera/light/ground settings.

Edit `PCSV_` materials in Material Properties. Matching parts share palette
materials intentionally; make a material single-user for independent styling.
Glass is opaque stylized blue-white with separate highlight meshes. Cyan signs
and glass use mild emission. No screenshot textures were extracted or embedded;
no external texture files are required. UVs are per-face authoring islands,
not a claimed production lightmap layout. FBX material appearance may differ
in another renderer; Unreal material authoring remains separate.

## What the screenshots changed

Only the upper gameplay screens in the owner's images were used:

- `codex-clipboard-7e0baea8-d243-4a64-b41b-362a4fa4b508.png`
- `codex-clipboard-32985a5c-a738-4a4d-8ed2-fd0ea759fee4.png`
- `codex-clipboard-8b0a09b5-8161-457c-8432-0519e4b48bb6.png`

Visible cues carried over: pale blue-white panes rather than yellow glass,
brown pane divisions, pale lower window strips, saturated rose-red roof and
doors, red canopy sides/posts with brown feet, cream facade detailing, white
door motif, pale circular badge rim and turquoise signage.

The approved footprint, roof profile/crown/panels, sign arrangement, platform
and wall/door geometry remain unchanged. Six existing detail meshes were
adjusted: two posts thickened, and four emblem components corrected to a round
profile. The other 296 original meshes retain their exact vertex positions.
New details are independently editable additions. The original rear layout
and roof equipment were retained, not reinterpreted from incomplete views.

Tiny sign glyphs, exact material colors, highlight shapes, course spacing and
small trim dimensions remain interpretations of limited-resolution images.
No claim of pixel-perfect game extraction or measured equivalence is made.
Nearby lamps, fences, landscaping, roads and characters are not included.

## Preservation and verification

The accepted `../SketchfabBackbone/PokemonCenter_SketchfabBackbone.blend`
remains unchanged (SHA-256
`8519CAC756062BA538AFB0BEC08E2848F75179C98270D2400E5B593106383EAB`).
The earlier `../PokemonCenter_Exterior_Core.blend`, its FBX and its four previews
also retain their recorded hashes. Unsaved live Blender state was saved to
separate dated preservation copies before opening this source.

`PokemonCenter_GameplayValidation.json` records passing source reopen,
manifold/positive-volume/nondegenerate geometry, finite face UVs, unit scale,
independent visible meshes, expected structural parts and FBX reimport checks.
Reimport checks cover mesh/triangle counts, material slots, UV presence and
per-part bounds within 0.0001 m. The 296 unchanged original meshes are also
compared against the accepted source. These checks do not prove the absence of
all inter-object intersections or replace owner visual acceptance.

Fresh front/three-quarter renders were repeatedly inspected against the supplied
game images; side/rear/top renders and the live Blender viewport were checked.
This caught and corrected new canopy-trim overlap and badge-rim interference.

## Recipes

- `PokemonCenter_GameplayRefine.py`: creates this refinement from the accepted
  saved backbone without writing to that source.
- `PokemonCenter_GameplayReview.py`: review framing and the five PNG renders.
- `PokemonCenter_GameplayValidate.py`: source/FBX checks and preservation proof.

Run these with background Blender. Refine refuses an existing output unless
`--replace-generated` is explicitly supplied; that option discards manual edits
to the generated refinement, so save a separate variant first. Review takes the
saved blend as input; Validate reopens it itself. Recipes depend on the adjacent
preserved backbone helpers and parent `PokemonCenter_Geometry.py` /
`PokemonCenter_Validate.py`. Editing the blend directly is supported and does
not require regeneration; refresh export, validation and previews after edits.
