# Next-Battle debug menu

This Production foundation is separate from National Dex #51–150 Part 1. The
plain menu is authored in `WBP_BattleDebugMenu` and opens with **F8** from a
local player in any playable map. F8 or Escape closes it. The toggle key and
widget class are editable under **Project Settings → Pokemon Solarus → Next
Battle Debug**. The controls, labels, arrangement, and defaults are editable in
the WBP Designer. Its C++ parent provides bindings and catalog checks; it does
not author the owner's eventual visual design.

Select **Player**, **Opponent AI**, or **Opponent Player** to view that team's
separate sheet. Each sheet always
shows six numbered panels in a three-by-two grid. Choose a species in an empty
panel to fill it; **Delete** at the bottom left empties only that panel. Switching
Team keeps all three sheets while the menu is open. Closing the menu discards
unarmed edits; an already armed setup remains available when the menu reopens.
Each panel has a fixed sprite frame, a typed whole-number level from 1–100,
species, regular ability, four move slots, and a read-only Held item placeholder.
The frame reads **Empty** when no species is chosen. A species with an icon shows
the icon at its natural aspect ratio inside the frame; a missing icon leaves the
frame empty. Each species, ability, and move field combines typing and a dropdown
in one control. Typing filters its dropdown by a case-insensitive prefix:
`char` shows Charizard, but not Chimchar. Opening an unfiltered species dropdown
lists every available species. Move dropdowns also include **(blank)** to clear
a move. Typing opens and updates the dropdown immediately while the search field
keeps keyboard focus. Choosing an entry returns focus to that field so typing can
replace the choice. When a prefix has no matches, the results list closes until
the text changes or the arrow is opened. While results are open, Up and Down
move a visible highlight through the filtered list, scrolling it into view;
Enter chooses the highlighted result. Keyboard navigation keeps typing focus
in the search field. Up and Down wrap between the first and last result.
Held items remain none in the next Battle.

The move dropdown includes only moves in that species' USUM level-up or
evolution acquisitions that also have an executable move definition and a move
presentation row. Any supported USUM acquisition may be chosen at any debug
level. Blank slots are allowed, but each member needs one nonblank move and no
duplicate moves. A species with no supported move stays visible but cannot be
armed. **PvE** validates Player and Opponent AI; **SvS** validates Player and
Opponent Player. Either button arms one pending setup and loads the Battle map.
Failed validation leaves the prior armed setup intact. **Clear** empties all
three sheets and discards the pending setup; Close does not discard it.

After configuring the two teams for the desired mode, press **PvE** or **SvS**.
This loads the map set in **Project Settings → Pokemon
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

In SvS, the same player chooses the Player action and then the Opponent Player
action for each round. The battle camera and physical sides stay in place.
The opponent's Fight, Pokemon, Bag, and faint-replacement choices use its own
decision request; the strategic opponent AI is not called. The BattleEngine
still resolves legal actions in its usual priority and speed order. The
debug-only opponent is human controlled and starts with a copy of the authored
Player Bag. Run remains unavailable in this Trainer Battle. Only the selected
opponent sheet is used; browsing a sheet does not change the launch mode.

When a Battle launched by either button ends in a win or loss, the result
stays visible. Press **C** or **X** to return to the map set in **Project
Settings → Pokemon Solarus → Next Battle Debug → Return Map** (default:
StartTown). Other Battle launches keep their existing terminal behavior.

The debug setup fixes Nature to Hardy, all IVs and EVs to zero, no egg or held
item, and no PP Ups. Trainer roles, encounter policies, RNG seed ownership,
BattleEngine state, and presentation data continue to come from the authored
scenario and existing systems. SvS overrides only the debug opponent's
controller, selector profile, and starting Bag. Move and ability effects
remain separate work.

## Data and non-PIE validation

`Game/SourceData/Battle/Initial/move_learnsets.json` is the editable USUM
source. `C10B_IMPORT_PROFILE=debug_learnsets` imports its 153 rows into
`DT_BattleMoveLearnsets`; `C10B_IMPORT_MODE=verify` reloads and compares every
saved row. The import does not write the other canonical Battle tables.

