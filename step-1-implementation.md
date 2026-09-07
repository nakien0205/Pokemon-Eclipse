# Step 1 Four-Move Battle Selection — Implementation Draft

**Selected mode:** Prototype  
**Repository mode:** PLAYABLE  
**Status:** Revised pre-code draft; independent confirmation pending; implementation not authorized.  
**Scope:** Implement ADR-0003 and ADR-0004 and connect them to the accepted Step 1 playable flow.

Only this draft was revised to address the independent review. Implementation files remain unchanged.

## 1. Bounded objective

Extend the accepted Charizard-versus-Venusaur battle so that:

- Charizard has Swift, Earthquake, blank, blank.
- Venusaur has Vine Whip, Earthquake, blank, blank.
- Fight opens a four-slot move selector instead of immediately submitting the only move.
- The player can inspect and submit legal moves using the accepted input behavior.
- BattleEngine performs the temporary uniform opponent choice atomically.
- Both accepted decisions use the existing authoritative queue and action-resolution path.
- Move presentation comes from cooked validated data and an immutable resolver.
- Presentation fails visibly and atomically when its required sources disagree.
- The complete battle works in FoundationMap PIE.

The implementation stops after Step 1 validation and owner acceptance. It does not begin Step 2 or later roadmap work.

## 2. Accepted requirements and decisions

The implementation must preserve these settled decisions:

- Arrow keys navigate.
- `C` is Confirm.
- `X` is Cancel.
- `V` is Battle Info.
- `T_hold = 1.5` seconds.
- Slots are ordered vertically from authored move slot 0 through 3.
- Blank trailing slots have no text, focus, action, reason, or Details state.
- Unavailable assigned moves remain visible and focusable but cannot submit.
- Navigation uses Up and Down only, skips blanks, and never wraps.
- Vine Whip submits its explicit sole-opponent target.
- Swift and Earthquake submit automatically targeted decisions with no target ID.
- Struggle is shown only when supplied by the request, occupies presentation slot 1, uses an explicit sole-opponent target, has no equipped-slot identity, and spends no PP.
- A quick Confirm release submits or displays the unavailable reason.
- Reaching the hold threshold toggles Move Details exactly once and submits nothing.
- Release after a completed hold does nothing.
- Navigation, Cancel, Battle Info, input cancellation, application focus loss, or request replacement cancels the gesture and resets progress.
- Battle Info freezes selector input and restores the same current request, mode, and Move ID when it closes.
- User-authored visual, audio, layout, styling, motion, assets, localized descriptions, and the visible rendering of `AlwaysHits` remain outside Codex ownership.

## 3. Live authority and starting evidence

Controlling authorities:

- [active.md](<D:/Python/Projects/Pokemon Solarus/production/session-state/active.md>)
- [four-move-battle-selection.md](<D:/Python/Projects/Pokemon Solarus/design/gdd/four-move-battle-selection.md>)
- [systems-index.md](<D:/Python/Projects/Pokemon Solarus/design/gdd/systems-index.md>)
- [ADR-0003](<D:/Python/Projects/Pokemon Solarus/docs/registry/architecture/adr-0003-bounded-uniform-singles-opponent-policy.md>)
- [ADR-0004](<D:/Python/Projects/Pokemon Solarus/docs/registry/architecture/adr-0004-four-move-selector-presentation-composition.md>)
- [ADR-0001](<D:/Python/Projects/Pokemon Solarus/docs/registry/architecture/adr-0001-data-driven-battle-runtime-and-fail-closed-hud.md>)
- [ADR-0002](<D:/Python/Projects/Pokemon Solarus/docs/registry/architecture/adr-0002-battle-encounter-runtime-authority-and-atomic-resolution-commit.md>)
- [code-file-organization.md](<D:/Python/Projects/Pokemon Solarus/docs/code-file-organization.md>)

Starting-state facts verified from live code:

