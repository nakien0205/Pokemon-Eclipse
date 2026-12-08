# Hand-pixel MC: finish import and make StartTown play as it

Handoff plan written 2026-11-13. The owner asked for the new hand-drawn MC to
be imported, made into a playable character, and used when Play is clicked in
StartTown. Work was interrupted partway through the art import.

## Owner decisions already made

- The MC is drawn as explicit pixel grids, not AI-generated. Style rules are in
  `docs/archive/historical-drafts/character-sprites.md` under "Target overworld
  art style"; the current pipeline is `docs/asset-pipeline/sprite-creation.md`.
- The current MC (`BP_Trainer`, its art, its graphs) must not be modified.
- The owner wants World Settings changed so Play uses the new character.
- PIE is performed and accepted by the owner only. Do not run PIE.
- No Git operations.

## What exists now

Source art, all in `Game/Tools/Characters/Player/handpixel/`:

- `author_mc_sprites.py`: the pixel grids and exporter. Run it to regenerate `out/`.
- `out/MC_sheet.png`: 576x32 strip of 18 native 32x32 frames.
- `out/MC_sheet.json`: frame order, sole row (30), and the six walk/run clips
  with fps (walk 7, run 8).
- `out/frames/`, `out/previews/`, `out/MC_review.png`: per-frame PNGs, GIFs, review sheet.
- `import_mc_art.py`: Unreal MCP tool script that builds sprites and flipbooks.

Unreal assets created so far under `/Game/Art/Characters/MC`:

- `Textures/T_MC_Overworld`: imported, nearest filter, no mips, `TC_EditorIcon`,
  `TEXTUREGROUP_Pixels2D`.
- `Sprites/S_<frame>`: 18 sprites, duplicated from
  `/Game/Art/trainer/idle/front_Sprite` and repointed. Custom pivot at the sole
  line, `pixelsPerUnrealUnit = 25/843`, no collision.
- `Flipbooks/FB_MC_<Front|Back|Left>_<Idle|Walk|Run>`: nine flipbooks,
  duplicated from `/Game/Art/trainer/front/front_walk`.

A first full run of `import_mc_art.py` succeeded and saved all 28 assets clean.

## Unverified state: check this first

The last action was a rerun of `import_mc_art.py` after adding a line that sets
each sprite's `sourceTextureDimension` to the real sheet size (576x32). The
copied template recorded 1254x1254, which Paper2D may use to rescale the sprite
on load. That rerun was stopped mid-call. The script file contains the new
line, but it is unknown whether the editor applied it or whether the property
is writable through `ObjectTools.set_properties`.

1. Confirm the editor is open on `/Game/Maps/Overworld/StartTown`, PIE is not
   running, and MCP answers at `http://127.0.0.1:8000/mcp`.
2. Rerun the script (it reuses existing assets):
   `python Game/Tools/Environment/StartTown/editor_rpc.py call_tool --script Game/Tools/Characters/Player/handpixel/import_mc_art.py --data Game/Tools/Characters/Player/handpixel/out/MC_sheet.json`
3. If setting `sourceTextureDimension` fails, remove that line and instead
   create the sprites fresh rather than by duplicating the old template, or
   confirm after an editor restart that sprite `sourceUV`, `sourceDimension` and
   `renderGeometry` are unchanged.
4. Check each sprite: `sourceUV.x = index * 32`, `sourceDimension = 32x32`,
   render box no larger than 32 px and inside its own cell.
5. Sprites and flipbooks cannot be captured with `CaptureAssetImage`. Inspect
   them visually in the editor another way before claiming they look right.

## Remaining work

### 1. Create the character Blueprint

Create `/Game/Blueprints/Overworld/Player/BP_MC` as a **child of `BP_Trainer`**,
not a duplicate. `BP_PlayerConversationComponent` references `BP_Trainer`, so a
child keeps dialogue, input and movement working with no graph edits.

Set only class defaults on `BP_MC`:

