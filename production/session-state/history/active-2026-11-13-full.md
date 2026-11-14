<!-- STATUS -->

Mode: PLAYABLE
Epic: Battle System and First Playable Area
Roadmap: Fast reusable Battle roadmap through strategic opponent AI; StartTown first playable area
Milestone: Step 10 StartTown exterior — owner accepted
State: Owner explicitly reported "PIE pass" for the corrected exterior on 2026-09-30. Original POV restored, player-house physics disabled, roof and overlap corrections saved, and native Unreal ocean and Epic sand applied. Codex verified saved/reopened editor views and 30 focused collision checks; the owner performed PIE acceptance. Interiors and opening-story gameplay remain deferred. Step 7 remains complete.

<!-- /STATUS -->

# Active Project State

**Updated:** 2026-11-13

## Current Scope

The owner authorized completing the StartTown exterior first, delegated the
remaining exterior visual decisions, and required image inspection throughout.
The direction is pixel-like 2.5D: characters including Pokemon stay 2D; the
environment is 2.5D/3D, including a real 3D sea. This task-specific delegation
does not authorize interiors or opening-story gameplay. Step 7 remains complete.

The Step 10 planning brief is
`design/gdd/step-10-first-playable-area-starttown.md`.

The user owns visual design, UI/UX, art, materials, VFX appearance, SFX
treatment, and related assets. Codex may handle mechanics, code-behind,
bindings, data, validation, and tests when authorized.

## MC-house replacement — owner accepted

The owner reported "PIE pass" on 2026-10-23 for the new Seabreeze exterior
replacing `ST_PlayerHouse`. The saved actor retains its location and yaw, with
uniform scale 1.3, 665 independent mesh parts and eleven collision components.
The obsolete house interior blocker was replaced with fitted collision.
The 697 imported assets and StartTown are saved. Source and editing details:
`Game/SourceAssets/Environment/StartTown/MC_House_Seabreeze_v3/README.md`.
Evidence: `production/evidence/player-house-import-20261023/`.

Codex verified imported mesh bounds/pivots/triangle counts and texture settings.
Computer Use was stopped before the final editor image and saved/reopened
assembly/collision checks; those are not claimed as completed. The owner
performed PIE acceptance. No PIE or Git publication was performed by Codex.
This bounded replacement is accepted; further house changes require an owner
request. Interiors and opening-story gameplay remain deferred.

## Character sprite source art

The owner approved the first NPC sprite on 2026-10-03: the office worker's
three 64x64 static views and corrected v2 SleepyClose, Yawn and Talk source
animations. This source-art package is complete at
`C:/Users/phong/Downloads/Solaris/characters/office_workder/`.

All future character sprite source assets belong under
`C:/Users/phong/Downloads/Solaris/characters/<character>/`. Preserve
`office_workder` as this NPC's exact folder name. The folder policy and
accepted pixel-anchor rule are in `docs/asset-pipeline/character-sprites.md`.
Walking, Unreal import and dialogue wiring are separate work; this record
does not expand the accepted StartTown exterior scope.

On 2026-10-03, the owner separately authorized the worker's StartTown idle
integration and specified mostly eye-closing with occasional yawning. The
already placed `Worker_NPC` Character was converted to
`/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC`, preserving its label and
transform (150, -1400, 378; zero rotation). `WorkerSprite` has an authored
neutral preview and editable transform. The approved v2 idle assets for all
three views are saved under `/Game/Art/Characters/OfficeWorker`. Blueprint
Graph plays three eye-closing actions per yawn, with editable neutral pauses.
Focused saved/reopened editor checks passed. On 2026-10-03, the owner reported
"okay, PIE approve", accepting the worker idle integration in PIE.
Walking remains deferred; the later dialogue authorization is recorded below. The owner
test and edit locations are in `Game/Tools/Characters/OfficeWorker/README.md`;
evidence is in `production/evidence/worker-idle-20261003/`. Codex performed no
PIE or Git publication; PIE execution and acceptance belonged to the owner.

## Player art replacement — undone by owner request

On 2026-10-11 the owner rejected the imported Quiet Stargazer and requested
undoing the character replacement. The original 41 overworld art packages and
19 PNGs are restored from the verified recovery copy. `BP_Trainer` and
`StartTownPlayer` use their original nine flipbooks, stride distances of 16,
Sprite offset `(0, 0, -130)`, rotation and scale. The 51 newly imported player
art packages are removed from Unreal; generated source art remains external.