- `FBattleEngine` has no opponent-policy operation yet.
- `SubmitDecision` and `SubmitDecisionBatch` publish submitted decisions and rejected resolutions. ADR-0003 therefore cannot call either function.
- Queue construction can consume RNG for ordering and can prepare Quick Claw events.
- Existing RNG transactions require an action identity.
- Observer snapshots currently calculate effectiveness only from legal Move IDs and explicit `LegalMoveTargets`; Swift and Earthquake therefore lack correct automatic-target summaries.
- `FBattleRuntimeBundle` currently contains only the engine, local Trainer ID, and species display-name resolver.
- The current GameMode constructs and submits the sole player and opponent decisions immediately after Fight.
- Confirm is currently bound only to `Started`; Battle Info has no Input Action.
- The initial cook configuration already includes `/Game/Data/Battle/Initial`, `/Game/Input`, and `/Game/UI/Battle`. No `DefaultGame.ini` change is required.
- The accepted ADR files are currently untracked. Their `Status` fields say `Accepted`.
- `active.md` still phrases completing the two ADRs as future checklist items. The accepted ADR files and this direct request resolve the drafting scope, but that checklist should be reconciled before implementation completion.

## 4. Exact write set

### 4.1 New Battle contracts and implementation

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Public\Battle\BattleSelectionError.h`
  - Shared typed Step 1 error code and diagnostic identity.
  - Contains the accepted presentation, hold, and opponent-policy codes.
  - Contains no visual treatment.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Public\Battle\BattleOpponentPolicy.h`
  - `FBattleOpponentPolicyResult`
  - Accepted, `NoDecisionRequired`, and failed statuses.
  - Exposes the accepted resolution only on accepted success.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Battle\BattleEngineOpponentPolicy.cpp`
  - Entire bounded ADR-0003 operation.
  - Private candidate input, checked four-entry storage, uniform selector, retry, commit plan, and publication.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Public\Battle\BattleMoveDisplayResolver.h`
  - Immutable resolver interface and copied bounded display facts.
  - Ordinary lookup and separate Struggle text lookup.
  - Exact catalog snapshot reference.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Battle\BattleMoveDisplayResolverFactory.h`
  - Private validated construction entry point.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Battle\BattleMoveDisplayResolver.cpp`
  - Concrete immutable resolver and cross-source validation.

### 4.2 Modified Battle contracts and internals

- [BattleEngine.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/BattleEngine.h>)
  - Add `RunSingleOpponentUniformPolicy()`.

- [BattleRandom.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/BattleRandom.h>)
- [BattleRandom.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleRandom.cpp>)
  - Add a resolution-scoped decision-selection transaction without an owning `FActionId`.
  - Preserve the existing action-scoped transaction unchanged.
  - Reject nested use and commit parent identity/position mismatches.

- [BattleEngineQueueBoundary.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleEngineQueueBoundary.h>)
- [BattleEngineQueueBoundary.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleEngineQueueBoundary.cpp>)
  - Extract a queue preparation result containing copied locked actions, pre-lock event data, reveal deltas, reverse-speed state, and final counters.
  - Accept an explicit RNG stream.
  - Preparation must not mutate Battle state.
  - Keep the existing mutable wrapper for existing callers so unrelated flow does not need redesign.

- [BattleEngineEvents.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleEngineEvents.h>)
- [BattleEngineEvents.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleEngineEvents.cpp>)
  - Add bounded helpers that build queue event data using a local ordinal cursor.
  - Do not increment live event counters during opponent-policy preparation.

- [BattleDecision.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/BattleDecision.h>)
- [BattleDecision.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleDecision.cpp>)
  - Add one exact ordered request-comparison function.
  - Compare validity, version, owner, battler, active slot, every legal array, every target pair, and every unavailable option.
  - Use it for both GameMode stale protection and the opponent operation’s final identity check.

- [BattleEvent.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/BattleEvent.h>)
- [BattleEvent.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleEvent.cpp>)
  - Append `OpponentDecisionSelected = 57`.
  - Extend known-event validation and define its required event event shape.
  - Replay schema remains 6.

- [BattleSnapshot.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/BattleSnapshot.h>)
- [BattleEngineSnapshots.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleEngineSnapshots.cpp>)
  - Populate effectiveness in authored assigned-slot order.
  - Add typed fail-closed snapshot error information.
  - Preserve existing serialized effectiveness record shapes.

- [BattleRuntimeDataTableRows.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/BattleRuntimeDataTableRows.h>)
  - Add the ordinary move-presentation row.
  - Add scenario soft reference to its DataTable.
  - Add separate reflected Struggle name and short-description fields.

