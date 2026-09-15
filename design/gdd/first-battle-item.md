# Step 3 — First Battle Item

> **Status:** Step 3 accepted; Step 8 in-Bag targeting refinement approved
> **Mode:** PLAYABLE
> **Depends on:** Accepted Step 2 Bag flow
> **Scope:** One usable battle Bag item in the current authored Wild battle.

## Goal

Make the accepted Bag overlay perform one complete item interaction: inventory
count, item selection, in-Bag party target selection, authoritative
application, consumption, and turn continuation. Bag item targeting remains in
the Bag overlay. The Pokemon menu remains responsible for voluntary switching
and mandatory replacement only.

## Owner-Approved Bag Organization

The Bag uses one fixed left-to-right tab order:

1. Medicine (green)
2. Battle Items, the Items-derived category (gray)
3. Berries (blue)
4. Poke Balls (pink)
5. TMs (purple)
6. Key Items (red)

Out of combat, all six tabs exist. Battle Items remain the child category of
Items. The visual row preserves the fixed order above.

In a Wild battle, the first four tabs exist: Medicine, Battle Items, Berries,
and Poke Balls. TMs and Key Items are erased from the end of the fixed row.

In a non-Wild battle, Poke Balls, TMs, and Key Items are erased in that order,
leaving Medicine, Battle Items, and Berries. Remaining tabs never reflow or
change relative position.

The battle Bag therefore has these possible categories:

1. Medicine
2. Poke Balls
3. Battle Items
4. Berries

Only Medicine is functional in the initial Step 3 scenario. Poke Balls are
available only when the encounter permits capture. Step 3 does not add a Berry,
Poke Ball, or Battle Item action. Empty-category behavior remains
owner-owned.

## Medicine Items

Step 3 originally started the player with exactly one `Item.HyperPotion`.
Step 8 adds one `Item.FullHeal` and one `Item.Revive` to the same playable Bag
so the three populated Medicine rows and moving focus arrow can be tested in
PIE. This does not add new item mechanics; all three already use the existing
BattleEngine Bag-item rules.

* It targets a player-owned party Pokemon.
* It restores up to 120 HP, capped at the target's maximum HP.
* It can only take effect on a living, non-fainted, injured valid target.
* It is consumed only after the existing BattleEngine Bag action accepts and
  applies it.

## Battle Flow

1. From the top-level command menu, the player opens Bag. The accepted Step 2
   opaque full-screen Bag behavior and exact Bag focus restoration remain in
   force.
2. The player selects Hyper Potion in Medicine.
3. The Bag enters party-target mode without closing or replacing its overlay.
4. The player selects a party card in the Bag.
5. If the current request exposes the exact legal Hyper Potion/selected-party
   target pair, runtime creates and submits that typed Bag decision from the
   exact current request.
6. BattleEngine locks and resolves the Bag action through its existing atomic
   path. The item takes effect before the opponent's move, consumes the one
   item and the player's turn, refreshes authoritative HP and inventory, then
   continues the opponent action in the same turn.

No new RNG, item rule, decision shape, transaction, replay, event, or outcome
contract is introduced.

## Navigation Contract

* Opening Battle Bag starts on Medicine with Hyper Potion selected when it is
  present.
* Left and Right move across visible tabs without wrapping. Pressing beyond
  either end does nothing.
* Up and Down move through the current tab's item list with wrapping. Moving
  above the first item selects the last; moving below the last selects the
  first.
* The Bag owns one red item-selection arrow. It sits on the focused item row,
  follows every Up or Down focus change, and is hidden while a Pokemon party
  card owns focus in target mode.
* All seven authored item-row cards remain visible at their fixed equal height.
  Rows without a carried item keep their card background but show no item name
  or quantity and cannot receive focus.
* Empty tabs are focusable, show an empty list with no placeholder text, and
  have no selectable item. Up, Down, and Confirm do nothing in them; Left,
  Right, and Cancel remain available.
* Confirm on Hyper Potion enters in-Bag party-target mode with card 1 selected.
* Card 1 always displays the current active Pokemon. Remaining cards follow the
  same battle display order used by the Pokemon menu.
* Up and Down move between occupied party cards without wrapping. A boundary
  input that does not change cards is consumed but leaves focus unchanged.
* Confirm on a focused card attempts the exact displayed item/party-target
  pair. Cancel returns to Medicine item browsing with Hyper Potion still
  selected.

## Full-HP Rejection

The player may navigate to Hyper Potion and choose a party card even when that
Pokemon is at full HP. This is local Bag party-target navigation only.

If the authoritative request has no legal Hyper Potion/selected-party pair:

* no Bag decision is submitted;
* no item, Bag allowance, turn, BattleEngine state, event, or RNG changes;
* the Bag remains in party-target mode; and
* `Button_ItemDescriptionPlaceholder` temporarily shows: `You cannot use that
  item right now`.

The next Confirm or Cancel dismisses only the rejection and does not retry or
leave party-target mode. Moving Up or Down to a different occupied card also
dismisses it. A boundary movement that leaves focus on the same card does not.
After dismissal, the normal selected-item description returns.

