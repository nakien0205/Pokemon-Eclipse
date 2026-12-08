# Hand-pixel player character

`BP_MC` inherits movement, input and dialogue from `BP_Trainer`. StartTown
uses `BP_MCGameMode` and the placed `StartTownPlayer_MC` actor. The camera's
`Follow Target` points to that actor.

## Edit the character

- Edit the pixel grids, palette and animation frame order in
  `author_mc_sprites.py`. The MC uses a 32×32 grid. Grid size varies by character.
- Edit sprite pivots in `/Game/Art/Characters/MC/Sprites` and preview the idle,
  walk and run clips in `/Game/Art/Characters/MC/Flipbooks`. Reimporting resets
  the sprite and flipbook settings managed by `import_mc_art.py`.
- In `/Game/Blueprints/Overworld/Player/BP_MC`, use **Class Defaults** for the
  nine facing flipbooks and the two stride distances. The inherited Sprite
  has an editable front-idle preview and a Z offset of −90. Right-facing
  mirrors the left art using the inherited graph.

## Redraw and reimport

From the repository root, with Pillow available, check the definition and
regenerate the native sheet, manifest and previews. The script runs the shared
checker in `Game/Tools/Characters/SpritePipeline/` and exports only when it
reports no errors. Rules: `docs/asset-pipeline/sprite-creation.md` and
`sprite-animation.md`.

```powershell
python Game/Tools/Characters/Player/handpixel/author_mc_sprites.py
```

In Unreal Editor outside PIE, reimport `out/MC_sheet.png` into the existing
`/Game/Art/Characters/MC/Textures/T_MC_Overworld` texture. Use **Reimport With
New File** if the source path has moved. With Unreal MCP running, update the
existing sprites and flipbooks from the regenerated manifest.

```powershell
python Game/Tools/Environment/StartTown/editor_rpc.py call_tool --script Game/Tools/Characters/Player/handpixel/import_mc_art.py --data Game/Tools/Characters/Player/handpixel/out/MC_sheet.json
```

The shared `Game/Tools/Characters/SpritePipeline/import_character.py` does the
same job for any character and is meant to replace `import_mc_art.py`. Its
`--verify-only` mode has been run against the MC and reports no mismatches.

If frames were only redrawn, `SpritePipeline/reimport_sheet_texture.py` is
enough: it re-reads the sheet into the existing texture and leaves sprites and
flipbooks alone.

On 2026-11-15, at the owner's request, 13 fill pixels on the outside edge of
nine walk and run frames were changed to outline colour, and the sheet was
reimported. The texture exported from Unreal matches the new sheet exactly.
The owner reported "PIE pass" for this change on 2026-11-15.

Keep the frame and clip names used by `BP_MC`. Check the import result for 18
sprites, nine flipbooks and an empty `dirty_after_save` list. Inspect the
sprite and flipbook previews before testing in StartTown.

The repository currently ignores `Game/Content/Art/`. The 28 MC art packages
are saved in the local checkout and are required by `BP_MC`.

## Restore the original StartTown player

1. In StartTown **World Settings**, set **GameMode Override** to the original
   `/Game/Art/trainer/side/BP_TrainerGameMode`.
2. On `StartTownCamera`, point **Follow Target** back to `StartTownPlayer`.
3. On `StartTownPlayer`, set **Auto Possess Player** to **Player 0** and clear
   **Actor Hidden In Game**. If the actor is hidden in the editor, show it
   with its Outliner eye. Restore the original actor-level collision by
   selecting only `StartTownPlayer` and entering this in the editor command box.

   ```text
   py import unreal; a, = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_selected_level_actors(); assert a.get_actor_label() == 'StartTownPlayer'; a.modify(); a.set_actor_enable_collision(True)
   ```

4. Remove the `StartTownPlayer_MC` placed instance and save StartTown. Its
   Blueprint and art assets remain available for reuse.

## Owner PIE check

Open StartTown and start Play from **Default Player Start**. Expect a single
controllable hand-pixel MC at the original start spot. Walk with the arrows
and run with Shift plus an arrow in all four directions. Check that Right
mirrors Left, each direction returns to its own idle on release, and the
camera follows the MC. Walk up and down the stairs and press `C` near both
the worker and the professor to open and advance their dialogue. Movement
should resume when each conversation closes.

Report a pass, or give the action and location of the first problem. Watch
for a second player, the old sprite, a fixed camera, a wrong facing or clip,
blocked stairs, or dialogue that fails to open, advance or release movement.
