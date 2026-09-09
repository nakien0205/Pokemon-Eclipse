# Step 2 Command Child Flows — Implementation Record

> **Mode:** Playable implementation from the approved prototype-mode draft
> **Status:** Implemented, agent-verified in PIE, and accepted by the owner
> **Date:** 2026-09-09

## Scope

This record covers the smallest native implementation for the accepted Command
Child Flows design. `FBattleEngine` remains the sole owner of battle state,
legality, RNG, events, replay, and outcomes.

Bag and Pokémon are local presentation overlays. They do not create engine
decisions, consume turns, or mutate battle state. Run uses the exact currently
presented action request and the existing engine wild-action path.

## Code changed

- `BattleCommandWidget` allows local Bag/Pokémon confirmation while unavailable
  engine-backed commands remain inert.
- `BattleHUDWidgetCommandChildFlows` implements guarded open/close, collapse,
  duplicate-open rejection, and exact-focus restoration.
- `BattleHUDWidget` and move-selection transitions collapse child flows safely.
- `BattlePlayerController` makes arrows, Confirm, and Battle Info inert while a
  child flow is open; Cancel closes it.
- `BattleGameModeFourMoveFlow` validates request identity, submits Run through
  the existing opponent policy and wild-action path, presents Escape, and
  continues the turn after a failed Run.
- `BattleEngineOpponentPolicy` now accepts an already-validated player Run as
  the first action while it locks the opponent fallback action. Fight remains
  the only other accepted player action at this boundary.

## Assets and scenario data

- `WBP_BattleHUD` now contains the bound `Canvas_BagOverlay` and
  `Canvas_PokemonOverlay` widgets. Both are opaque, full-screen, collapsed by
  default, and compiled and saved successfully.
- The authoritative initial scenario is Wild with Run allowed and uses seed
  `23449611999008084`, selected to exercise successful escape in the playable
  scenario.
- Full source validation passed with no diagnostics. The accepted
  `runtime_scenario` SHA-256 is
  `904367D8D2A691624EF8F1A737AB97EB9BBBD4DE46565B13E39A8CB5A39DEC18`.
- The official `step1` importer probe passed, then imported
  `move_presentations` and `runtime_scenario` successfully. The live
  `DT_BattleRuntimeScenario` row was re-read and matches the Wild, Run-enabled
  scenario and seed above.

## Tests and validation

- `PokemonSolarusEditor Win64 Development` build: passed.
- `PokemonSolarus.Battle.Step2.CommandChildFlows`: 2/2 passed.
- `PokemonSolarus.UI.Battle.Command`: 7/7 passed.
- `PokemonSolarus.Battle.Step1.RuntimeFlow`: 2/2 passed.
- `PokemonSolarus.Battle.Step1.UI.Selector.CancellationAndOverlay`: 1/1 passed.
- `PokemonSolarus.Battle.C09B.Run`: 2/2 passed.
- Post-import focused rerun: 5/5 passed across all Step 2 tests and both C09B
  Run tests.
- Shared opponent-policy regression: 7/7 passed, including the new
  `PokemonSolarus.Battle.Step2.OpponentPolicy.RunAcceptedAndLockedFirst` test.

## PIE evidence

- Bag and Pokémon each opened only their matching opaque full-screen overlay.
  Arrows, `C`, and `V` left each overlay byte-identical; `X` closed it and
  restored the exact originating command focus without advancing the battle.
- Failed Run was verified before the final seed import: Venusaur attacked,
  Charizard changed from `153 / 153` to `146 / 153`, and the next command
  selection appeared without a battle error.
- Successful Run was verified after the final import: the HUD displayed
  `You escaped.`, Charizard remained at `153 / 153`, the command menu stayed
  hidden, and no opponent move occurred.
- Successful-Run screenshot: `Game/Saved/Step2_RunSuccess.png`.

## Owner acceptance

The owner performed the playable PIE check on 2026-09-09 and confirmed that the
Step 2 flow is correct. This closes the Step 2 acceptance gate.

No global pause was added: the engine is idle during command selection, so a
pause would not provide meaningful memory savings and could disrupt input or
timers.

No commit was created.