- [BattleRuntimeSource.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/BattleRuntimeSource.h>)
  - Make the immutable move resolver mandatory in `FBattleRuntimeBundle`.
  - Replace the string-only failure boundary with typed code, identity, and diagnostic data.

- [BattleDataTableRuntimeSource.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleDataTableRuntimeSource.h>)
- [BattleDataTableRuntimeSource.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/BattleDataTableRuntimeSource.cpp>)
  - Load and validate the new table and Struggle fields.
  - Validate the approved loadout and supported direct-damage move shapes.
  - Construct engine and resolver from the same catalog instance.
  - Reset the complete bundle on any failure.

### 4.3 New functional UI code

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Public\UI\BattleMoveSelectorState.h`
  - Reflected four-slot display values.
  - Typed accuracy and effectiveness.
  - Native-only exact request/decision bindings.
  - Selector projection and selection intent.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Public\UI\BattleMoveSelectorWidget.h`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\UI\BattleMoveSelectorWidget.cpp`
  - Selector-session state machine.
  - Focus, navigation, hold progress, Details, Battle Info freeze/restore, Cancel, refresh, and request capture.
  - Contains no move mechanics or visual choices.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\UI\BattlePresentationAdapterMoves.cpp`
  - Complete all-or-nothing move projection builder  - Joins snapshot, request, assigned slot, PP, resolver facts, text, accuracy, effectiveness, legality, and reason.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\UI\BattleHUDWidgetMoveSelection.cpp`
  - HUD facade for applying, disabling, canceling, and refreshing the selector.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\UI\BattleSelectionErrorText.h`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\UI\BattleSelectionErrorText.cpp`
  - Central localized mapping for the exact accepted error messages.
  - Keeps error strings out of Battle mechanics and widgets.

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\UI\BattleGameModeFourMoveFlow.cpp`
  - Player request validation and submission.
  - Opponent operation.
  - Existing locked-action advancement.
  - Selector refresh and halted-error behavior.

### 4.4 Modified UI code

- [BattlePresentationAdapter.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/UI/BattlePresentationAdapter.h>)
  - Add the explicit move-projection entry point requiring the immutable resolver.

- [BattleHUDWidget.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/UI/BattleHUDWidget.h>)
- [BattleHUDWidget.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/UI/BattleHUDWidget.cpp>)
  - Require and lifecycle-manage the selector child.
  - Add native selection, cancel, and error delegates.
  - Preserve the last valid display on rejected refresh.

- [BattlePlayerController.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/UI/BattlePlayerController.h>)
- [BattlePlayerController.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/UI/BattlePlayerController.cpp>)
  - Add Battle Info Input Action.
  - Route navigation according to the active HUD surface.
  - Bind Confirm press, release, and cancellation.
  - Cancel an active gesture on application deactivation.
  - Remove every delegate and mapping during `EndPlay`.

- [BattleGameMode.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/UI/BattleGameMode.h>)
- [BattleGameMode.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/UI/BattleGameMode.cpp>)
  - Remove the sole-move player/opponent helpers.
  - Keep runtime creation and controller lifecycle here.
  - Move Step 1 turn coordination into `BattleGameModeFourMoveFlow.cpp`.

- [PokemonSolarus.Build.cs](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/PokemonSolarus.Build.cs>)
  - Add private `Slate` dependency for desktop application-activation notification.