The owner's unsaved StartTown map edits were saved and preserved. Only player
art bindings were restored; the map was not overwritten by its older backup.
Movement, conversation, NPCs, battle placeholders and camera remain intact.
Rollback evidence is in `production/evidence/player-replacement-20261011/`.
Saved/reopened editor checks pass for the restored nine bindings, all 473
current actor identities/transforms, 17 movement Graphs and 225 nodes. All 116
protected/restored original files match their recovery hashes, and all 51 new
art packages are absent. The restored player was inspected in the editor.
No PIE or Git publication was performed.

## Hand-pixel MC in StartTown — owner accepted

The owner authorized the hand-pixel MC import and StartTown player swap in
`production/implementation-drafts/mc-handpixel-import.md`. The hand-pixel MC
uses a native 32×32 grid. The owner set aside the fixed 64×64 rule so grid
size can vary by character. The 18 sprites and nine flipbooks are saved under
`/Game/Art/Characters/MC`.

`BP_MC` inherits `BP_Trainer` and supplies its own class defaults for sprite
preview, facing clips and stride distances. StartTown uses `BP_MCGameMode`,
with `StartTownPlayer_MC` at the original player transform and the camera
following it. The original placed `StartTownPlayer` remains available for
rollback. Its original values were Player 0, visible in game and collision
enabled. It now has possession disabled, is hidden in game and has collision
disabled. The original Trainer Blueprint and art files match their pre-edit
hashes.

Both new Blueprints compiled with warnings treated as errors. The reopened
editor and a separate non-PIE commandlet loading from disk verified the
bindings, map settings, sprite regions, clip keys and the classes and
transforms of all 472 pre-existing actors.
The MC was inspected in the sprite, flipbook, Blueprint and StartTown editor
views. The owner reported "PIE pass" on 2026-11-13. Redraw, reimport,
rollback and owner PIE steps are in
`Game/Tools/Characters/Player/handpixel/README.md`.

## Professor integration — owner accepted

On 2026-10-04 the owner authorized integrating the professor's current v4 idle
and Talk source clips, using the Character already placed in StartTown, plus
welcome dialogue. The actor retains its label `Proffesor`, transform
(150, -1660, 368; zero rotation; scale 1) and capsule settings. It is now
`/Game/Blueprints/Overworld/NPCs/BP_Professor_NPC`, inheriting `Character` like
the worker. `BP_ProfessorDialogueComponent` inherits the existing shared
`BP_NPCDialogueComponent`; its four welcome messages are owner-editable.

Blueprint Graph cycles Whistle, ScrollSmile and ScrollOhReally with an editable
three-second neutral pause. Whistle is 10 seconds; each phone clip includes
10 seconds scrolling plus retrieval/putaway, totaling 11.6 seconds. Front and
Left use current source art, Right mirrors Left, and Back has Talk only.
Music notes are an independently editable child actor,
`BP_ProfessorWhistleNotes`, with separate assets and presentation settings.
Dialogue interrupts idle/notes and resumes a neutral pause afterward.

Three scoped Blueprints compile with warnings treated as errors. Focused
saved/reopened editor checks pass for 14 flipbooks, 301 saved clean packages,
source hashes, timing, Graph targets, facing slots and placed components.
The other 471 actors retain their transforms/classes/labels; eight protected
worker/shared/trainer/widget asset hashes are unchanged. Source art, shared
dialogue Graphs, Battle, geometry and camera remain outside the edit scope.
Editor views were inspected. The owner reported "PIE pass" on 2026-10-04,
accepting this bounded integration. The retained test and editing locations
are in `Game/Tools/Characters/Professor/README.md`.
Evidence: `production/evidence/professor-integration-20261004/`.
Codex performed no PIE or Git publication; the owner performed PIE acceptance.

## Textbox source variants

On 2026-10-03, the owner selected all three dialogue-box visual directions and
requested blank assets with transparent backgrounds. Source PNGs are saved at
`C:/Users/phong/Downloads/Solaris/Textbox/1.png`, `2.png` and `3.png`: paper frame,
dark bubble and warm pixel frame respectively. Each is 1672x941 RGBA, with a
blank filled interior, preserved decorations and tail, and transparent exterior.

The owner selected a speaker-following box with a tail and word-boundary
wrapping based on maximum rendered width. Full-message layout determines box
size before text reveal; that size remains fixed during reveal. There is no
hard line limit; five lines is a provisional soft guideline.

