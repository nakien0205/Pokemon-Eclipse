# Next-Battle debug menu

This Production foundation is separate from National Dex #51–150 Part 1. The
plain menu is authored in `WBP_BattleDebugMenu` and opens with **F8** from a
local player in any playable map. F8 or Escape closes it. The toggle key and
widget class are editable under **Project Settings → Pokemon Solarus → Next
Battle Debug**. The controls, labels, arrangement, and defaults are editable in
the WBP Designer. Its C++ parent provides bindings and catalog checks; it does
not author the owner's eventual visual design.

Select Player or Opponent, use **Add Pokemon** up to six members, choose the
numbered party slot, then edit species, level 1–100, regular ability, and four
move slots. The dropdown includes only moves in that species' USUM level-up or
evolution acquisitions that also have an executable move definition and a move
presentation row. Any supported USUM acquisition may be chosen at any debug
level. Blank slots are allowed, but each member needs one nonblank move and no
duplicate moves. A species with no supported move stays visible but cannot be
armed. **Arm next Battle** validates both teams and saves one pending setup.
A failed Arm leaves the prior armed setup intact. **Clear** discards it; Close
does not.

After both teams are configured, press **Arm next Battle once**, then press
**Start Battle**. This loads the map set in **Project Settings → Pokemon
Solarus → Next Battle Debug → Battle Map** (default: FoundationMap) in the
same game session. The first member of each team starts active. The current
Battle is never changed. The next successful `ABattleGameMode` battle uses the pending teams
once, after its initial deployment, HUD, and first command are ready. A failed
startup retains the pending setup; reopening the menu shows the startup error.
A newer setup armed during startup remains
pending for a later battle. The following battle without a pending setup uses
the authored `DT_BattleRuntimeScenario`. The menu does not create a new
StartTown encounter trigger. The dropdown popup background and rows are white
with black text. These styles remain editable in the WBP Designer.

When a Battle launched by **Start Battle** ends in a win or loss, the result
stays visible. Press **C** or **X** to return to the map set in **Project
Settings → Pokemon Solarus → Next Battle Debug → Return Map** (default:
StartTown). Other Battle launches keep their existing terminal behavior.

The debug setup fixes Nature to Hardy, all IVs and EVs to zero, no egg or held
item, and no PP Ups. Trainer roles, encounter policies, RNG seed ownership,
BattleEngine state, and presentation data continue to come from the authored
scenario and existing systems. Move and ability effects remain later work.

## Data and non-PIE validation

`Game/SourceData/Battle/Initial/move_learnsets.json` is the editable USUM
source. `C10B_IMPORT_PROFILE=debug_learnsets` imports its 153 rows into
`DT_BattleMoveLearnsets`; `C10B_IMPORT_MODE=verify` reloads and compares every
saved row. The import does not write the other canonical Battle tables.

Build `PokemonSolarusEditor`, reload the WBP in the editor, and confirm the
Designer contains `SideBox`, `MemberBox`, `SpeciesBox`, `LevelBox`, `AbilityBox`,
`Move1Box` through `Move4Box`, six action buttons including `StartBattleButton`,
and `StatusText`. The
editor-only creation script refuses to overwrite an existing edited WBP;
`SOLARUS_DEBUG_WIDGET_MODE=verify` checks every saved binding. Inspect the
Project Settings toggle and the input assets; the closed Arrow/C/X/V Battle
mapping is unchanged. Run the focused `PokemonSolarus.Battle.DebugNextBattle.`
Automation filter and affected DataSource filters without starting PIE. Read
the exported `index.json` counters, not merely the process exit code.

## Owner PIE check

Codex never starts or inspects PIE. The owner should:

1. In StartTown, press F8. Under **Team: Player**, press **Add Pokemon** and
   select Dugtrio, Arena Trap, and Scratch. Change **Team** to **Opponent**,
   press **Add Pokemon**, then select Gyarados, Intimidate, and Bite. Set the
   levels as desired. Press **Arm next Battle once after both teams are ready**,
   then press **Start Battle**. Confirm the dropdown lists have white
   backgrounds with readable black text.
2. Confirm FoundationMap loads in the same PIE session and the fight starts.
   Confirm both selected parties, first active member on each side, displayed
   level, ability and moves, side-correct front/back sprites, and working
   command input after opening deployment. Report any load or HUD error.
3. In a separate check, try Clefable as one of the members. Arm should refuse
   it because none of its USUM moves are executable yet. Confirm the last
   valid armed setup remains intact. Confirm F8/Escape close the menu and
   Clear discards a pending setup.
4. Win a debug Battle and wait for **You won.** to appear. Press C; confirm
   StartTown loads in the same PIE session and the trainer can move. Repeat
   with a loss and press X after **You lost.** appears. Before the result,
   C and X must keep their normal Battle functions. Report a missing result,
   missing return, wrong map, or blocked movement with the relevant log error.

Report the observed result for each step and the relevant log error on failure.

**Owner acceptance:** The owner reported **PIE Pass** on 2026-09-24 for the
debug Battle win/loss return flow.