Build `PokemonSolarusEditor` and reload `WBP_BattleDebugMenu` and
`WBP_BattleDebugPokemonSlot` in the editor. Confirm the menu Designer has
`SideBox`, `Slot1` through `Slot6`, `StartBattleButton` (PvE),
`SelfVsSelfButton` (SvS), `ClearButton`,
`CloseButton`, and `StatusText`. Confirm the slot Designer has the fixed sprite
frame, typed level, six combined search/dropdown controls, held-item
placeholder, and `DeleteButton`. The redesign script refuses to overwrite an
existing slot asset; the original editor-only creation script remains for
initial setup, not this redesign. Inspect the
Project Settings toggle and the input assets; the closed Arrow/C/X/V Battle
mapping is unchanged. Run the focused `PokemonSolarus.Battle.DebugNextBattle.`
Automation filter (with `-Rendered`, so the layout test runs) and affected
DataSource filters without starting PIE. Read
the exported `index.json` counters, not merely the process exit code.

## Owner PIE check

Codex never starts or inspects PIE. The owner should:

1. In StartTown, press F8. Confirm six panels appear for **Player** with **Empty**
   sprite frames. Open an empty species dropdown and confirm it lists species.
   Type `char` without touching the arrow. The dropdown should open as you type,
   show Charizard but not Chimchar, and keep accepting more typing. Press Down
   twice to highlight another result, then Enter to select it; check that Up
   also moves the highlight. Select a result by mouse, then type again to
   replace it. Repeat the live filter, keyboard selection, and reselection
   with one ability and one move. In one
   panel select Dugtrio, Arena Trap, and Scratch; type a level. Switch to
   **Opponent AI** and select Gyarados, Intimidate, and Bite in one panel. Switch
   back to Player and confirm its edits remain; switch again to Opponent AI. Test
   Delete on another filled panel, leaving its position empty. Confirm a
   species icon appears at its natural aspect ratio when available and no image
   appears when absent; the sprite frame must not widen the level input. Confirm
   Held item is marked unavailable. Press **PvE** once. Confirm the
   dropdown lists have white backgrounds with readable black text.
2. Confirm FoundationMap loads in the same PIE session and the fight starts.
   Confirm both selected parties, first active member on each side, displayed
   level, ability and moves, side-correct front/back sprites, and working
   command input after opening deployment. Report any load or HUD error.
3. In a separate check, try a species with no currently executable USUM move,
   if the catalog contains one. The launch button should refuse it. Confirm the last
   valid armed setup remains intact. Confirm F8/Escape close the menu, unarmed
   sheet edits disappear on reopening, and Clear discards a pending setup.
4. Win a debug Battle and wait for **You won.** to appear. Press C; confirm
   StartTown loads in the same PIE session and the trainer can move. Repeat
   with a loss and press X after **You lost.** appears. Before the result,
   C and X must keep their normal Battle functions. Report a missing result,
   missing return, wrong map, or blocked movement with the relevant log error.
5. Configure a Player team and a distinct Opponent Player team, then press
   **SvS**. Confirm the first command selects a Player action and the next
   command selects an Opponent Player action without an AI choice. Choose
   different Fight moves and confirm normal priority/speed resolution while
   the camera and field sides remain fixed. Repeat with a voluntary Pokemon
   switch on each side. If a Pokemon faints while reserves remain, choose that
   side's replacement manually. Open Bag for each side and confirm each sees
   its own available items; use one when a legal target exists. Report any
   automatic opponent choice, wrong side or moves in the selector, failed
   transition, missing item, or camera change with the relevant log error.

Report the observed result for each step and the relevant log error on failure.

**Owner acceptance:** The owner reported **PIE Pass** on 2026-09-25 for the
redesigned debug menu and SvS flow, including the Team selector label fix. The
owner also reported **PIE Pass** on 2026-09-24 for the debug Battle win/loss
return flow.
