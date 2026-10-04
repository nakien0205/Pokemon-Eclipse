# StartTown exterior authoring — 2026-09-30

## Owner acceptance — 2026-09-30

The owner replied "confirm" after the corrected exterior handoff, accepting this
bounded exterior result. Codex performed editor-only validation, never PIE.
The owner then explicitly reported "PIE pass" for this exterior slice.
Interiors and opening-story gameplay remain deferred. The owner's subsequent
question about two ocean colors concerns the detailed ocean material versus the
separate far-distance material; no additional visual change was requested.
Pending-acceptance statements below describe earlier handoffs.

## Owner rejection and authorized correction — 2026-09-30

Owner reported flashing overlapping surfaces, see-through observatory roof and
insufficient sea motion, with three editor screenshots. This supersedes any
implication of visual acceptance below. Correction scope: StartTown house/roof
mesh versions, terrace/path separation, and sea/shoreline materials. Preserve
shared original environment sources, movement logic and all unrelated work.

Focused file ownership: `audit_visual_surfaces.py` inspects source geometry;
`repair_house_sources.py` produces corrected local house copies;
`build_observatory_source.py` owns corrected roof winding;
`repair_terrace_overlap.py` owns layer separation;
`import_repaired_houses.py` owns mesh replacement; sea/foam graph authoring
scripts own only their respective material motion. Validate via source normals,
Unreal material compilation, close editor images at multiple viewpoints and
time-separated sea captures. Owner remains sole PIE tester.

### Camera and moving-house correction

The owner then reported an unwanted top-down PIE view and the left house rising
and tipping. Editor inspection confirmed ST_PlayerHouse was Movable with
bSimulatePhysics=true. `anchor_house.py` now makes it Static, disables simulation
and uses WorldStatic/BlockAll, matching ST_RivalHouse. After saving/reopening,
both houses report Static and bSimulatePhysics=false.

The initial exterior script incorrectly changed StartTownCamera to Orthographic,
width 2600 and pitch -43. Reading the pre-authoring recovery map confirmed the
original was Perspective, field of view 90, pitch -25, with camera/player offset
(-312.7876096865393, 0, 136.04444311897803). `restore_original_camera.py` restores
that exact relative view at the new spawn. Camera Blueprint logic is untouched;
the erroneous camera override was removed from `compose_exterior.py`.

`inspect_camera_houses.py` records these editor properties. The temporary recovery
asset was deleted after reading it; the original recovery file remains in Temp.
The restored camera image was inspected. Invisible collision meshes also required
main-pass, depth-pass, occluder and shadow flags disabled: the terrace before/after
images show that correction restoring missing grass, trees, fences and houses.

Current repair evidence is in `production/evidence/starttown-visual-repair-20260930/`.
The earlier completion audit below is historical and was rejected by the owner.
Current PIE movement and final visual acceptance remain unverified by the owner.

### Owner-directed native ocean replacement

The owner changed the sea direction and explicitly requested Unreal's sea asset
instead of the Blender sea. `configure_unreal_ocean.py` now fits a native
WaterBodyOcean to the beach, using Epic's Water_Material_Ocean and
GerstnerWaves_Ocean assets. The native WaterZone provides the tessellated surface
and distant ocean. The beach's WaterTerrainComponent supplies mesh terrain depth;
the ocean does not alter Landscape. Water is explicitly enabled in the uproject.
ST_Sea3D, ST_ShoreFoam and ST_WetSand were removed from the level. Their unused
authoring sources remain historical. No plugin assets were modified.

The saved/reopened camera and house settings passed inspection. Before the native
ocean replacement, all 21 floor, 6 boundary and 3 open-segment traces passed.
The native ocean has been viewed from the town-facing coast and low over the sea;
its motion sequence is recorded separately from the rejected Blender sea evidence.

The owner also requested Unreal sand. `apply_unreal_sand.py` assigns
MI_StartTown_UnrealSand, an editable local instance of Epic Landmass's SandMesh
material, to the existing extended beach geometry. Close and coast-wide images
were inspected. The material and map were saved/reopened and both report clean.
`native-coast-save.json` confirms the final assignment; `native-ocean-validation.json`
records all 21 floor, 6 boundary and 3 open-segment checks passing with the native
ocean. Its material and wave references are Epic assets and no replaced sea actors
remain. The subsequent sand-only material assignment does not change collision.
Owner PIE is still required: original camera framing, fixed upright house under
contact, closed roof, no surface flashing, passable stairs and animated native sea.

