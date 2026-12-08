# Player art replacement — 2026-10-11

**Undone by owner request on 2026-10-11.** The old player art, nine bindings,
stride distances and Sprite transform are restored. The new 51 Unreal assets
have been removed. The owner's unsaved map changes were preserved; generated
source PNGs remain outside Unreal. The migration and validation sections below
are historical and do not describe the current player. Use
`Game/Tools/Overworld/validate_ground_movement.py` for the restored player.
Rollback records are in the same evidence directory, prefixed `undo-`.
The rejected Unreal packages are archived under
`C:/Users/phong/AppData/Local/Temp/Solarus-player-before-undo-20261011/`.
`restore_previous_player.py` records the scoped binding rollback;
`validate_restored_player.py` checks the restored bindings and preservation
of the owner's current actor transforms.
Saved/reopened rollback checks pass: the original nine flipbooks/settings are
active, all 51 rejected art assets are absent, all 473 current actor transforms
are preserved, 116 original files match recovery hashes, and the focused
17-Graph/225-node movement validator passes. The old player was inspected in
the editor. Codex did not perform PIE.

The owner requested importing the Quiet Stargazer and replacing the old
overworld player art. Battle Emerald placeholder art is preserved by explicit
owner instruction. This work changes art bindings and animation stride tuning;
the existing player Blueprint, movement Graphs, input, conversation component,
capsule, actor transform and camera remain in place.

## Editing locations

- New art: `/Game/Art/Characters/Player`, with separate Textures, Sprites and
  Flipbooks folders. There are 51 assets: nine textures, 33 sprites and nine
  flipbooks. Each imported sprite cell remains native 64x64.
- Player: `/Game/Art/trainer/idle/BP_Trainer`; placed actor `StartTownPlayer` in
  `/Game/Maps/Overworld/StartTown`. The nine existing Idle/Walk/Run Down/Up/Side
  properties select Front/Back/Left clips. Right mirrors Left through the
  existing Graph.
- Front editor preview: `FB_Player_Front_Idle`, assigned to the Blueprint's
  inherited `Sprite` component and the placed player. Component rotation and
  scale remain `(0, 90, 0)` and `(0.16, 0.16, 0.16)`.
- Registration: sprite custom pivot `(32, 60)`; component location `(0, 0, -88)`
  aligns the source sole boundary with the capsule base. Pixels per Unreal unit
  is `56 / 1143`, retaining the old front silhouette's 182.88 cm world height.
  These remain editable asset/component settings.
- Walk: four frames at 6.25 fps, 0.64 seconds. Run: six frames at 12.5 fps,
  0.48 seconds. Existing velocity-based playback uses editable stride distances
  51.2 cm and 76.8 cm, matching the source timing at speeds 80 and 160 cm/s.

Source art remains under
`C:/Users/phong/Downloads/Solaris/characters/player/`. No source pixels changed.
The old 41 overworld art packages and 19 PNGs were removed. Functional assets
and the battle placeholder reference assets remain under `/Game/Art/trainer`.

## Validation and recovery

Evidence: `production/evidence/player-replacement-20261011/`. Saved assets and
StartTown were reopened after an editor restart. Non-PIE checks pass for source
hashes, native frame cells, binary alpha, the 24-color source palette, clip
timing, nine Blueprint/instance bindings, component registration, clean saved
packages and unchanged actor identities/transforms. All 17 player Graphs and
225 nodes are unchanged; 56 protected files retain their original hashes.

Recovery copy:
`C:/Users/phong/AppData/Local/Temp/Solarus-player-replacement-20261011/`.
Unreal deleted the old flipbooks/sprites but retained 16 textures through cached
sprite references. After verifying no unsaved content/maps and closing the
editor, the exact backed-up texture allowlist and old PNGs were removed from
disk. The editor reopened successfully; StartTown's map check had no errors or
warnings. No PIE or Git publication was performed.

The repository currently ignores the new `.uasset` art and `BP_Trainer.uasset`;
the local assets are saved, but ordinary Git status does not list them. The
owner controls whether/how these binary assets are versioned.

## Owner PIE check — pending

Open StartTown and run PIE yourself. Use arrows to walk Front, Back, Left and
Right, then hold LeftShift and repeat each direction. Expect the correct new
walk/run clip, smooth loops, Right mirrored from Left, and directional idle
when movement stops. No old trainer art should appear.

Walk diagonally, press against a blocking wall, and travel up/down the stairs.
Expect the existing movement/collision/camera behavior, blocked movement
returning to idle, feet following the floor, and no whole-character sinking or
floating. Running includes the approved one-pixel lift in its airborne frames.

Talk to the worker and professor with C; finish/advance with C and X. Expect
movement to pause during dialogue and resume afterward with the new player art.
If using a controller, repeat movement/run with the existing stick/D-pad and
right face button mappings. Report pass or the direction/action/location where
the result fails, preferably with an image or clip.

## Tool responsibilities

- `inspect_player.py`: read-only baseline inventory.
- `import_player_art.py`: source-to-Paper2D import; refuses existing destinations.
- `bind_player_art.py`: editable player art slots and registration.
- `remove_legacy_player_art.py`: referencer preflight and editor deletion.
- `finish_legacy_cleanup.py`: exact recovery-verified disk cleanup with editor closed.
- `validate_player_art.py`: saved asset/binding/level preservation checks.
- `Game/Tools/Overworld/validate_ground_movement.py`: existing focused Graph and
  input validator, updated for the new preview and registration.

Authoring/removal scripts record this completed migration; do not rerun them
against an already replaced player. Run validation only outside PIE.
