# First Battle Item — Prototype Implementation Draft

**Mode:** Prototype  
**Milestone:** Step 3 — First Battle Item  
**Status:** Approved and implemented; owner PIE validation remains.

## Objective

Make the first battle item playable through this bounded flow:

`Bag → Hyper Potion → Charizard → validate → apply BattleEngine transaction → feedback → C/X → Venusaur acts → restore battle input`

## Scope and accepted behavior

- Implement one item: `Item.HyperPotion`.
- Display name: `Hyper Potion`.
- Description: `Restores a Pokémon's HP by 120 points`.
- The only implemented target is the player’s Charizard.
- Charizard gender and the exact menu sprite remain placeholders and are not implemented.
- Other items, other Pokémon targets, and future item effects remain out of scope.
- Medicine, Battle Items, Berries, and Poké Balls tabs exist as the approved visual backbone. Tabs do not wrap; item rows wrap.
- Full-HP Charizard may be selected. The engine rejects the use without mutation and the UI shows the approved rejection feedback.
- A successful use consumes one Hyper Potion and heals `min(120, MaximumHP - CurrentHPBeforeUse)`.
- The success message remains visible until the player presses `C` or `X`. That acknowledgement immediately allows Venusaur to perform its move.
- During feedback, arrows, `V`, and duplicate confirms are inert. `C`/`X` acknowledge once; repeated acknowledgement is a no-op.
- Cancelling before submission changes no engine state. Closing restores the top-level battle command focus.

## Ownership and contracts

BattleEngine remains the sole owner of legality, target validity, item counts, transactions, events, replay, and turn outcomes. UI reads observer-safe snapshots and decision projections; it does not infer legality or mutate state.

The UI must use the existing `FBattleDecisionRequest` and `FBattleDecision::TryCreateBag` contracts. Before submission it must refetch the current request, rebuild the exact item/party decision, and require `Allows(...)`. The transaction must use the existing atomic `ExecuteCurrentBagItem` path. A successful transaction must expose the existing `Healing` event and numeric delta.

## Proposed write set

### New C++ files

- `Game/Source/PokemonSolarus/Public/Battle/BattleItemDisplayResolver.h`
- `Game/Source/PokemonSolarus/Public/UI/BattleBagFlowState.h`
- `Game/Source/PokemonSolarus/Public/UI/BattleBagWidget.h`
- `Game/Source/PokemonSolarus/Private/UI/BattleBagWidget.cpp`
- `Game/Source/PokemonSolarus/Public/UI/BattlePokemonTargetPickerWidget.h`
- `Game/Source/PokemonSolarus/Private/UI/BattlePokemonTargetPickerWidget.cpp`
- `Game/Source/PokemonSolarus/Private/UI/BattleGameModeBagFlow.cpp`
- `Game/Source/PokemonSolarus/Private/Tests/BattleBagFlowWidgetTests.cpp`
- `Game/Source/PokemonSolarus/Private/Tests/BattleFirstItemRuntimeFlowTests.cpp`

### Modified C++ files

- `BattleRuntimeSource.h`
- `BattleRuntimeDataTableRows.h`
- `BattleDataTableRuntimeSource.cpp`
- `BattlePresentationAdapter.h/.cpp`
- `BattleHUDWidget.h`
- `BattleHUDWidgetCommandChildFlows.cpp`
- `BattleGameMode.h`
- `BattleGameModeFourMoveFlow.cpp` (generalize the locked-turn dispatcher to accept Bag or Fight)
- `BattlePlayerController.cpp`
- Focused existing tests for command-child flows, presentation, runtime data, and four-move flow.

### Source data and tooling

- Add `Game/SourceData/Battle/Initial/item_presentations.json` containing the Hyper Potion display fields and exact description.
- Extend `runtime_scenario.json` with one player Hyper Potion and the item-presentation table reference.
- Update the source validator/importer, their focused Python tests, and the SourceData README.

### Unreal assets/data tables

Bind the approved visual assets to the functional flow and generate/update the corresponding imported item/runtime tables. Do not alter visual layout, styling, gender art, sprite art, or overworld assets.

## Runtime flow

1. Confirming Bag opens the Bag child flow from a fresh observer snapshot and decision request.
2. The adapter builds the projected item list; the initial selection is Medicine → Hyper Potion.
3. Confirming Hyper Potion opens the party target picker. Confirming Charizard captures the exact pair.
4. GameMode refetches the request, rebuilds the decision, checks `Allows`, and submits it once.
5. The opponent policy is locked while the player transaction executes.
6. `ExecuteCurrentBagItem` commits atomically; the flow verifies the Healing event and numeric delta.
7. Counts and HP projections refresh. Bag and target overlays close.
8. The success feedback state displays the actual healed amount and blocks all input except `C`/`X`.
9. `C` or `X` clears the item feedback and immediately begins/resolves
   Venusaur’s actual queued move.
10. The BattleEngine action events drive the move announcement, immunity/miss
    result, and authoritative HP animation. Each message remains until `C` or
    `X`.
11. Normal battle command input and focus are restored only after all action
    feedback and end-turn resolution finish.

## Failure and lifecycle rules

- Missing item presentation, missing party target, stale request, or invalid pair fails closed with no submission.
- A stale request collapses the child flow and refreshes from the newest projection.
- Full HP produces rejection feedback and no item consumption or HP mutation.
- Runtime failure after acceptance preserves authoritative state, reports failure, and disables further input for that flow.
- Reconstructed/hidden HUD clears transient local state; it never replays a transaction.
- `X` cancels target → Bag, then Bag → top-level command. `V` remains inert in child and feedback states.

## Validation

- Run focused source validation/import tests and re-read imported DataTables.
- Run the existing engine Hyper Potion transaction test, Step 2 child-flow tests, Step 1 runtime-flow tests, and new Step 3 filters.
- Build the normal Development target.
- Save/compile the affected widgets.
- Verify in PIE at supported resolutions: open/cancel Bag, select Hyper Potion and Charizard, successful use, exact feedback acknowledgement with both `C` and `X`, immediate Venusaur move, full-HP rejection, stale/cancel paths, and focus restoration.
- Do not run the full suite unless a shared change demonstrably affects completed behavior.

## Evidence gaps and exclusions

The approved visual handoffs provide presentation backbones only; they do not define mechanics. The runtime currently lacks gender and sprite data, so those remain visibly unimplemented placeholders. No Step 4 items, generic item-effect framework, or catalog cleanup is introduced by this draft.

The implementation was authorized separately. Staging, commit, and publication
remain unauthorized.