Epic’s current Enhanced Input documentation defines `Started`, `Completed`, and `Canceled` as separate action-state transitions, supporting the planned press/release/cancel routing. The desktop focus-loss path uses `FSlateApplication::OnApplicationActivationStateChanged(false)`. [Enhanced Input 5.8](https://dev.epicgames.com/documentation/en-us/unreal-engine/enhanced-input-in-unreal-engine), [FSlateApplication 5.8](https://dev.epic.com/documentation/unreal-engine/API/Runtime/Slate/FSlateApplication?lang=en-US)

### 4.5 Source data and tooling

- `D:\Python\Projects\Pokemon Solarus\Game\SourceData\Battle\Initial\move_presentations.json`
  - Exactly Swift, Earthquake, and Vine Whip.
  - One shared Earthquake record.

- [runtime_scenario.json](<D:/Python/Projects/Pokemon Solarus/Game/SourceData/Battle/Initial/runtime_scenario.json>)
  - Apply the accepted two-move loadouts.
  - Reference the move-presentation table.
  - Store separate Struggle presentation fields.

- [battle_source_validation.py](<D:/Python/Projects/Pokemon Solarus/Game/SourceData/Battle/battle_source_validation.py>)
  - Register the new family, count, schema, hashes, and new pinned manifest.
  - Validate exact assignments, unique Move IDs, exactly three text records, non-empty text, definitions, effects, and accuracy.

- [import_initial_battle_data.py](<D:/Python/Projects/Pokemon Solarus/Game/SourceData/Battle/import_initial_battle_data.py>)
  - Register the new row/table.
  - Allow an explicit bounded family list so Step 1 imports only the new table and changed scenario rather than rewriting every existing DataTable.

- [test_battle_source_validation.py](<D:/Python/Projects/Pokemon Solarus/Game/SourceData/Battle/tests/test_battle_source_validation.py>)
- [test_import_initial_battle_data.py](<D:/Python/Projects/Pokemon Solarus/Game/SourceData/Battle/tests/test_import_initial_battle_data.py>)
  - Cover valid import and every new fail-closed source condition.

- [Battle SourceData README](<D:/Python/Projects/Pokemon Solarus/Game/SourceData/Battle/README.md>)
  - Update imported-family and routing information.

### 4.6 Unreal assets

Agent-owned functional/data assets:

- `D:\Python\Projects\Pokemon Solarus\Game\Content\Data\Battle\Initial\DT_InitialBattleMovePresentations.uasset` — new imported table.
- [DT_BattleRuntimeScenario.uasset](<D:/Python/Projects/Pokemon Solarus/Game/Content/Data/Battle/Initial/DT_BattleRuntimeScenario.uasset>) — modified composition root and loadout.
- `D:\Python\Projects\Pokemon Solarus\Game\Content\Input\IA_BattleInfo.uasset` — new digital action.
- [IMC_Battle.uasset](<D:/Python/Projects/Pokemon Solarus/Game/Content/Input/IMC_Battle.uasset>) — add `V → IA_BattleInfo`.

Owner prerequisite lane — excluded from Codex writes:

- [WBP_BattleHUD.uasset](<D:/Python/Projects/Pokemon Solarus/Game/Content/UI/Battle/WBP_BattleHUD.uasset>) — add the required selector child.
- `D:\Python\Projects\Pokemon Solarus\Game\Content\UI\Battle\WBP_BattleMoveSelector.uasset` — new owner-authored visual implementation.
- `D:\Python\Projects\Pokemon Solarus\Game\Content\UI\Battle\WBP_BattleMoveTile.uasset` — new reusable owner-authored move tile.

Move Details and Battle Info may be internal visual states of `WBP_BattleMoveSelector`; no separate assets are required by the functional contract.

Codex must not create or modify these three visual assets without a task-specific exception from the user.

Before the visual-integration slice, the owner-authored assets must be available and implement the functional child/delegate bindings defined by the code-behind. If they are unavailable, stop before that slice and do not claim Blueprint compilation or PIE completion. Independent functional code and focused native tests may proceed within the authorized scope. Section 14 places the owner content and visual inputs before their dependent work.

### 4.7 Tests

New focused tests:

- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleDecisionSelectionRandomTests.cpp`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleOpponentPolicyTestSupport.h`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleOpponentPolicyTests.cpp`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleAtomicOpponentPolicyTests.cpp`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleMoveEffectivenessSnapshotTests.cpp`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleMovePresentationRuntimeTests.cpp`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleMoveSelectorWidgetTests.cpp`
- `D:\Python\Projects\Pokemon Solarus\Game\Source\PokemonSolarus\Private\Tests\BattleFourMoveRuntimeFlowTests.cpp`

Modified regression fixtures:

- [BattleTestRandom.h](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Tests/BattleTestRandom.h>) — transaction-capable deterministic decision-selection RNG.
- [BattleReplayContractTests.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Tests/BattleReplayContractTests.cpp>) — appended event and unchanged schema 6.
- [BattleRuntimeDataSourceTests.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Tests/BattleRuntimeDataSourceTests.cpp>) — new required bundle member and typed errors.
- [BattleRuntimePresentationTests.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Tests/BattleRuntimePresentationTests.cpp>) — runtime-source test doubles and integration.
- [BattlePresentationAdapterTests.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Tests/BattlePresentationAdapterTests.cpp>) — shared fixture compatibility.
- [BattleHUDProductionLifecycleTests.cpp](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Tests/BattleHUDProductionLifecycleTests.cpp>) — structurally required selector binding and delegate cleanup.

No automated test will claim to prove the physical `V` binding. The accepted GDD assigns that proof to manual PIE.

### 4.8 Routing and state documents

- [architecture.yaml](<D:/Python/Projects/Pokemon Solarus/docs/registry/architecture.yaml>)
  - Add ADR-0003/0004 references and current operation/resolver contracts.
  - Amend only the current move-presentation status.

- [active.md](<D:/Python/Projects/Pokemon Solarus/production/session-state/active.md>)
  - After implementation and validation, record implementation complete and owner acceptance pending.
  - Do not mark Step 1 accepted before the user accepts it.

- [Private Battle README](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/Battle/README.md>)
- [Public Battle README](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/Battle/README.md>)
- [Private UI README](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Private/UI/README.md>)
- [Public UI README](<D:/Python/Projects/Pokemon Solarus/Game/Source/PokemonSolarus/Public/UI/README.md>)
  - Route the new files and record the GameMode split.

## 5. File-organization decision

- `BattleEngineDecisionFlow.cpp` remains unchanged. The new policy must not be added to its existing 1,743 lines.
- `BattleEngineOpponentPolicy.cpp` owns the new policy as one focused responsibility.
- `BattleEngineQueueBoundary.cpp` is already over 1,000 lines, but the planned work remains queue preparation and locking. It does not gain an unrelated responsibility.
- `BattleDataTableRuntimeSource.cpp` stays the composition coordinator. Concrete move-resolver construction goes into its own file.
- `BattleGameMode.cpp` is already 984 lines. Step 1 coordination and the existing sole-move flow are moved to `BattleGameModeFourMoveFlow.cpp`.
- New selector tests do not expand the already large HUD lifecycle test file.
- No generated Unreal C++ files are hand-edited.

## 6. Public and reflected contracts

### Opponent policy result

`FBattleOpponentPolicyResult` exposes:

- `Accepted`
- `NoDecisionRequired`
- `Failed`
- the accepted `FBattleResolution` only for `Accepted`
- exactly one typed error only for `Failed`

### Runtime bundle

`FBattleRuntimeBundle::IsValid()` requires:

- engine
- local Trainer ID
- species display-name resolver
- move display resolver

`Reset()` clears all four.

### Move resolver

Ordinary records expose only:

- Move ID
- type
- category
- power
- base PP
- `bAlwaysHits`
- numeric accuracy
- localized name
- localized short description

Struggle exposes only its localized name and short description. Mechanics continue to come from `FBattleBuiltInMoveDefinitions::GetStruggle()`.

### Selector projection

Each of exactly four slots carries:

- blank, ordinary, or Struggle kind
- presentation position
- equipped slot index only for ordinary moves
- Move ID
- localized name
- type identity for ordinary moves
- category, power, and typed accuracy for Details
- current/max PP or typed PP dash
- typed effectiveness
- legal flag or exactly one unavailable reason
- native-only prevalidated decision binding when legal

The widget receives no catalog and calculates no mechanics.

## 7. Opponent-policy control flow

One public call makes at most two attempts.

Each attempt:

1. Confirm selecting phase.
2. Confirm the player decision is already accepted.
3. Confirm exactly one current opponent request.
4. Confirm Enemy AI opponent ownership and Singles.
5. Build an opponent-filtered snapshot.
6. Build candidates in equipped-slot order and stable target order.
7. Reject zero or attempted fifth candidate before RNG.
8. Select:
   - `N=1`: candidate 0, no selection draw.
   - `N=2..4`: exactly one uniform draw over `[0, N-1]`.
9. Validate the selected decision and combined player/opponent choices.
10. Prepare queue, events, resolution, reveal deltas, and final counters without publishing.
11. Reserve required containers.
12. Recheck exact request, accepted player decision, owner, battler, slot, state version, counters, and RNG parent.
13. Commit staged RNG last.
14. Apply only no-fail state changes.
15. Publish, in order:
   - `OpponentDecisionSelected`
   - `DecisionAccepted`
   - queue pre-lock events
   - one `ActionOrderLocked` per action
16. Append the opponent decision once to submitted and accepted history.
17. Append and return the same accepted resolution.

A private lazy staging RNG proxy creates the new transaction only on its first draw. This allows:

- no transaction when `N=1` and queue preparation needs no randomness;
- one transaction containing the selection draw and any queue-preparation draws when needed;
- queue draws with their real action IDs without making the transaction itself action-owned.

Only an initial stale result can retry. Any other failure or a second stale result halts.

## 8. Snapshot and presentation flow

For the current acting battler, snapshot population visits assigned moves in authored slot order.

- Explicit legal move: use exact `LegalMoveTargets`.
- Automatic legal move: call the pure target resolver and use `AutomaticTargets`.
- Unavailable assigned move: call the same pure target path while ignoring only availability.
- Legal automatic target failure or empty deterministic target set: invalidate the snapshot with `ContradictoryMoveData`.
- Unavailable target failure or private/insufficient knowledge: publish typed `Unknown`.
- Never treat effectiveness-record presence as legality.
- Perform no state mutation, PP spending, RNG, event, or replay advancement.

The adapter builds a complete candidate projection before applying anything. It rejects any mismatch in:

- catalog reference
- request identity
- battler
- slot
- Move ID
- PP bounds
- legal/unavailable state
- effectiveness record
- resolver record
- text
- effect support
- accuracy typing

## 9. Input and selector lifecycle

Confirm handling:

- `Started`: capture exact request, focused Move ID, mode, decision binding, and start `H=0`.
- Widget tick: calculate `H = Clamp(elapsed / 1.5, 0, 1)`.
- At `H=1`: toggle Details exactly once and mark the gesture hold-complete.
- `Completed`: if hold-complete, reset only; otherwise process one tap.
- `Canceled`: discard captured input and reset.
- A second `Started` while active is ignored.

Application deactivation, navigation, Battle Info, Cancel, request replacement, widget destruction, controller detach, or `EndPlay` cancels the gesture.

Refresh order is fixed:

1. Disable command and selector input.
2. Invalidate old input.
3. Cancel gesture and reset `H`.
4. Close Details or Battle Info.
5. Build the complete candidate projection.
6. Apply it atomically.
7. Restore the previous Move ID if it still exists; otherwise select the first legal move, or Struggle.
8. Enable selector input.

A failed refresh preserves the previous valid base HUD and selector visuals, disables input, exposes the typed error, and makes no engine call.

## 10. Error behavior

The visible text mapper must use the accepted messages without replacing them with a generic error.

| Code | Required visible text |
|---|---|
| `DuplicateAssignedMove` | `This Pokémon has the same move in more than one slot: {MoveId}.` |
| `ShowcaseAssignmentsMismatch` | `The showcase move assignments do not match the approved configuration.` |
| `MissingMoveDefinition` | `A required move definition is missing: {MoveId}.` |
| `MissingMovePresentation` | `Move presentation data is missing: {MoveId}.` |
| `EmptyMovePresentationText` | `A move name or description is empty: {MoveId}.` |
| `UnsupportedMoveEffect` | `This move uses an unsupported effect: {MoveId}.` |
| `InvalidMoveAccuracy` | `This move has invalid accuracy data: {MoveId}.` |
| `ContradictoryMoveData` | `Move information does not match the current battle data: {MoveId}.` |
| `InvalidHoldThreshold` | `Move Details hold time must be greater than zero.` |
| `InvalidOpponentCandidateCount` | `Opponent legal-choice count must be between 1 and 4; received {N}.` |
| `OpponentPolicyWrongOwner` | `The opponent decision belongs to the wrong Trainer.` |
| `OpponentPolicyIllegalTarget` | `The opponent selected an illegal target.` |
| `OpponentPolicyStale` | `The opponent decision request changed before selection completed.` |
| `OpponentPolicyRandomFailure` | `Opponent move-selection RNG failed.` |
| `OpponentPolicyRejected` | `The opponent decision was rejected: {Reason}.` |
| `OpponentPolicyInternalFailure` | `Opponent move selection failed internally.` |

Opponent failure publishes no decision, resolution, event, queue, RNG progress, trace, version change, or replay-visible value.

## 11. Preserved behavior and exclusions

Preserved:

- BattleEngine remains the sole state/RNG/transaction/outcome owner.
- Existing player-then-opponent ordering.
- Existing action execution, damage, PP, fainting, outcome, and HUD health flow.
- Existing action-scoped RNG transactions.
- Replay schema 6.
- Existing species-name resolver.
- Existing HUD readiness and request-plus-generation behavior.
- Existing full catalog and all unrelated DataTables.
- Earthquake remains one shared catalog and presentation identity.

Excluded:

- Strategic AI or a public policy framework.
- Doubles or multi-request opponent policies.
- Additional moves or move pools.
- New gameplay effects.
- Target-selection screens.
- General learnsets, TMs, Bag, party selection, or switching.
- Audiovisual move presentation framework.
- UI layout, styling, animation, color, icon, sound, and reference-art decisions.
- C11A catalog-gap closure.
- Broad BattleEngine cleanup.
- Replay schema changes.
- Full C11 or release evidence.

The production extension seam is the private candidate-selection function and additive immutable resolver records. Later strategic AI or broader move pools can replace or extend those without moving Battle state or presentation mechanics into UI.

## 12. Validation

### Source and import

1. Run:
   - `python -m unittest discover -s "D:\Python\Projects\Pokemon Solarus\Game\SourceData\Battle\tests" -p "test_*.py"`
2. Run source validation directly.
3. Run the Unreal importer in probe mode for:
   - `move_presentations`
   - `runtime_scenario`
4. Import only those two families with backup/evidence output under `Game\Saved`.
5. Verify:
   - exactly three ordinary rows
   - one shared Earthquake row
   - non-empty owner-provided text
   - exact loadout
   - correct row structs
   - scenario soft dependency
   - no mutable DataTable row pointers retained

### Focused native Automation

Run the new `PokemonSolarus.Battle.Step1` filter and verify:

- candidate counts 1–4
- rejected zero/fifth candidate
- slot/target order
- explicit, automatic, and Struggle shapes
- every index selectable for `N=2`, `3`, and `4`
- exactly one selection draw
- `N=1` selection has no draw
- all failure rollback cases
- stale retry and `NoDecisionRequired`
- equal seed produces equal choice, trace, events, and replay bytes
- event order and exact-once history
- action transaction regressions
- snapshot explicit/automatic/unavailable target sources
- observer privacy and `Unknown`
- resolver/catalog identity
- all adapter mismatch failures
- all-or-nothing HUD application
- selector navigation and hold state machine
- delegate unbinding and repeated PIE lifecycle
- player stale intent makes zero submission calls
- accepted player choice calls the opponent operation exactly once

Run affected existing filters only:

- `PokemonSolarus.Battle.CoreContracts.Random`
- `PokemonSolarus.Battle.ADR0002.3C.TransactionalRandom`
- `PokemonSolarus.Battle.C04A.Selection`
- `PokemonSolarus.Battle.C04A.Order`
- `PokemonSolarus.Battle.C04B.C10Targets.Queue`
- `PokemonSolarus.Battle.C04A.Replay`
- `PokemonSolarus.Battle.C01B.Replay`
- `PokemonSolarus.Battle.Runtime.DataSource`
- existing runtime-presentation, adapter, and HUD lifecycle filters

Export the focused Automation results to `index.json` under `Game/Saved`. Record selected, passed, and failed counts separately for the new Step 1 filter and each affected existing filter. Check the exported test entries against the intended filter set; require a nonzero selected count, zero failures, and every selected test passed, with no selected tests left unrun or in progress. Do not accept a process exit code alone. Retain the reports for all invoked filters if separate runs overwrite the same output path. This evidence proves only the listed focused filters, not the full Battle suite or release readiness.

Do not run the entire Battle suite during each implementation slice.

### Build and asset checks

Run:

```powershell
& 'C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat' `
  PokemonSolarusEditor Win64 Development `
  '-Project=D:\Python\Projects\Pokemon Solarus\Game\PokemonSolarus.uproject' `
  -WaitMutex -NoHotReloadFromIDE
```

Then:

- Compile `WBP_BattleMoveTile`, `WBP_BattleMoveSelector`, and `WBP_BattleHUD`.
- Validate `IA_BattleInfo` and the `V` mapping in `IMC_Battle`.
- Confirm all new soft references load through the production runtime source.

Because ADR-0004 specifically identifies cooked soft-reference reachability as a risk, perform one targeted Win64 Development cook/package smoke after Editor validation. This is not a release package or certification pass.

### PIE

In FoundationMap:

- Start at 1920×1080.
- Complete a full battle using Swift.
- Restart cleanly and complete using Earthquake.
- Verify the opponent can choose Vine Whip and Earthquake.
- Verify PP changes refresh the next selector.
- Verify unavailable moves remain visible/focusable and cannot submit.
- Verify Struggle appears alone with PP dash and submits correctly.
- Verify tap/hold behavior in Selection and Details.
- Verify navigation, Cancel, Battle Info, input cancellation, stale refresh, and application focus loss reset `H`.
- Verify `V` manually; no automated binding claim.
- Verify presentation errors preserve the last valid HUD and disable input.
- Repeat at 1280×720.
- The user alone accepts appearance, spacing, colors, assets, cue appearance, and motion.

This validation does not prove later move pools, Doubles, strategic AI, every localization, release readiness, or final owner visual acceptance.

## 13. Dirty-work and Git boundary

Current dirty path at review freeze: `temp.md` (this implementation draft). Preserve its frozen contents during implementation. No other dirty paths exist at this freeze; recheck live status before implementation and preserve any subsequent unrelated work.

Rules:

- Do not alter the GDD or either ADR during implementation.
- Re-read the live diffs before touching `architecture.yaml` or `active.md`.
- Preserve their current edits and add only the bounded implementation/status updates.
- Stop if an overlapping edit cannot be merged without replacing user work.
- Do not stage, commit, push, branch, reset, checkout, or alter Git history.
- Generated files under `Game\Saved`, `Game\Intermediate`, and `Game\Binaries` remain untracked validation output.

## 14. Stop conditions and remaining owner inputs

Stop implementation if:

- Either ADR stops being `Accepted` or its contract changes.
- The exact write set must materially expand.
- Atomic opponent preparation cannot be completed without changing established action-resolution semantics beyond this draft.
- A current move has unsupported effects or contradictory catalog data.
- The required presentation resolver cannot be built from the exact engine catalog.
- An unrelated dirty edit overlaps the same lines and cannot be preserved.
- PIE exposes a functional requirement not settled by the current authorities.

Required owner inputs before dependent work:

- Before ordinary move-presentation content or separate Struggle system-presentation content is authored or imported: approved localized names and short descriptions for Swift, Earthquake, Vine Whip, and Struggle. Do not invent or substitute placeholder text in the runtime content.
- Before selector visual integration: owner-authored `WBP_BattleHUD`, `WBP_BattleMoveSelector`, and `WBP_BattleMoveTile`, including the required functional bindings. Move Details and Battle Info may remain internal states of the selector; this creates no requirement for separate assets.
- Before Move Details visual integration: the owner-selected rendering of typed `AlwaysHits`.
- Before the related owner-led visual work: owner dimensions, spacing, styling, and hold-cue appearance/motion; focus, unavailable-attempt, Confirm, and Cancel visual/audio treatment remains part of that owner-led work.
- Before final playable acceptance: owner visual acceptance at both required resolutions.

If a prerequisite is unavailable, stop before its dependent content or visual-integration slice. Independent functional code and focused native tests may proceed within the authorized scope, but do not claim completion of the dependent slice, complete PIE validation, or Step 1 acceptance.

These inputs are intentionally not guessed, drafted, or reviewed here.

**Independent review:** The initial prototype-mode review returned `REVISE`. This revision addresses owner-dependency sequencing, exported Automation result checks, and the dirty-path record. Confirmation by the same independent reviewer is pending against a new frozen draft/authority/worktree manifest. The confirmation verdict is recorded outside this file so obtaining it does not change the reviewed draft hash. Approval remains separate from implementation authorization.

Recommended: Sol / High.
