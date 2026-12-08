# Seabreeze MC-house exterior - physical construction revision

V3 implements the owner's 2026-10-23 construction rule: separate physical parts
are geometry; textures describe only their surface finish. The existing
StartTown house, recovered Gamma Emerald files, v1 and v2 remain preserved locally;
v1 and v2 are git-ignored, only v3 is committed.
The owner's saved edits were imported into Unreal on 2026-10-23 and now replace
`ST_PlayerHouse` in StartTown. The owner reported "PIE pass" on 2026-10-23,
accepting the placed replacement. Codex's final editor image/reopen checks
were not completed and are not claimed as evidence.

## Source and editing

- `MC_House_Seabreeze_v3.blend`: the current editable source.
- `SM_MC_House_Seabreeze_v3.fbx`: mesh export, with embedded diffuse maps.
- `textures/`: sixteen original 64x64 pixel surface finishes. They contain no
  painted tiles, bricks, boards, frames or reflected objects.
- `MC_House_Seabreeze_v3_*Detail.png`: actual Blender close renders of the roof
  and the reported veranda joint. Whole and rear previews are also supplied.
- `validation.json`: saved-source mesh, UV, scale, composition and FBX checks.
- `surface-contact-audit.json`: the detailed coplanar-contact report.
- `*BeforeLightingMatch.blend` and `*BeforeRidgeFit.blend`: preservation copies
  before the live palette/view and ridge-seating changes; local only (git-ignored).

The latest owner-saved house has 665 independent mesh parts and 19,608 triangles.
There are 311 separate thick, crowned roof tiles, nine main ridge caps and additional hip
caps, separate deck boards and individual footing stones. All parts have
identity scale and no transform parent. Collections separate construction
responsibilities. Front is -Y; source units are metres and ground is Z=0.
The preview ground, lights and five cameras are in
`90_PreviewOnly_DoNotExport`; they are excluded from FBX.

Select a tile or other part directly to edit its transform, mesh or material.
The PNGs and material nodes are editable in Blender. Shared surface materials
may be made single-user for one part. The main ridge caps seat on the final
tile row; they no longer float 10.5cm above their corrected position.

## Inspection lighting

The reference renders use Cycles Rendered shading, scene lights and scene
world, with preview denoising and 32 preview samples. Solid shading was enabled
for faster manual editing at the owner's request. The palette is explicitly
matched to the darker reference the owner supplied. The current viewing
angle and selection were preserved during the live changes. Material Preview
uses a different studio environment and will look different.

The preview camera and the owner's freely orbiting view have different
positions, so framing and view-dependent occlusion differ. Both use the same
scene lighting and color management.

## What was corrected and checked

V2 had positive-area coplanar face conflicts at corners, window crossbars,
veranda rails, eaves and stairs. V3 splits crossbars, seats rails between posts,
repairs wall interfaces, separates footing/deck parts and gives fascia/stairs
clean joints. Closed meshes, normals, UVs, packed textures, scale and actual
FBX world-space corner/UV comparisons pass. All sixteen embedded image payloads
are compared with the corresponding PNG files.

The final audit reports zero exposed same-facing coplanar conflicts. Its
visibility classification uses a centroid normal ray and is not proof of every
possible intersection or every viewing angle. Physical roof laps and hidden
construction joints are intentional. Native material-preview close views were
inspected around the reported veranda post from two angles; final rendered
views are also supplied.

The reported ridge opening is checked with 101 horizontal ray samples through
the former slit, each blocked by the corrected ridge geometry. This proves
that sampled opening is closed; it is not a claim of a weatherproof roof.

The source `validation.json`, surface-contact audit and detail renders predate
the owner's final edits. They describe the earlier 673-part version. The current
Unreal export is `unreal-export/SM_SeabreezeParts.fbx`; `unreal-export/parts.json`
records every current part, local pivot, material, dimensions and source hash.
All 665 imported mesh bounds, centred pivots and triangle counts match that
manifest. This is not a new visual acceptance or full source-contact audit.

## Unreal placement and editing

- Content Browser: `/Game/Environment/StartTown/MC_House_Seabreeze` contains
  665 independent Static Mesh assets, sixteen materials and sixteen textures.
- World Outliner: select the existing `ST_PlayerHouse` actor in StartTown.
  Its `Seabreeze_*` mesh components have individual transforms and materials.
  The original root component is now an empty assembly anchor; the previous
  house mesh asset remains preserved in its original Content folder.
- Location `(1050, -1700, 260)` and yaw `90` are retained. Uniform assembly
  scale `1.3` fits the previous house's approximately 6.25m height and entry
  footprint. Mesh assets themselves use centimetres and centred local pivots.
- Eleven independently editable `Collision_*` box components cover the closed
  house body, porch, three steps, two rail sections and four posts. All parts
  are Static with physics simulation disabled. Decorative meshes have no
  collision. The old `ST_PlayerHouseInteriorBoundary` actor was removed because
  its oversized blocking volume did not match the replacement.
- Textures use nearest filtering, no mipmaps and uncompressed color storage.
  Lighting remains StartTown's authored lighting.

The 697 new assets and StartTown were saved. Evidence and a recovery copy of
the map saved before replacement are under
`production/evidence/player-house-import-20261023/`. Do not restore that copy
over subsequent owner work without a separate rollback request.

Computer Use was stopped with Escape before Codex's final level image inspection
and saved/reopened assembly/collision validation. Those checks remain unverified
by Codex. The owner subsequently reported "PIE pass" on 2026-10-23, accepting
this house replacement. Codex did not perform PIE, interiors, gameplay changes
or Git publication.

The supplied owner PIE check was: approach the steps from the
home lane, climb onto the porch, walk along it and approach the closed door.
The house must remain stationary; steps must support the player; walls, rails
and posts must block movement without an invisible barrier outside the model.
Report any snag, falling through, incorrect size, missing surface or flashing
joint with its location. PIE execution and acceptance belong to the owner.