The owner authorized implementation on 2026-10-03: import the worker's Talk
clips, shared NPC interaction/facing rules, the speaker-following dialogue box,
and an F9 textbox debug carousel with blurred side previews and Apply. C starts
talking, completes an unfinished reveal, or advances a finished message; X
advances and held X repeatedly skips. Movement pauses during dialogue; final X,
or C on the fully revealed final message, closes and restores movement.
Mouth animation stops when text finishes revealing. NPCs keep facing the player
afterward. The test sample is two messages. These rules apply to all
interactable NPCs and are recorded in `docs/editor-guides/overworld/npc-dialogue.md`.

Variant 2 was regenerated, then all three source PNGs were normalized with the
owner's explicit permission. At alpha > 8, each visible frame and tail is
1499x646 at (87, 162), on the shared 1672x941 canvas. The talking and textbox
integration is authored and saved. The owner accepted its corrected textbox
result and the later C-to-advance adjustment in PIE on 2026-10-03.

Eight scoped Blueprints compile with warnings treated as errors. Focused
non-PIE checks cover C/X sequencing, four facing cases, mouth gating, frozen
full-message layout, array-length carousel wrapping, Apply callbacks, placed
worker defaults and preservation of the existing movement wiring. Both WBPs
were inspected as rendered Designer previews with real resources. All scoped
packages and StartTown were saved and report clean. Evidence is in
`production/evidence/worker-dialogue-20261003/`.

The worker's messages and four facing clip slots are authored in
`BP_WorkerDialogueComponent` Class Defaults, inheriting the shared
`BP_NPCDialogueComponent` behavior. This avoids the observed empty animation
arrays on the placed base component after actor recompilation. The worker's
current owner-edited transform (150, -1400, 348; uniform scale 0.7775) was
preserved. The separate dialogue Enhanced Input context leaves movement and
Battle bindings intact. No C++, BattleEngine, camera or map geometry changed.
No PIE or Git publication was performed.

The owner rejected the first dialogue-box result on 2026-10-03: its tail did
not match the selected source image, and its placement was too far above the
worker. The correction preserves each complete source neck/tail at a uniform
scale matching the frame border and prevents the body's original tail opening
from stretching with the box. Source PNGs remain unchanged. `BP_Worker_NPC`
now has a separately selectable, editable `TextboxAnchor` Scene Component at
local (0, 0, 100); the box follows its location without inheriting UI scale or
rotation. The owner's worker actor transform remains unchanged. Both changed
Blueprints compile with warnings treated as errors, focused correction checks
pass, the warm frame and anchor were inspected in editor authoring views, and
all ten changed packages are saved clean. The owner reported "PIE pass" for
the corrected result on 2026-10-03.

After that pass, the owner requested C to advance when the current message is
already fully revealed. The shared `BP_PlayerConversationComponent.Interact`
Graph now chooses reveal or the existing `AdvanceMessage` operation based on
the widget's reveal state. One unfinished-message C cannot also advance; the
next press advances, and C on a finished final message closes normally. X and
held-X skipping remain unchanged. The changed Blueprint compiles with warnings
treated as errors and is saved clean; focused connected-pin checks passed.
The owner reported "PIE pass" for this final input adjustment on 2026-10-03.
Held-X speed remains owner-editable in `BP_Trainer`'s `PlayerConversation`
component under Advance Input: `HoldRepeatSeconds` controls repeat spacing,
and `HoldInitialDelaySeconds` controls the first repeat delay. The owner asked
for the editing location and will tune these values personally; no speed values
or gameplay assets were changed for that request, and no new PIE check is needed.

## Step 10 Progress and Handoff

### Current exterior delivery — 2026-09-30

- Owner rejected the first pass for flashing surfaces, exposed observatory roof
  and insufficient sea motion, then reported a top-down camera and rising/tipping
  player house. The original camera is restored from the pre-authoring map:
  Perspective, 90-degree FOV, -25-degree pitch and original player-relative offset.
  The player house had physics enabled; both village houses now verify Static
  with simulation disabled after saving/reopening. No camera/movement Graph edits.
- Repaired local house meshes have outward normals and duplicate porch parts
  removed. The observatory roof winding is corrected. Cliff/grass and path surfaces
  are separated. Invisible collision blocks no longer render or occlude.
