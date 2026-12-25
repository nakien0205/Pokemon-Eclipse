# Accepted work moved out of active.md on 2026-12-24

## Accepted work (details in the history file)

| Item | Owner PIE pass | Where to edit / test |
|---|---|---|
| StartTown exterior (native ocean, Unreal sand, original camera) | 2026-09-30 | `production/evidence/starttown-visual-repair-20260930/` |
| Worker NPC idle | 2026-10-03 | `Game/Tools/Characters/OfficeWorker/README.md` |
| NPC dialogue + speaker-following textbox, C/X advance | 2026-10-03 | `docs/editor-guides/overworld/npc-dialogue.md` |
| Professor idle, notes, welcome dialogue | 2026-10-04 | `Game/Tools/Characters/Professor/README.md` |
| MC house replacement (Seabreeze) | 2026-10-23 | `Game/SourceAssets/Environment/StartTown/MC_House_Seabreeze_v3/README.md` |
| Hand-pixel MC (`BP_MC`, 32x32 grid) as StartTown player; 13 edge pixels outlined and owner PIE pass 2026-11-15 | 2026-11-13 | `Game/Tools/Characters/Player/handpixel/README.md` |
| Battle status-ball source art (Poison, Burn + cauldron backup, Paralysis, Freeze, Sleep), 64x64; not imported into Unreal | Owner accepted 2026-12-09 (no PIE) | `Game/SourceAssets/UI/StatusBalls/README.md` |

- Quiet Stargazer player art was rejected and undone on 2026-10-11.
- Character sprites are hand-placed pixel grids; grid size varies by
  character. Definitions live in `Game/Tools/Characters/<Character>/`, concept
  and reference images under `C:/Users/phong/Downloads/Solaris/characters/`.
  Pipeline: `docs/asset-pipeline/sprite-creation.md` and `sprite-animation.md`.
- Held-X dialogue speed is owner-tuned in `BP_Trainer` → `PlayerConversation`
  → Advance Input.