## Authorized result

The owner authorized finishing the exterior before interiors or story gameplay,
using the existing town layout sketch and a pixel-like 2.5D art style. Characters,
including Pokemon, remain 2D; environment objects are 2.5D or 3D. The sea must
have a real 3D surface. Codex may make the remaining visual decisions, revise or
replace unsuitable environment assets, and present the result for one owner
review. This task-specific delegation supersedes per-asset concept approvals
for this exterior. Inspect rendered images throughout authoring.

## Scope and completion evidence

- Exactly three exterior houses, with the larger Professor observatory beside
  the central staircase on the beach, matching the owner's layout.
- Raised village, lower beach, coherent paths, two visible closed route exits.
- Finished pixel-like environment materials, lighting, and 3D sea.
- Walking collision, passable stairs, and independent editable scene objects.
- Saved source assets and Unreal assets; editor views inspected at overall and
  player-scale framing. Non-PIE validation checks transforms and collision.
- Owner alone performs PIE and visual acceptance. No story, battle, starter
  selection, interiors, Git staging, commits, or publication in this task.

## Authoring file responsibilities

- `Game/Tools/Environment/StartTown/`: focused scripts for scene inspection,
  environment source authoring, import/material authoring, level composition,
  editor captures, and non-PIE validation. Each owns one of these concerns.
- `Game/SourceAssets/Environment/StartTown/`: editable Blender source and exported
  meshes/textures for new exterior assets, with previews and validation.
- `/Game/Environment/StartTown/`: task-owned meshes, materials, and textures.
- `/Game/Maps/Overworld/StartTown`: authored exterior composition.
- Current player and camera remain their existing independent actors. Existing
  Battle, movement graphs, input mappings, and unrelated content are excluded.

## Baseline

Git status was clean before authoring. Unreal Editor was closed. Existing
environment source previews and the layout sketch were inspected. A recovery
copy of the map will be retained before changing the scene.

## Progress

Exterior authoring and non-PIE verification are complete; owner review and PIE
acceptance are pending. The map and 62 task assets were saved, the map reopened,
and the focused collision checks passed again. No Git staging or commits.

## Completion audit

| Requirement | Current evidence |
| --- | --- |
| Owner layout, exactly three exterior houses | Reopened map: ST_PlayerHouse, ST_RivalHouse, ST_Observatory; inspected town-overview.png. |
| Raised village, central stairs, lower simple beach | Authored 260cm terrace, thirteen 20cm treads, sand beach; every tread and both landings traced. |
| Larger ground-supported observatory, skyward telescope | Source validation: 13.01m by 15m overall house bounds; inspected Blender and editor previews; independent dome, mount, tube and lens actors. |
| 2D character with 3D pixel-like environment | Existing trainer flipbook retained; orthographic editor camera view inspected. No 3D character stand-ins remain. |
| Actual 3D sea | Saved 61,440-triangle mesh with about 33cm vertex relief; assigned M_StartTown_AnimatedSea verified after reopen. |
| Two closed route openings | Visible gates plus separate boundary collision, both tested with editor traces. |
| Editor-editable presentation and sources | Independent actors, material parameters, four editable source blends, FBX exports, packed textures and source preview/roundtrip reports. |
| Image inspection throughout | Before, intermediate and final images were inspected; final evidence is retained below. |
| Focused validation and persistence | editor-validation.json: 21 floor, 6 boundary and 3 clear-segment checks passed after reopen. save-verification.json: saved true, 63 packages, dirty list empty. |
| Owner-only PIE | Never run by Codex. Detailed setup/actions/expected results/failures in the source README; acceptance pending. |

Evidence directory: `production/evidence/starttown-exterior-20260930/`.
The camera editor preview records the inspected framing before the final 21cm
spawn lift; the final saved spawn is recorded in editor-validation.json.

The pre-authoring map recovery copy is
`C:/Users/phong/AppData/Local/Temp/Solarus-StartTown-exterior-20260930/StartTown.before.umap`.
One editor connection ended before the finishing pass was saved. The saved
main exterior was reopened, finishing corrections reapplied, and the resulting
map saved/reopened and verified. The evidence concerns this final saved result.

## Validation limits and next action

Editor line traces verify sampled surfaces and blockers, not swept character
movement. Blueprint movement, sprite foot alignment, camera following and final
visual acceptance require the owner's PIE check. Interiors, story characters,
battle sequence, starter choice and rival dialogue were deliberately deferred
under the exterior-first scope. The full Step 10 playable opening is not complete.