- The owner changed the sea direction: native `ST_UnrealOcean` and
  `ST_OceanWaterZone` now use Epic's ocean material and Gerstner wave asset.
  The Blender sea, foam and wet-sand actors were removed. The beach supplies
  water depth through WaterTerrainComponent. Water is enabled in the uproject.
  The replacement map was saved and reopened; no engine plugin asset edits.
- The owner also requested Unreal sand. The beach now uses the project-owned
  `MI_StartTown_UnrealSand`, derived from Epic Landmass's SandMesh. Existing beach
  geometry is retained. Close and wide editor views were inspected; the material
  and map report clean after saving/reopening. All 30 focused editor collision
  checks passed with the native ocean. The owner subsequently confirmed acceptance
  on 2026-09-30 and explicitly reported "PIE pass". Codex did not perform PIE testing.
- Repair evidence: `production/evidence/starttown-visual-repair-20260930/`.
  Player spawn is now Z=374, above the home lane at Z=284. Original first-pass
  evidence below remains historical; it does not establish acceptance of repairs.

### First exterior pass — historical, owner rejected

- Saved `Game/Content/Maps/Overworld/StartTown.umap`: two village houses and a
  larger beach observatory with separate dome/telescope parts, raised village,
  thirteen stair treads, paths, vegetation, perimeter fences and two closed gates.
- Replaced the flat sea with a tessellated surface and a wave material. Beach,
  foam, wet sand and water are independently editable. Old `Step10_` stand-ins
  are removed; story characters are deferred, not replaced with 3D stand-ins.
- Source blends, exports, previews and editing instructions are in
  `Game/SourceAssets/Environment/StartTown/`. New Unreal assets are scoped to
  `/Game/Environment/StartTown`; existing shared environment assets were reused.
- Reopened the saved map and verified 21 floor traces (including every stair),
  six boundary traces and three clear walking segments. This is editor-world
  line-trace evidence, not capsule movement or PIE verification. The player
  starts at Z=371 above the path's Z=281 with its existing 88cm half-height.
- All 63 task packages, including the map, saved successfully and report clean.
  Reviewed overall, observatory and orthographic camera editor images. Evidence:
  `production/evidence/starttown-exterior-20260930/`.
- Owner visual review and PIE acceptance are pending. The exact owner test is
  in `Game/SourceAssets/Environment/StartTown/README.md`. No PIE or Git publication
  was performed. No Battle or player/camera Blueprint logic was changed.
- `production/StartTown-exterior-work.md` records scope and the completion audit.

### Historical planning/blockout — superseded visually by the exterior above

- The planning draft records the agreed opening sequence, automatic
  Rockruff/Buizel battle, Rowlet/Litten/Popplio starter choice, required rival
  meeting after leaving the Professor's house, and two future route openings.
  The owner's sketch is at
  `design/gdd/reference/step-10-starttown-owner-sketch.png`.
- The owner authorized a visual blockout using existing Unreal assets and cubes
  for missing assets. `Game/Content/Maps/Overworld/StartTown.umap` now has a
  compact house for the rival, beach sand, sea, a central stair, and named
  `Step10_` placeholder actors for the Professor's beach observatory/telescope,
  underground lab, basket boat, characters, starters, and route markers. The
  existing house and ground grid were preserved. The map was saved through
  Unreal MCP and its dirty state returned false.
- Unreal MCP was reachable through the local editor endpoint
  `http://127.0.0.1:8000/mcp` on 2026-09-23. The saved top-down viewport
  capture is at
  `C:/Users/phong/.codex/visualizations/2026/09/23/01a0cceb-4de6-73b1-9a53-e90942dfadee/starttown-blockout-top.png`.
- The blockout is visual only. Village and beach remain on the same flat ground;
  the route cubes do not block travel, the underground lab is a buried cube,
  and no story triggers, battle wiring, starter selection, or rival timing were
  implemented. No PIE was run. The owner has not accepted this in PIE.
- `StartTown.umap` was already modified before the blockout. A pre-blockout
  recovery copy is at
  `C:/Users/phong/AppData/Local/Temp/StartTown-pre-step10-visual-blockout-20260923.umap`.
  Preserve unrelated dirty and untracked work; nothing was staged or committed.

## Current Playable Baseline

- The BattleEngine is a stable authority for legality, state, transactions,
  RNG, events, replay, and outcomes.