## Successful-Use Feedback

After the existing BattleEngine Bag action is accepted and atomically resolves,
the Bag closes immediately and the player returns to the battle screen before
the opponent action. The battle textbox derives both the item name and target
Pokemon name from the exact resolved Bag action and its public events. It must
never substitute a fixed item or Pokemon name.

Hyper Potion and Revive report the actual positive `Healing` event delta:

`{resolved item name} restored {actual HP delta} HP to {resolved target name}!`

Full Heal reports its resolved `StatusChanged` event as:

`Full Heal cured {resolved target name}'s status conditions!`

Any disagreement between the selected item/target and the resolved events is a
runtime presentation failure, not permission to display fallback names.

The success message remains visible until the player presses `C` or `X`.
Acknowledging it immediately resolves Venusaur's actual queued BattleEngine
action. Fight feedback is derived from that action's published events:

* first show `Venusaur used {actual move}!`;
* for an immunity, the next acknowledged message is
  `It doesn't affect Charizard...`;
* for a hit, animate Charizard's HP to the authoritative post-action value; and
* restore the command menu only after all action feedback is acknowledged and
  end-turn resolution creates the next real player request.

The same event-driven move, immunity, miss, and HP feedback applies to normal
Fight turns. The UI does not choose Venusaur's move or substitute fixed damage.

## In-Bag Target Presentation Contract

The six `WBP_BagPartyCardSkeleton` placements display the current party. Each
occupied card exposes only Pokemon sprite, level, held-item marker, HP progress
bar, and fainted presentation. Names and numeric HP are not shown.

Fainted Pokemon remain visible, are greyed out, and show `Fainted` in place of
the HP fill. The focused card enlarges in place and overlaps its neighbours,
following the owner-supplied reference. The current implementation may use an
immediate hardcoded scale; focus animation remains future presentation work.

`Button_SelectedItemCardPlaceholder` keeps showing the selected item's icon.
The authored Hyper Potion, Full Heal, and Revive icons come from the supplied
Medicine source folder. The owner retains all other visual decisions,
including exact layout measurements, styling, later icons, animation, audio,
and artwork.

## Bag Presentation Contract

The Bag follows the owner-provided reference:

* a compact party-status column is on the left; its yellow held-item cylinder
  appears only for a Pokemon currently holding an item;
* the selected-item card and description occupy the center;
* the tab strip and vertically stacked item rows are on the right;
* each white item row has a blue inward cone/notch on its left edge; one red
  right-facing focus arrow sits immediately to the left of the focused row and
  points into that notch; and
* dark outlined text panels, white content cards, orange lower-background
  zones, and the fixed category colors above provide the owner-approved visual
  language.

## Cancellation and Safety

* Before a valid Bag decision is submitted, Cancel changes only local
  presentation state and cannot consume an item or turn.
* While a rejection is visible, Confirm or Cancel dismisses only that text.
* A stale, terminal, hidden-HUD, non-top-level, or unavailable request cannot
  open a submit-capable state or submit a decision.
* A decision is always rebuilt from the current exact request; the UI must not
  infer legality from displayed HP or inventory.
* Existing Step 2 Bag open/close and focus-restoration contracts remain valid.

## Minimum Affected Contracts

* `Game/SourceData/Battle/Initial/runtime_scenario.json` — one player Hyper
  Potion in the initial Bag.
* Existing observer-safe trainer Bag projection and exact legal
  item/party-target pairs — consumed as-is.
* Existing Pokemon-menu battle display order — consumed as the Bag party-card
  order so card 1 remains the active Pokemon after switching.
* Battle presentation/HUD input bridge and runtime action progression — expose
  local inventory browsing, target selection, and typed Bag submission.

`FBattleEngine`, `FBattleDecision`, Bag-item rules, action queue ordering,
transactions, replay, and events remain unchanged. No ADR is required because
the implementation consumes established boundaries rather than changing an
authority, persistence, public Battle contract, RNG, replay, or atomicity
guarantee.

## Required Validation After Implementation Authorization

* Source-data validation and the focused runtime-scenario import path.
* Existing Hyper Potion Bag-engine regression plus focused Step 3 UI/runtime
  tests for count display, exact target-pair submission, full-HP rejection,
  cancellation, stale input, consumption, HP refresh, and opponent-turn
  continuation.
* Normal `PokemonSolarusEditor Win64 Development` build and affected widget
  compilation.
* PIE: take damage, open Bag, select Hyper Potion, select a party card without
  leaving the Bag, verify HP recovery and one-item consumption before the
  opponent action; separately verify focus scaling, active-card ordering,
  fainted presentation, and rejection dismissal without battle mutation.

## Out of Scope

* changes to voluntary switching, mandatory replacement, or overworld
  Pokemon-menu behavior;
* overworld Bag or overworld Pokemon-menu implementation;
* usable Poke Balls, Battle Items, Berries, TMs, Key Items, or other item
  families;
* capture, encounter-policy, or BattleEngine changes; and
* animated party-card focus or further Bag visual redesign.
