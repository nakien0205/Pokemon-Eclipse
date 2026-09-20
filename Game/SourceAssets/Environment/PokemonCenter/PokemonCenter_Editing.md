# Pokemon Center exterior — source review

Created 2026-09-20. This first design was rejected for its structure and is retained
at the owner's request. The owner subsequently accepted the separate
`SketchfabBackbone/` structure. Current screenshot-led refinements are in
`GameplayRefinement/`; see its `PokemonCenter_GameplayEditing.md`.
The following notes describe this preserved first version, not the current design.

## Open and review

Open `PokemonCenter_Exterior_Core.blend` and use scene `PC_Exterior`.
It contains the complete exterior, including side and rear geometry. Front,
three-quarter, side and rear are four review cameras of this one building,
not four differently shaped buildings. The entrance faces Blender -Y; Z is up.
Units are meters with unit object scales. Dimensions are authoring estimates,
not measured USUM dimensions and not yet fitted to the Solarus map.

The four adjacent `PokemonCenter_Exterior_{view}.png` files show the saved model.
`PokemonCenter_Exterior_Core.fbx` exports only the 351 building meshes.
`PC_ReviewOnly` holds cameras, lights and a ground surface. These remain editable,
are hidden in the modeling viewport, and are excluded from the export.

## Independent editing

Collections separate walls/foundation, window panes and frames, red roof/cap,
roof seams, entrance arch, door leaves, emblem, platform/steps and cyan sign.
Each mesh has its own local pivot, unit scale, UVs and material assignments.
There are no parents that silently propagate transforms. Select individual
objects directly; use the relevant collection to select a whole assembly.
The two red door leaves and their applied details remain independent meshes.
For moving a whole leaf, include its named glass, push plate and lower arc.
No door animation or opening interior is implemented.

Material names start with `PC_`. Edit their Base Color and Roughness in Material
Properties. Matching materials are intentionally shared across matching parts;
make a material single-user when a part needs independent styling. The roof uses
four broad red regions, low-poly curvature and separate narrow panel seams.
The glass is opaque painted glass; highlights are separate editable meshes.
The cyan sign has mild emission and individually editable glyph strokes.
No texture images are required or extracted. Each mesh has separate packed
per-face UV islands for later texture authoring; these are not lightmap UVs.

## Reference and interpretation

The owner's three supplied screenshots are the primary visual references.
Only their upper gameplay screens were used; the lower maps/Rotom UI were ignored.
Reference identifiers:

- `codex-clipboard-c693adf9-85d5-46bb-ad4d-c4e97c294057.png`
- `codex-clipboard-783961a3-a32d-43d7-a01b-c597556ca7eb.png`
- `codex-clipboard-04092b12-8c70-48b7-ae5a-0c466a2f2a27.png`

Visible features carried into this pass: rounded building and red roof, pale
walls/base, brown wraparound window frames, narrow facade windows, projecting
arched entrance, red doors, circular emblem, cyan sign and rounded entry steps.
The dimensions, unseen back, rear window spacing, full roof-cap depth and tiny
unreadable sign lettering are Solarus interpretations. The glyphs are decorative
strokes, not a claimed transcription. This is not an exact extracted game model.
Nearby railings, streetlights, plants, pavement and characters are separate
environment responsibilities and are not part of this building source.

ChatGPT Web / High research was completed in this session before authoring.
It identified the Center's Outskirts placement role but did not establish a
unique Outskirts-only exterior design. Research links:

- [Alola Route 1 / Hau'oli Outskirts](https://bulbapedia.bulbagarden.net/wiki/Alola_Route_1)
- [Hau'oli Outskirts location](https://www.wikidex.net/wiki/Afueras_de_Hauoli)
- [USUM exterior screenshot](https://www.serebii.net/ultrasunultramoon/stickers/3.png)

The saved Step 9 Gamma Emerald baseline informed simplified silhouettes,
separated color regions, oblique readability and directional lighting. It did
not supply measured geometry, shaders or an exact palette. All visual choices
in this first pass remain open to the owner's review.

## Rebuild and validation

Recipe responsibilities:

- `PokemonCenter_Geometry.py`: mesh constructors and face UV islands.
- `PokemonCenter_Materials.py`: editable source palette/materials.
- `PokemonCenter_Build.py`: reference-based building composition.
- `PokemonCenter_Presentation.py`: review cameras, lighting and image renders.
- `PokemonCenter_Validate.py`: source reopen, geometry checks, FBX export/reimport.

To rebuild, use a fresh Blender document, add this folder to Python's `sys.path`,
call `PokemonCenter_Build.build()`, then pass its returned scene and materials to
`PokemonCenter_Presentation.setup(scene, materials)`. Save under a distinct
meaningful variant name to preserve manual edits. The build refuses to run if
the document already has a `PC_Exterior` scene. The validator targets the Core
source and refreshes its FBX/report; it does not modify the `.blend` source.

`PokemonCenter_Validation.json` records a successful source reopen, 351 meshes,
7,648 triangles, zero non-manifold edges or degenerate faces, positive closed
volumes, finite UVs in range, unit scales and independent visible objects.
FBX reimport passed mesh count, triangle count, per-object bounds within 0.1 mm,
UV presence and material-slot identity checks. All four rendered views were
visually inspected. Self-intersections and gameplay suitability are not proven
by these checks.

This delivery is exterior source work only. Interior, collision, gameplay,
Unreal import/map placement, PIE, Git publication and owner acceptance remain
separate. No source acceptance is claimed by the automated validation.
