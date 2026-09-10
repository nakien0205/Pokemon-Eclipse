# Step 3 — First Battle Item

> **Status:** Approved for the Step 3 playable implementation
> **Mode:** PLAYABLE
> **Depends on:** Accepted Step 2 Bag flow
> **Scope:** One usable battle Bag item in the existing one-Pokemon Wild battle.

## Goal

Make the accepted Bag overlay perform one complete item interaction: inventory
count, item selection, target selection, authoritative application, consumption,
and turn continuation. Step 3 owns Bag behavior only. It uses a battle-specific
Pokemon target picker, but does not add party management, switching,
replacement, or overworld Pokemon-menu behavior.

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

## First Item

The player starts the initial scenario with exactly one `Item.HyperPotion`.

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
3. The battle-specific Pokemon target picker opens. It is a target-selection
   use of the Pokemon menu, not Step 4 Pokemon/switching functionality.
4. The player selects Charizard.
5. If the current request exposes the exact legal Hyper Potion/Charizard party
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
* Empty tabs are focusable, show an empty list with no placeholder text, and
  have no selectable item. Up, Down, and Confirm do nothing in them; Left,
  Right, and Cancel remain available.
* Confirm on Hyper Potion opens the battle-specific Pokemon target picker with
  Charizard selected. Cancel there returns to Medicine with Hyper Potion still
  selected.
* Step 3 has only Charizard as a target. Its Arrow input leaves focus on
  Charizard; it does not create multi-Pokemon navigation.

## Full-HP Rejection

The player may navigate to Hyper Potion and choose Charizard even when
Charizard is at full HP. This is local Bag/target-picker navigation only.

If the authoritative request has no legal Hyper Potion/Charizard pair:

* no Bag decision is submitted;
* no item, Bag allowance, turn, BattleEngine state, event, or RNG changes;
* the battle Pokemon target picker remains usable; and
* its existing bottom-center prompt textbox shows: `You cannot use that item
  right now`.

That replacement text does not block Pokemon navigation. Its styling,
placement, dismissal behavior, and other visual presentation follow the
owner-supplied battle Pokemon-menu reference.

The rejection text remains while focus stays on Charizard. It returns to the
normal target prompt when the player changes target.

## Successful-Use Feedback

After the existing BattleEngine Bag action is accepted and atomically resolves,
the Bag and target picker close immediately and the player returns to the
battle screen before the opponent action. The battle textbox reports the
actual amount restored, calculated as:

`min(120, MaximumHP - CurrentHPBeforeUse)`

For example: `Hyper Potion restored 120 HP to Charizard!` at 1 HP, or `Hyper
Potion restored 3 HP to Charizard!` at 150 / 153 HP.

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

## Target-Picker Presentation Contract

The battle-specific Pokemon target picker follows the owner-provided battle
reference:

* two staggered columns of up to six party cards;
* each card exposes sprite, name, level, gender, green HP bar, and current/max
  HP; a yellow cylinder next to the sprite indicates a held item when that
  Pokemon has one;
* the selected card has a red-orange border and left cursor;
* the bottom-center prompt textbox is used for target prompts and rejection
  text; and
* it has a Back affordance but no overworld Pokemon or Held Item action strip.

The overworld Pokemon menu is a separate presentation version. Its bottom
action strip and its party-management actions are excluded from Step 3.

The owner retains all visual decisions, including layout measurements, styling,
assets, animation, audio, tab appearance, and exact artwork.

## Bag Presentation Contract

The Bag follows the owner-provided reference:

* a compact party-status column is on the left; its yellow held-item cylinder
  appears only for a Pokemon currently holding an item;
* the selected-item card and description occupy the center;
* the tab strip and vertically stacked item rows are on the right;
* each white item row has a blue inward cone/notch on its left edge; the red
  right-facing focus arrow sits immediately to the left and points into that
  notch; and
* dark outlined text panels, white content cards, orange lower-background
  zones, and the fixed category colors above provide the owner-approved visual
  language.

## Cancellation and Safety

* Before a valid Bag decision is submitted, Cancel changes only local
  presentation state and cannot consume an item or turn.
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
* PIE: take damage, open Bag, select Hyper Potion, select Charizard, verify HP
  recovery and one-item consumption before the opponent action; separately
  verify the full-HP rejection text without any battle mutation.

## Out of Scope

* Step 4 party display, voluntary switching, replacement, or any general
  Pokemon-menu system;
* overworld Bag or overworld Pokemon-menu implementation;
* usable Poke Balls, Battle Items, Berries, TMs, Key Items, or other item
  families;
* capture, encounter-policy, or BattleEngine changes; and
* any Step 4 or later roadmap work.
