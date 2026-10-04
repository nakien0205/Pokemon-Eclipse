# Worker idle animation

The existing `Worker_NPC` Character actor was converted to
`/Game/Blueprints/Overworld/NPCs/BP_Worker_NPC`, preserving the owner's placement
at X=150, Y=-1400, Z=378 and zero rotation. Its Outliner label remains `Worker_NPC`.

`WorkerSprite` is an editor-authored PaperFlipbook component. Its sprite,
transform, scale and material are editable in the Blueprint viewport and Details.
The initial front sprite has relative Z=-104, yaw=90 and uniform scale=3.2.
The capsule and movement component retain the original Character settings.

## Editable idle behavior

The Blueprint's **Idle Animation** category contains:

- `NeutralFlipbook`, `SleepyCloseFlipbook`, `YawnFlipbook`.
- `IdlePauseSeconds`: 3 seconds by default, clamped to at least 0.1 seconds.
- `EyeClosingsBetweenYawns`: 3 by default, clamped to at least one eye-closing action.

BeginPlay resets the private action counter and displays neutral. After the
pause, `PlayNextIdle` chooses a single action. Three eye-closing actions are
followed by one yawn. `WorkerSprite.OnFinishedPlaying` calls `RestoreNeutral`,
which displays the exact static pose and schedules the next pause. Actions use
the imported flipbook's own timing; completion is driven by the component event.
Construction Script also shows neutral for editor authoring without PIE.

Source art remains at
`C:/Users/phong/Downloads/Solaris/characters/office_workder/`.
Imported textures, sprites and flipbooks are under
`/Game/Art/Characters/OfficeWorker`. Front, Back and Left have independent
neutral, eye-closing and yawn assets. The placed worker initially uses Front.
Eye-closing is 3.4 seconds; yawning is 2.9 seconds at 10 FPS, using the approved
per-pose hold counts. Texture filtering is nearest-neighbour with no mipmaps.
Walking remains outside this idle task. The later authorized talking and
direction integration is documented in
`docs/editor-guides/overworld/npc-dialogue.md`; its owner PIE acceptance is
separate from the accepted idle integration.

The repository already ignores `Game/Content/Art/`. These imported art assets
are saved locally under that policy; the ignore rules were not changed.

## Editor tools

- `import_idle_assets.py`: first import only; refuses existing assets.
- `configure_idle_blueprint.py`: MCP authoring of variables and component defaults.
- The four `.dsl` files: source for the corresponding Blueprint graphs.
- `refresh_placed_sprite.py`: applies the template's authored transform using
  component transform functions, keeping the placed sprite in sync.
- `validate_idle_assets.py`: focused read-only checks of source anchors, clip
  timing, texture settings, actor identity, placement and saved editor sprite.

The Python files that import `unreal` run through Unreal's Python console.
`configure_idle_blueprint.py` runs through the existing `editor_rpc.py --script`
tool orchestrator. Runtime behavior lives in Blueprint Graph, with no new C++.

## Owner PIE check

The owner accepted this integration on 2026-10-03 with "okay, PIE approve".
The following check is retained for future verification of changes.

Open StartTown and start PIE yourself. Find Worker_NPC beside the player near
the house. Observe for about 60 seconds:

1. One worker appears at the authored position and remains standing on the path.
2. After a three-second neutral pause, he closes and reopens his eyes.
3. After three eye-closing actions, he yawns once, then returns to neutral.
4. The sequence repeats, with neutral pauses between actions. The first yawn
   should begin around 22 seconds after BeginPlay with the default settings.
5. His hair, clothes and feet remain stable while his eyes and mouth animate.
   The existing player movement and camera continue to work.

Report a pass, or the failing step and a screenshot/video if the sprite is
missing, changes size, slides, flickers, stays stuck, duplicates, or blocks
normal player movement unexpectedly. Codex did not execute or inspect PIE.

Saved editor evidence is in `production/evidence/worker-idle-20261003/`.