| Property | Value |
| --- | --- |
| `IdleDownFlipbook` / `IdleUpFlipbook` / `IdleSideFlipbook` | `FB_MC_Front_Idle` / `FB_MC_Back_Idle` / `FB_MC_Left_Idle` |
| `WalkDownFlipbook` / `WalkUpFlipbook` / `WalkSideFlipbook` | `FB_MC_Front_Walk` / `FB_MC_Back_Walk` / `FB_MC_Left_Walk` |
| `RunDownFlipbook` / `RunUpFlipbook` / `RunSideFlipbook` | `FB_MC_Front_Run` / `FB_MC_Back_Run` / `FB_MC_Left_Run` |
| `WalkStrideDistance` | 45.7 (0.571 s cycle at 80 cm/s) |
| `RunStrideDistance` | 80 (0.5 s cycle at 160 cm/s) |
| Sprite component `sourceFlipbook` | `FB_MC_Front_Idle` |
| Sprite component `relativeLocation` | `(0, 0, -90)`; the new pivot is at the soles, the old art needed -130 |

Leave sprite rotation `(0, 90, 0)` and scale `0.16` as inherited. The existing
graph mirrors the Left art on X for right-facing. Compile with warnings as errors.

### 2. Make Play use it

Current StartTown setup:

- World Settings game mode is `/Game/Art/trainer/side/BP_TrainerGameMode`,
  default pawn `BP_Trainer`.
- The placed actor `BP_Trainer_C_1` (label `StartTownPlayer`) at
  `(150, -1550, 354)`, scale `0.7775`, has `AutoPossessPlayer = Player0`. A
  placed auto-possessing pawn wins over the game mode's default pawn, so
  changing World Settings alone does nothing.
- `BP_OverworldCamera_C_0.FollowTarget` is a direct reference to that placed actor.
- `PlayerStart_0` is at `(150, -1550, 374)`.

Recommended steps:

1. Create `/Game/Blueprints/Overworld/Player/BP_MCGameMode` as a child of
   `BP_TrainerGameMode` with `DefaultPawnClass = BP_MC`. Do not edit
   `BP_TrainerGameMode`; the CameraRecovery map also references it.
2. Set StartTown World Settings `GameMode Override` to `BP_MCGameMode`.
3. Place a `BP_MC` actor at the old player's transform and scale, labelled
   `StartTownPlayer_MC`, with `AutoPossessPlayer = Player0`.
4. Point the camera's `FollowTarget` at the new actor. No camera graph edit.
5. On the old placed `StartTownPlayer`: set `AutoPossessPlayer = Disabled`,
   hide it in game, and disable its actor collision. Do not delete it. Record
   the three original values so it can be restored. An unpossessed `BP_Trainer`
   adds no input mappings, because `InitializeMovementInput` uses its own controller.

Step 5 edits the placed instance of the old MC, not the `BP_Trainer` asset.
Tell the owner this explicitly, since "do not touch the current MC" was stated
earlier in the session.

### 3. Save and validate outside PIE

- Save the new Blueprints, the map and all MC art; confirm none report dirty.
- Reopen the map and recheck: nine flipbook bindings on `BP_MC` and the placed
  actor, game mode override, camera target, old actor's three changed values.
- Confirm every other actor's transform and class is unchanged.
- `Game/Tools/Overworld/validate_ground_movement.py` targets `BP_Trainer` and
  `BP_Trainer_C_1`; it should still pass for the untouched Blueprint, but its
  placed-player checks describe the old actor. Do not edit it to pass; write a
  small separate validator for `BP_MC` if needed.

### 4. Record and hand over

- Add `Game/Tools/Characters/Player/handpixel/README.md`: edit locations,
  how to redraw and reimport, and how to revert to the old MC.
- Update `production/session-state/active.md`. Note that the owner set aside
  the fixed 64x64 rule; grid size now varies by character.
- Give the owner the PIE check: walk and run in four directions, right mirrors
  left, idle on stop, stairs, talking to the worker and professor, camera follow.

## Known gaps to tell the owner

- The MC is 32x32 native next to 64x64 NPCs; relative detail will differ.
- Sprite size was matched to the old MC's on-screen height (about 135 units
  before the 0.7775 actor scale). It has not been seen in the level.
- Front and back step B frames are mirrored step A bodies. The side run has no
  forward head lean.

## Tooling notes

- `ObjectTools.set_properties` takes `values` as a JSON **string**, not an object.
- Array properties cannot be resized and edited in one call; match length first.
- `execute_tool_script` cannot `import unreal`; only `execute_tool` and a few
  stdlib modules are available.
- The Slate inspector returned no windows this session, so the `py "<file>"`
  console route in `Game/Tools/Overworld/Dialogue/run_editor_python.py` was unavailable.
- `SceneTools.find_actors` needs every parameter passed, with `actor_type` as
  `{"refPath": "/Script/Engine.PlayerStart"}` style class paths.