- The current battle supports authored player and opponent parties, voluntary
  switching, fainting, mandatory replacement, battle-only slot swapping, and
  the validated Bag target flow.
- Normal Fight and item flows present event-derived feedback before returning
  command input.
- Step 4, Step 5, and Step 6A are complete and owner-accepted in PIE.
- Step 7 — Strategic Opponent AI has one authoritative Fight-choice path. The
  correction for the owner-reported Venusaur follow-up treats the Enemy AI's
  active opponent species as public for effectiveness knowledge, without
  exposing the player's submitted choice or inactive party. The linked Editor
  build and 50 focused and affected Automation tests passed; the owner reported
  PIE pass on 2026-09-22.
- One unrelated Step 4 switch-widget test still fails because it expects the
  Fainted texture at `/Game/UI/Battle/assets/fainted.fainted`, while the live
  asset resolves to `/Game/UI/Battle/assets/Others/fainted.fainted`. The
  affected Step 4 opponent, projection, feedback, and runtime tests all pass.
- Exported validation lives under `Game/Saved/Automation`: `Step7Fix-20260922-140336`
  (10/10), `Step7FixAffected-20260922-140615` (23/23),
  `Step7FixCallers-20260922-140712` (Step 2 and 3: 8/8),
  `Step7FixFollowup-20260922-140837` (replay and transition: 4/4), and
  `Step7FixSwitch-20260922-140955` (affected Step 4 paths: 5/5). The
  unrelated widget failure is recorded separately in the Step 4 report under
  `Step7FixCallers-20260922-140712` and its narrow rerun under
  `Step7FixFollowup-20260922-140837`.

Completed acceptance facts are recorded concisely in
`production/acceptance/completed-milestones.md`. Local session logs are transient
and are never an authority.

## Current Authorities

- `design/gdd/strategic-opponent-ai.md` — approved Step 7 behavior authority.
- `design/gdd/four-move-battle-selection.md` — accepted legal-candidate and
  opponent-policy foundation.
- `docs/architecture/adr/adr-0005-bounded-strategic-singles-opponent-policy.md`
  — accepted and implemented strategic selection architecture.
- `docs/architecture/adr/adr-0003-bounded-uniform-singles-opponent-policy.md`
  — retained foundation except for the operation name and uniform-selection
  semantics superseded by ADR-0005.
- `design/gdd/systems-index.md` — current Battle roadmap.
- `design/ux/battle-hud.md` and
  `docs/engineering/unreal/modules/input.md` — functional presentation
  and input references when relevant.
- `index.md` — repository routing.

Read only the authority needed for the current task. Historical Battle plans,
reports, gates, and evidence are not default context.

## Deferred Step 8 Follow-ups

- Bag level text and local coordinate bounds require their separate owner
  checks.
- Transition pacing and placement remain owner-directed tuning only.
- Deferred work remains deferred: recall/materialization energy visuals,
  ball-opening art, and any unapproved visual redesign.

## Scope and Validation Rules

- Preserve unrelated dirty work. Do not stage, commit, push, branch, reset,
  checkout, or alter Git history without explicit user instruction.
- Do not modify user-owned presentation decisions without a task-specific
  exception.
- For a local change, use focused validation and the relevant build. The user
  alone performs and accepts PIE testing.
- Do not rerun broad Battle or release evidence unless a shared changed
  contract genuinely requires it.
- Future roadmap requirements may justify a clean extension point, but never
  present implementation work.

## Next

The hand-pixel MC integration is complete and owner-accepted in StartTown PIE.

The professor integration is complete, with focused non-PIE validation and
owner-reported "PIE pass" on 2026-10-04. Address further professor corrections
only when specifically reported.

The worker idle integration is saved and owner-accepted in PIE on 2026-10-03.
The owner accepted the corrected NPC talking/textbox result and subsequent
C-to-advance adjustment in PIE on 2026-10-03. This bounded integration is
complete; held-X timing is now owner-directed tuning in `PlayerConversation`
component settings. Existing exterior and worker-idle acceptance remain intact.

1. Exterior acceptance is recorded from the owner's 2026-09-30 confirmation.
   Address additional exterior corrections only when specifically reported.
2. Scope and authorize interiors and opening-story gameplay separately; rival
   dialogue remains open. The exterior gates do not implement route transitions.
3. Full Step 10 acceptance remains separate from this exterior-only result.
4. Keep the unrelated Fainted-texture test failure outside the completed Step
   7 result; address it only under its own scope.
